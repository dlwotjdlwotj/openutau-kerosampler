#ifndef KERO_WORLDLINE_STAGE_H_
#define KERO_WORLDLINE_STAGE_H_

#include <vector>

#include "utau_args.h"

namespace kero {

// Stage 1 result: the note rendered like OpenUtau's built-in worldline resampler.
struct Stage1Result {
  std::vector<float> samples;
  std::vector<double> f0;   // synthesis f0 per frame (Hz, 0 = unvoiced)
  double frame_ms = 0;
  double start_ms = 0;      // frame time of output sample 0
};

Stage1Result RenderWorldline(const UtauArgs& item);

double PitchStepMs(double tempo);
// Pitch bend value (cents) at a fractional index, linearly interpolated.
double PitchAt(const std::vector<int>& pitches, double pos);

}  // namespace kero

#endif  // KERO_WORLDLINE_STAGE_H_
