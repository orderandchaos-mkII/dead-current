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
// Upper skyline batches encode world Y in a second signed local cell.
inline constexpr float batchOriginY(float layer) { return layer==5.f?96.f:0.f; }
inline constexpr int surface=full?2048:512;
inline constexpr int batches=full?4096:512;
inline constexpr float edge=full?380.f:85.65f;
inline constexpr float across=full?209.f:edge;
#ifdef DC_HIGHCROSS
inline constexpr int highcross=3;
#else
inline constexpr int highcross=-1;
#endif
#ifdef DC_BLACKPINE
inline constexpr int blackpine=4;
#else
inline constexpr int blackpine=-1;
#endif
inline constexpr float widthLimit(int area) {return area==blackpine?322.f:area==highcross?302.f:across;}
inline constexpr float depthLimit(int area) {return area==blackpine?452.f:area==highcross?422.f:edge;}
inline constexpr float maxAcross=widthLimit(blackpine==4?4:3), maxEdge=depthLimit(blackpine==4?4:3);
inline constexpr const char *slug(int area) {
    return area==4?"blackpine":area==3?"highcross":area==2?"meridian":area==1?"breakwater":"switchyard";
}
#ifdef DC_FULL_DISTRICTS
inline constexpr const char *profile=trial?"AfterDarkTrial":"DeadCurrentAfterDark";
#else
inline constexpr const char *profile=trial?"DistrictTrial":"DeadCurrent";
#endif
}
