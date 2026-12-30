#pragma once

// Markers for the optional, offline frame-survey build. No clocks, queries,
// switches or per-frame state in either playable client.
namespace dc::trace {
enum Phase {
    Setup, Models, FixedShadows, LiveShadows, Visibility, Prepass, District,
    Sky, Actors, Effects, Weapon, Mips, Film, Hud, Pose, Portrait, Ink, Count
};
#ifdef DC_FRAME_SURVEY
void next(Phase phase);
void tiles(int sky,int lamp,int poles,int live);
bool studyFilm();
#else
inline void next(Phase) {}
inline void tiles(int,int,int,int) {}
#endif
}
