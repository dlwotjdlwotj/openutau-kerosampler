#include "utau_args.h"

#include <cctype>
#include <cstdlib>
#include <stdexcept>

namespace kero {

namespace {

double D(const std::string& s) {
  // Locale-independent: OpenUtau writes invariant-culture numbers.
  char* end = nullptr;
  double v = std::strtod(s.c_str(), &end);
  if (end == s.c_str()) throw std::runtime_error("bad number: " + s);
  return v;
}

const char* kB64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

int B64Value(char c) {
  for (int i = 0; i < 64; ++i) if (kB64[i] == c) return i;
  return 0;
}

}  // namespace

UtauArgs ParseArgs(const std::vector<std::string>& a) {
  if (a.size() < 2) {
    throw std::runtime_error(
        "usage: kerosampler in.wav out.wav tone velocity flags offset length consonant cutoff volume modulation !tempo pitchbend");
  }
  UtauArgs r;
  r.input_file = a[0];
  r.output_file = a[1];
  if (a.size() > 2) r.tone = ToneFromName(a[2]);
  if (a.size() > 3) r.velocity = D(a[3]);
  if (a.size() > 4) r.flags = ParseFlags(a[4]);
  if (a.size() > 5) r.offset = D(a[5]);
  if (a.size() > 6) r.dur_required = D(a[6]);
  if (a.size() > 7) r.consonant = D(a[7]);
  if (a.size() > 8) r.cutoff = D(a[8]);
  if (a.size() > 9) r.volume = D(a[9]);
  if (a.size() > 10) r.modulation = D(a[10]);
  if (a.size() > 11) r.tempo = D(a[11][0] == '!' ? a[11].substr(1) : a[11]);
  if (a.size() > 12) r.pitches = DecodePitchBend(a[12]);
  return r;
}

int ToneFromName(const std::string& name) {
  static const char* names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  size_t split = name.size() > 1 && (name[1] == '#' || name[1] == 'b') ? 2 : 1;
  std::string key = name.substr(0, split);
  int octave = std::atoi(name.c_str() + split);
  int in_octave = -1;
  for (int i = 0; i < 12; ++i) if (key == names[i]) in_octave = i;
  if (in_octave < 0 && key.size() == 2 && key[1] == 'b') {
    for (int i = 0; i < 12; ++i) if (key.substr(0, 1) == names[i]) in_octave = (i + 11) % 12;
  }
  if (in_octave < 0) throw std::runtime_error("bad tone name: " + name);
  return 12 * (octave + 1) + in_octave;
}

// Known flags only (longest names first); anything else in the string is skipped.
std::map<std::string, int> ParseFlags(const std::string& s) {
  static const char* known[] = {"Mt", "Mb", "Mv", "Ta", "Tk", "Ts", "Tr", "Tm", "g", "P"};
  std::map<std::string, int> flags;
  size_t i = 0;
  while (i < s.size()) {
    bool matched = false;
    for (const char* name : known) {
      size_t len = std::char_traits<char>::length(name);
      if (s.compare(i, len, name) != 0) continue;
      size_t j = i + len;
      size_t num = j;
      if (num < s.size() && (s[num] == '-' || s[num] == '+')) ++num;
      if (num >= s.size() || !std::isdigit(static_cast<unsigned char>(s[num]))) continue;
      while (num < s.size() && std::isdigit(static_cast<unsigned char>(s[num]))) ++num;
      flags[name] = std::atoi(s.substr(j, num - j).c_str());
      i = num;
      matched = true;
      break;
    }
    if (!matched) ++i;
  }
  return flags;
}

// 12-bit base64 pairs with "#n#" run-length repeats of the previous value.
std::vector<int> DecodePitchBend(const std::string& s) {
  std::vector<int> values;
  size_t i = 0;
  while (i < s.size()) {
    if (s[i] == '#') {
      size_t end = s.find('#', i + 1);
      if (end == std::string::npos) break;
      int repeat = std::atoi(s.substr(i + 1, end - i - 1).c_str());
      int last = values.empty() ? 0 : values.back();
      values.insert(values.end(), repeat, last);
      i = end + 1;
    } else if (i + 1 < s.size()) {
      int v = (B64Value(s[i]) << 6) | B64Value(s[i + 1]);
      values.push_back(v >= 2048 ? v - 4096 : v);
      i += 2;
    } else {
      break;
    }
  }
  return values;
}

}  // namespace kero
