// Stage 1: OpenUtau's built-in "worldline" resampler (Worldline.Resample and SynthSegment,
// resampler path), ported from OpenUtau's C# (MIT License, Copyright (c) 2014 StAkira,
// see THIRD_PARTY_NOTICES.txt). The worldline/WORLD engine is linked into this executable.

#include "worldline_stage.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "files.h"
#include "worldline/worldline.h"

namespace kero {

namespace {

constexpr int kFs = kSampleRate;
constexpr int kResamplerPadding = 2;
constexpr double kResamplerVoicedF0 = 40.0;

double ToneToFreq(double tone) { return 440.0 * std::pow(2.0, (tone - 69) / 12.0); }

std::vector<double> F0Of(const std::vector<float>& samples, const AnalysisConfig& cfg, int method) {
  int n = static_cast<int>(samples.size());
  std::vector<double> f0(F0FrameCount(n, cfg.fs, cfg.frame_ms, method));
  int size = F0(samples.data(), n, cfg.fs, cfg.frame_ms, method, f0.data());
  f0.resize(size);
  return f0;
}

// A source's f0 on cfg's frames: its .frq file when there is one, otherwise analyzed.
std::vector<double> SourceF0(const std::string& file, const std::vector<float>& samples,
                             const AnalysisConfig& cfg) {
  Frq frq;
  bool has_frq = LoadFrq(file, &frq);
  auto f0 = F0Of(samples, cfg, has_frq ? -1 : 2);
  if (has_frq) {
    double ratio = static_cast<double>(cfg.hop_size) / frq.hop_size;
    int last = static_cast<int>(frq.f0.size()) - 1;
    for (size_t i = 0; i < f0.size(); ++i) {
      int i0 = std::min(last, static_cast<int>(std::floor(i * ratio)));
      int i1 = std::min(last, static_cast<int>(std::ceil((i + 1) * ratio)));
      double sum = 0;
      int count = 0;
      for (int j = i0; j <= i1; ++j) {
        if (frq.f0[j] > cfg.f0_floor) { sum += frq.f0[j]; ++count; }
      }
      f0[i] = count > 0 ? sum / count : 0.0;
    }
  }
  return f0;
}

struct Segment {
  std::vector<double> f0, sp_env, ap;   // sp_env / ap: [frames * sp_size]
  float wav_max = 0;
  double offset_frac_ms = 0;
};

Segment AnalyzeSegment(AnalysisConfig cfg, const UtauArgs& item) {
  Segment seg;
  auto samples = ReadWavMono44k(item.input_file);
  if (samples.empty()) throw std::runtime_error("empty samples in " + item.input_file);

  auto f0_src = SourceF0(item.input_file, samples, cfg);

  int src_start = std::max(0, static_cast<int>(item.offset / cfg.frame_ms));
  seg.offset_frac_ms = std::max(0.0, item.offset - src_start * cfg.frame_ms);
  double wav_ms = samples.size() / static_cast<double>(kFs) * 1000.0;
  double src_end_ms = item.cutoff < 0 ? -item.cutoff + item.offset : wav_ms - item.cutoff;
  if (src_end_ms > wav_ms + 0.1) throw std::runtime_error("oto error: cutoff exceeds audio duration");
  int src_end = std::min(static_cast<int>(f0_src.size()), static_cast<int>(std::ceil(src_end_ms / cfg.frame_ms)));
  if (src_end <= src_start) throw std::runtime_error("oto error: cutoff before offset");

  for (float s : samples) seg.wav_max = std::max(seg.wav_max, std::abs(s));

  int trim_start = std::max(0, src_start - 2);
  int trim_end = std::min(static_cast<int>(f0_src.size()), src_end + 2);
  src_start -= trim_start;
  src_end -= trim_start;
  f0_src = std::vector<double>(f0_src.begin() + trim_start, f0_src.begin() + trim_end);
  size_t trim_start_sample = static_cast<size_t>(trim_start) * cfg.hop_size;
  size_t trim_end_sample = std::min(samples.size(), static_cast<size_t>(trim_end) * cfg.hop_size);
  std::vector<float> trimmed(static_cast<size_t>(trim_end - trim_start) * cfg.hop_size, 0.0f);
  std::copy(samples.begin() + trim_start_sample, samples.begin() + trim_end_sample, trimmed.begin());

  int sp_size = cfg.fft_size / 2 + 1;
  int src_frames_total = static_cast<int>(f0_src.size());
  std::vector<double> sp_src(static_cast<size_t>(src_frames_total) * sp_size);
  std::vector<double> ap_src(sp_src.size());
  WorldAnalysisF0In(&cfg, trimmed.data(), static_cast<int>(trimmed.size()), f0_src.data(),
                    src_frames_total, sp_src.data(), ap_src.data());

  int src_frames = src_end - src_start;
  std::vector<double> t_dst(static_cast<size_t>(std::ceil(item.dur_required / cfg.frame_ms)));
  {
    double src_length_ms = src_frames * cfg.frame_ms - seg.offset_frac_ms;
    double consonant_speed = std::pow(0.5, 1.0 - item.velocity / 100.0);
    double src_consonant_ms = item.consonant;
    double src_vowel_ms = src_length_ms - src_consonant_ms;
    double dst_length_ms = t_dst.size() * cfg.frame_ms;
    double dst_consonant_ms = src_consonant_ms / consonant_speed;
    double dst_vowel_ms = dst_length_ms - dst_consonant_ms;
    double vowel_speed = dst_vowel_ms > 0 ? std::clamp(src_vowel_ms / dst_vowel_ms, 0.01, 1.0) : 1.0;
    for (size_t i = 0; i < t_dst.size(); ++i) {
      double dst_ms = i * cfg.frame_ms;
      double src_ms = dst_ms < dst_consonant_ms
          ? dst_ms * consonant_speed
          : src_consonant_ms + (dst_ms - dst_consonant_ms) * vowel_speed;
      t_dst[i] = (src_ms + seg.offset_frac_ms) / cfg.frame_ms + src_start;
    }
  }

  size_t n = t_dst.size();
  seg.f0.resize(n);
  seg.sp_env.resize(n * sp_size);
  seg.ap.resize(n * sp_size);
  for (size_t i = 0; i < n; ++i) {
    double pos = std::max(0.0, std::min(t_dst[i], src_frames_total - 1.0));
    int index = static_cast<int>(std::floor(pos));
    double frac = index + 1 < src_frames_total ? pos - index : 0.0;
    int next = std::min(index + 1, src_frames_total - 1);
    seg.f0[i] = f0_src[index] * (1.0 - frac) + f0_src[next] * frac;
    for (int k = 0; k < sp_size; ++k) {
      seg.sp_env[i * sp_size + k] = sp_src[static_cast<size_t>(index) * sp_size + k] * (1.0 - frac) + sp_src[static_cast<size_t>(next) * sp_size + k] * frac;
      seg.ap[i * sp_size + k] = ap_src[static_cast<size_t>(index) * sp_size + k] * (1.0 - frac) + ap_src[static_cast<size_t>(next) * sp_size + k] * frac;
    }
  }
  return seg;
}

double AutoGain(double out_max, double wav_max, double voiced_ratio, int peak_comp) {
  double weight = 1.0 / (1.0 + std::exp(5.0 - 10.0 * voiced_ratio));
  double max = out_max * weight + wav_max * (1.0 - weight);
  return max == 0 ? 1.0 : std::pow(0.5 / max, peak_comp * 0.01);
}

}  // namespace

double PitchStepMs(double tempo) { return 60000.0 / tempo / 480.0 * 5; }

double PitchAt(const std::vector<int>& pitches, double pos) {
  if (pitches.empty()) return 0;
  pos = std::clamp(pos, 0.0, static_cast<double>(pitches.size() - 1));
  size_t index = static_cast<size_t>(std::floor(pos));
  double t = pos - index;
  return index + 1 < pitches.size() ? pitches[index] * (1 - t) + pitches[index + 1] * t : pitches[index];
}

Stage1Result RenderWorldline(const UtauArgs& item) {
  AnalysisConfig config;
  InitAnalysisConfig(&config, kFs, 441, 2048);
  Segment seg = AnalyzeSegment(config, item);
  int sp_size = config.fft_size / 2 + 1;
  double frame_ms = config.frame_ms;

  // Pad edge frames so synthesis settles before the audio that is kept.
  int length = static_cast<int>(seg.f0.size());
  int total = length + 2 * kResamplerPadding;
  std::vector<double> f0(total), sp(static_cast<size_t>(total) * sp_size), ap(sp.size());
  for (int i = 0; i < total; ++i) {
    int src = std::clamp(i - kResamplerPadding, 0, length - 1);
    f0[i] = seg.f0[src];
    std::copy_n(seg.sp_env.begin() + static_cast<size_t>(src) * sp_size, sp_size, sp.begin() + static_cast<size_t>(i) * sp_size);
    std::copy_n(seg.ap.begin() + static_cast<size_t>(src) * sp_size, sp_size, ap.begin() + static_cast<size_t>(i) * sp_size);
  }

  double start_ms = kResamplerPadding * frame_ms + seg.offset_frac_ms;

  // Pitch bend: one value in cents per 5 ticks, from the output start. Unvoiced frames keep f0.
  double step_ms = PitchStepMs(item.tempo);
  for (int i = 0; i < total; ++i) {
    if (f0[i] <= config.f0_floor) continue;
    f0[i] = ToneToFreq(item.tone + PitchAt(item.pitches, (i * frame_ms - start_ms) / step_ms) * 0.01);
  }

  auto constant = [&](double v) { return std::vector<double>(total, v); };
  auto gender = constant(0.5 + 0.005 * std::clamp(item.Flag("g", 0), -100, 100));
  auto tension = constant(0.5 + 0.005 * std::clamp(item.Flag("Mt", 0), -100, 100));
  auto breathiness = constant(0.5 + 0.005 * std::clamp(item.Flag("Mb", 0), -100, 100));
  auto voicing = constant(0.01 * std::clamp(item.Flag("Mv", 100), 0, 100));

  std::vector<double> y(WorldSynthesisSampleCount(total, frame_ms, kFs));
  WorldSynthesis(f0.data(), total, sp.data(), false, sp_size, ap.data(), false, config.fft_size,
                 frame_ms, kFs, y.data(), gender.data(), tension.data(), breathiness.data(), voicing.data());

  int start_sample = std::min(static_cast<int>(y.size()), static_cast<int>(start_ms * kFs / 1000));
  int length_samples = std::min(static_cast<int>(y.size()) - start_sample, static_cast<int>(item.dur_required * kFs / 1000));
  Stage1Result r;
  r.samples.resize(std::max(0, length_samples));
  for (int i = 0; i < length_samples; ++i) r.samples[i] = static_cast<float>(y[start_sample + i]);

  double voiced_ratio = std::count_if(f0.begin(), f0.end(), [](double f) { return f > kResamplerVoicedF0; }) / static_cast<double>(total);
  double out_max = 0;
  for (float s : r.samples) out_max = std::max(out_max, static_cast<double>(std::abs(s)));
  double gain = item.volume * 0.01;
  double auto_gain = AutoGain(out_max, seg.wav_max, voiced_ratio, item.Flag("P", 86));
  if (auto_gain * gain != 1) {
    for (float& s : r.samples) s = static_cast<float>(s * auto_gain * gain);
  }
  r.f0 = std::move(f0);
  r.frame_ms = frame_ms;
  r.start_ms = start_ms;
  return r;
}

}  // namespace kero
