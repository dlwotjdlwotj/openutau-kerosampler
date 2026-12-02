#include "autotune_stage.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "files.h"

namespace kero {

namespace {

constexpr int kFs = kSampleRate;
constexpr double kPi = 3.14159265358979323846;

const std::vector<std::vector<int>> kScales = {
    {0, 2, 4, 5, 7, 9, 11},                    // major
    {0, 2, 3, 5, 7, 8, 10},                    // natural minor
    {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11},    // chromatic
};

// Pitch classes (bit 0 = C) the snap may target: the custom mask, else key + scale.
int AllowedNotes(const AutotuneSettings& s) {
  if (s.mask != 0) return s.mask;
  int bits = 0;
  for (int degree : kScales[s.scale]) bits |= 1 << ((s.key + degree) % 12);
  return bits;
}

// Nearest allowed note; the note's own tone is always allowed (keeps intended off-scale notes).
double Snap(double semis, int own_tone, int allowed) {
  double best = own_tone, best_dist = std::abs(semis - own_tone);
  int base = static_cast<int>(std::floor(semis));
  for (int c = base - 6; c <= base + 7; ++c) {
    double dist = std::abs(semis - c);
    if ((allowed >> (((c % 12) + 12) % 12) & 1) && dist < best_dist) { best = c; best_dist = dist; }
  }
  return best;
}

double FrameF0(const Stage1Result& r, double t_ms) {
  double pos = (t_ms + r.start_ms) / r.frame_ms;
  int last = static_cast<int>(r.f0.size()) - 1;
  int k = std::clamp(static_cast<int>(std::floor(pos)), 0, last);
  int k1 = std::min(k + 1, last);
  double a = r.f0[k], b = r.f0[k1];
  if (a <= 0 || b <= 0) return pos - k < 0.5 ? std::max(a, 0.0) : std::max(b, 0.0);
  return a + (b - a) * (pos - k);
}

// One mark per pitch period. The first is the strongest peak of the first period; each next
// one is the predicted period later, nudged (within +-10%) to where the waveform best matches
// the previous period. Matching whole periods instead of picking peaks keeps the marks at the
// same point of every cycle, which keeps the resynthesis free of roughness.
std::vector<int> PitchMarks(const std::vector<float>& x, const std::vector<double>& f0, int start, int end) {
  auto period = [&](int i) {
    return static_cast<int>(std::lround(kFs / std::max(f0[std::clamp(i, start, end - 1)], 40.0)));
  };
  int first = start;
  for (int k = start, p = period(start); k < std::min(end, start + p); ++k)
    if (std::abs(x[k]) > std::abs(x[first])) first = k;

  std::vector<int> marks;
  for (int mark = first; mark < end;) {
    marks.push_back(mark);
    int p = period(mark), predicted = mark + p, tol = std::max(1, p / 10), half = p / 2;
    if (predicted + tol + half >= end || mark - half < start) {
      if (predicted >= end) break;
      mark = predicted;                    // near the run edges: follow f0 alone
      continue;
    }
    double best = -2;
    int best_mark = predicted;
    for (int lag = -tol; lag <= tol; ++lag) {
      double xy = 0, xx = 0, yy = 0;
      for (int k = -half; k < half; ++k) {
        double a = x[mark + k], b = x[predicted + lag + k];
        xy += a * b; xx += a * a; yy += b * b;
      }
      double c = xy / std::sqrt(xx * yy + 1e-12);
      if (c > best) { best = c; best_mark = predicted + lag; }
    }
    mark = best_mark;
  }
  return marks;
}

// TD-PSOLA over one voiced run: two-period grains on the pitch marks, re-spaced at the
// corrected period. Timing is preserved; artifacts appear where the correction moves.
void Psola(const std::vector<float>& x, std::vector<float>& y, const std::vector<double>& f0,
           const std::vector<double>& shift, int start, int end) {
  auto marks = PitchMarks(x, f0, start, end);
  if (marks.size() < 2) return;

  int len = end - start;
  std::vector<double> acc(len, 0.0), wsum(len, 0.0);
  size_t m = 0;
  for (double ts = marks[0]; ts < end;) {
    int t = static_cast<int>(std::lround(ts));
    while (m + 1 < marks.size() && std::abs(marks[m + 1] - t) <= std::abs(marks[m] - t)) ++m;
    int ta = marks[m];
    int half = std::max(2, static_cast<int>(kFs / std::max(f0[std::clamp(ta, start, end - 1)], 40.0)));
    for (int k = -half; k <= half; ++k) {
      int src = ta + k, dst = t + k;
      if (src < start || src >= end || dst < start || dst >= end) continue;
      double w = 0.5 * (1 + std::cos(kPi * k / half));
      acc[dst - start] += x[src] * w;
      wsum[dst - start] += w;
    }
    int tc = std::clamp(t, start, end - 1);
    ts += kFs / (std::max(f0[tc], 40.0) * std::pow(2.0, shift[tc] / 12.0));
  }

  // 5 ms crossfade into the processed span at each edge to avoid clicks.
  int fade = std::max(1, std::min(len / 2, kFs * 5 / 1000));
  for (int i = 0; i < len; ++i) {
    double processed = acc[i] / std::max(wsum[i], 1.0);
    double edge = std::min(1.0, std::min(i, len - 1 - i) / static_cast<double>(fade));
    y[start + i] = static_cast<float>(processed * edge + x[start + i] * (1 - edge));
  }
}

// Shared core: source pitch per sample (semitones) -> snapped target -> PSOLA correction.
// own_tone is always allowed by the snap; pass a far-away value to disable that.
std::vector<float> CorrectPitch(const std::vector<float>& x, const std::vector<double>& f0,
                                const std::vector<double>& source, int own_tone,
                                const AutotuneSettings& s) {
  int n = static_cast<int>(x.size());
  double alpha = s.retune_ms > 0 ? 1 - std::exp(-1000.0 / (kFs * s.retune_ms)) : 1.0;
  std::vector<double> shift(n);
  int allowed = AllowedNotes(s);
  // Retune speed smooths the correction (target - source), not the output pitch, so with a
  // slow retune the source's own movement (vibrato) passes through and only the average
  // pitch is pulled onto the grid. Each voiced run starts fully corrected.
  double corr = NAN;
  for (int i = 0; i < n; ++i) {
    if (f0[i] <= 0) { corr = NAN; shift[i] = 0; continue; }
    double wanted = Snap(source[i], own_tone, allowed) - source[i];
    corr = std::isnan(corr) ? wanted : corr + alpha * (wanted - corr);
    shift[i] = s.amount * corr;
  }

  // Resynthesize only where a correction is applied (plus a margin), so stretches that are
  // already on pitch keep the renderer's clean output.
  const int margin = kFs * 20 / 1000;
  std::vector<int> need_sum(n + 1, 0);
  for (int i = 0; i < n; ++i) need_sum[i + 1] = need_sum[i] + (std::abs(shift[i]) > 0.005);
  auto active = [&](int i) {
    return f0[i] > 0 && need_sum[std::min(n, i + margin + 1)] > need_sum[std::max(0, i - margin)];
  };
  std::vector<float> y = x;
  for (int i = 0; i < n;) {
    if (!active(i)) { ++i; continue; }
    int start = i;
    while (i < n && active(i)) ++i;
    Psola(x, y, f0, shift, start, i);
  }
  return y;
}

}  // namespace

AutotuneSettings SettingsFromFlags(const UtauArgs& a) {
  AutotuneSettings s;
  s.amount = std::clamp(a.Flag("Ta", 100), 0, 100) / 100.0;
  s.key = ((a.Flag("Tk", 0) % 12) + 12) % 12;
  s.scale = std::clamp(a.Flag("Ts", 2), 0, static_cast<int>(kScales.size()) - 1);
  s.retune_ms = std::max(0, a.Flag("Tr", 0));
  s.mask = std::clamp(a.Flag("Tm", 0), 0, 4095);
  return s;
}

std::vector<float> ApplyAutotune(const std::vector<float>& x, const Stage1Result& stage1,
                                 const UtauArgs& a, const AutotuneSettings& s) {
  int n = static_cast<int>(x.size());
  double step_ms = PitchStepMs(a.tempo);
  std::vector<double> f0(n), source(n);
  for (int i = 0; i < n; ++i) {
    double t_ms = i * 1000.0 / kFs;
    f0[i] = FrameF0(stage1, t_ms);
    source[i] = a.tone + PitchAt(a.pitches, t_ms / step_ms) / 100.0;   // shared curve
  }
  return CorrectPitch(x, f0, source, a.tone, s);
}

std::vector<float> ApplyAutotuneDetected(const std::vector<float>& x, const Stage1Result& detected,
                                         const AutotuneSettings& s) {
  int n = static_cast<int>(x.size());
  std::vector<double> f0(n), source(n);
  for (int i = 0; i < n; ++i) {
    f0[i] = FrameF0(detected, i * 1000.0 / kFs);
    source[i] = f0[i] > 0 ? 69 + 12 * std::log2(f0[i] / 440.0) : 0;   // MIDI note number
  }
  return CorrectPitch(x, f0, source, -1000, s);
}

}  // namespace kero
