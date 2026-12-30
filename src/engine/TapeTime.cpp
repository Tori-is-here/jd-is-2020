#include "Tape.h"

namespace engine {

static const f64 c_ticks = 24.0;

f64 GetTicks(f64 beats) { return c_ticks * beats; }

f64 GetTicksOfHalf(f64 x) { return c_ticks * (2.0 * x); }

f64 GetHalfOfTicks(f64 ticks) { return f32(ticks / c_ticks) / 2.0; }

}  // namespace engine
