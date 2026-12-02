#ifndef KERO_UTAU_ARGS_H_
#define KERO_UTAU_ARGS_H_

#include <map>
#include <string>
#include <vector>

namespace kero {

// Standard UTAU resampler command line, as OpenUtau's ExeResampler writes it:
// in out tone velocity flags offset length consonant cutoff volume modulation !tempo pitchbend
struct UtauArgs {
  std::string input_file;
  std::string output_file;
  int tone = 60;              // MIDI note number
  double velocity = 100;      // consonant speed, 100 = unchanged
  double offset = 0;          // ms
  double dur_required = 0;    // ms
  double consonant = 0;       // ms
  double cutoff = 0;          // ms, negative = length from offset
  double volume = 100;
  double modulation = 0;
  double tempo = 120;
  std::vector<int> pitches;   // cents relative to tone, one per 5 ticks
  std::map<std::string, int> flags;

  int Flag(const std::string& name, int default_value) const {
    auto it = flags.find(name);
    return it == flags.end() ? default_value : it->second;
  }
};

UtauArgs ParseArgs(const std::vector<std::string>& args);
int ToneFromName(const std::string& name);
std::map<std::string, int> ParseFlags(const std::string& s);
std::vector<int> DecodePitchBend(const std::string& s);

}  // namespace kero

#endif  // KERO_UTAU_ARGS_H_
