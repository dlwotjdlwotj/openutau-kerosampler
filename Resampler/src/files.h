#ifndef KERO_FILES_H_
#define KERO_FILES_H_

#include <cstdio>
#include <string>
#include <vector>

namespace kero {

constexpr int kSampleRate = 44100;

// fopen for a UTF-8 path (wide API on Windows, so non-ASCII folders work).
FILE* OpenFile(const std::string& utf8_path, const char* mode);
bool FileExists(const std::string& utf8_path);

// PCM / float WAV as mono (first channel, as OpenUtau's ToMono(1, 0)) at 44.1 kHz.
std::vector<float> ReadWavMono44k(const std::string& path);

// Mono 16-bit 44.1 kHz, as OpenUtau's Wave.WriteMono16Wav.
void WriteWavMono16(const std::string& path, const std::vector<float>& samples);

// UTAU .frq (FREQ0003) next to the wav as name_wav.frq. Empty f0 when missing.
struct Frq {
  int hop_size = 0;
  std::vector<double> f0;
};
bool LoadFrq(const std::string& wav_path, Frq* frq);

}  // namespace kero

#endif  // KERO_FILES_H_
