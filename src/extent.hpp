#pragma once

namespace dc::mapSize {
// The workshop build is deliberately separate. Its larger vertex packing,
// spatial index and local-only profiles must agree in all translation units.
#ifdef DC_DISTRICT_TRIAL
inline constexpr bool trial=true;
#else
inline constexpr bool trial=false;
#endif
inline constexpr int half=trial?512:96;
inline constexpr int units=trial?64:256;
inline constexpr int surface=trial?2048:512;
inline constexpr int batches=trial?4096:512;
inline constexpr float edge=trial?380.f:85.65f;
inline constexpr float across=trial?209.f:edge;
inline constexpr const char *profile=trial?"DistrictTrial":"DeadCurrent";
}
