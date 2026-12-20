#pragma once

namespace dc::mapSize {
// All playable targets share the district stream. The short geometry
// is only used in unit tests that rely on the old fixed coordinates.
#ifdef DC_FULL_DISTRICTS
inline constexpr bool full=true;
#else
inline constexpr bool full=false;
#endif
#ifdef DC_DISTRICT_TRIAL
inline constexpr bool trial=true;
#else
inline constexpr bool trial=false;
#endif
inline constexpr int half=full?512:96;
inline constexpr int units=full?64:256;
inline constexpr int localUnits=full?512:units;
inline constexpr int surface=full?2048:512;
inline constexpr int batches=full?4096:512;
inline constexpr float edge=full?380.f:85.65f;
inline constexpr float across=full?209.f:edge;
#ifdef DC_FULL_DISTRICTS
inline constexpr const char *profile=trial?"AfterDarkTrial":"DeadCurrentAfterDark";
#else
inline constexpr const char *profile=trial?"DistrictTrial":"DeadCurrent";
#endif
}
