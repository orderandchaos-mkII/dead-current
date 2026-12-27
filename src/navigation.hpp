#pragma once
#include "horror-space.hpp"

namespace dc::nav {
void prepare(WorldState state);
#ifdef DC_HIGHCROSS
void assets(const std::string &directory);
#ifndef DC_WEB
bool bake(const std::string &path,int district);
#endif
#endif
void reset(int area);
// A door command can invalidate a planned turn before the actor reaches it.
bool interrupted(Vec from,const vector<Vec> &route,WorldState state,uint16_t &known);
Vec steer(Game &g,int id);
// Human routes can trade a walking detour for a measured crossing.
// No extra graph edges are exposed to horror bodies or floor searches.
enum class Intent { Quiet, Travel, Hurry, Attack };
bool shortcut(Game &g,int id,vector<Vec> &path,Vec goal,float pace,Intent intent);
Vec stalk(Game &g,int id);
// An explicit jump keeps the facing and speed at the instant of launch.
// The pursuit planner only requests a crossing with enough forward motion.
bool jump(Game &g,int id);
bool tryLeap(Game &g,int id,float entry=-1);
void advanceLeap(Game &g,int id);
bool crossBarrier(Game &g,int source);
bool leapClear(Vec from,Vec to,float feet0,float feet1,WorldState bits,Hull hull);
// A grounded test treats a walkable crate top as a solid column.
bool crossingClear(const Actor &a,WorldState bits);
bool horrorPath(Vec from,Vec goal,WorldState bits,Hull hull,vector<Vec> &out);
bool approach(Vec from,Vec goal,WorldState bits,Hull hull,vector<Vec> &out);
Vec nextCorner(Vec from,WorldState bits,Hull hull,vector<Vec> &path);
// Local steering for walkers on the same side. Never pushes either body.
Vec pass(Game &g,int id,Vec step);
// Same square footprint as move(). No rendering or physics-library dependency.
bool walkable(Vec from,Vec to,WorldState state,float radius=.36f);
bool broadPath(Vec from,Vec goal,WorldState state,float radius,vector<Vec> &out);
Vec nextCorner(Vec from,WorldState bits,float radius,vector<Vec> &path);
// Returns a stack. The next corner is at the back and the goal is at the front.
// Avoidance uses fixed nest and post locations, never a hidden actor's position.
bool path(Vec from,Vec goal,WorldState state,vector<Vec> &out,
          const Game *avoid=nullptr,float postMargin=0,bool avoidNests=true);
#ifdef DC_FULL_DISTRICTS
// Keep an indoor search party in its own building, even when an
// external shortcut would be cheaper.
bool floorPath(Vec from,Vec goal,WorldState state,vector<Vec> &out,const trial::Interior &room);
#endif
struct Stats {
    size_t nodes, links, bytes;
};
Stats stats(WorldState state,float radius=.36f);
} // namespace dc::nav
