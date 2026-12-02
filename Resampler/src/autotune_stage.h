#ifndef KERO_AUTOTUNE_STAGE_H_
#define KERO_AUTOTUNE_STAGE_H_

#include <vector>

#include "utau_args.h"
#include "worldline_stage.h"

namespace kero {

// Defaults apply to every note rendered with this resampler, so selecting it for a track
// autotunes the whole track. Flags (set per project via expression defaults) override them.
struct AutotuneSettings {
  double amount = 1.0;     // Ta 0..100 -> 0..1
  int key = 0;             // Tk 0 = C ... 11 = B
  int scale = 2;           // Ts 0 major, 1 natural minor, 2 chromatic (no key needed)
  double retune_ms = 0;    // Tr, 0 = instant hard tune
  int mask = 0;            // Tm custom notes, bit 0 = C ... bit 11 = B; 0 = use key + scale
};

AutotuneSettings SettingsFromFlags(const UtauArgs& args);

// Snaps the pitch (decided from the shared pitch bend curve) and applies the correction
// to the rendered audio with TD-PSOLA.
std::vector<float> ApplyAutotune(const std::vector<float>& x, const Stage1Result& stage1,
                                 const UtauArgs& args, const AutotuneSettings& s);

// Same correction for a recorded voice: the source pitch comes from detected f0 frames
// (detected.f0 / frame_ms / start_ms; samples unused) instead of the score curve.
std::vector<float> ApplyAutotuneDetected(const std::vector<float>& x, const Stage1Result& detected,
                                         const AutotuneSettings& s);

}  // namespace kero

#endif  // KERO_AUTOTUNE_STAGE_H_
