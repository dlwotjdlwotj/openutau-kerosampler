// Test tool: applies the resampler's autotune stage to a recorded vocal.
// Usage: tune_wav in.wav f0.txt out.wav [Ta] [Tk] [Ts] [Tr]
//   f0.txt: frame_ms on the first line, then one f0 (Hz, 0 = unvoiced) per line.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include "../src/autotune_stage.h"
#include "../src/files.h"
using namespace kero;
int main(int argc, char** argv) {
  if (argc < 4) { std::fprintf(stderr, "usage: tune_wav in.wav f0.txt out.wav [Ta Tk Ts Tr]\n"); return 1; }
  std::vector<float> x = ReadWavMono44k(argv[1]);
  Stage1Result det;
  std::ifstream f(argv[2]);
  f >> det.frame_ms;
  for (double v; f >> v;) det.f0.push_back(v);
  AutotuneSettings s;
  if (argc > 4) s.amount = std::atoi(argv[4]) / 100.0;
  if (argc > 5) s.key = std::atoi(argv[5]);
  if (argc > 6) s.scale = std::atoi(argv[6]);
  if (argc > 7) s.retune_ms = std::atoi(argv[7]);
  WriteWavMono16(argv[3], ApplyAutotuneDetected(x, det, s));
  return 0;
}
