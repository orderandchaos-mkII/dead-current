#pragma once
#include "navigation.hpp"

// Same entrances, same destination. Compare the streets across the
// nearest checkpoints with the service roads around them. These pins
// guide the survey walker, never the AI or the player's spawn selection.
namespace dc::highcrossStudy {
constexpr Vec lanes[clients][3]={
    {{-194,-380},{-194,-273},{-184,-156}}, // washing yards
    {{-96,-380},{-96,-244},{-96,-156}},    // garden wall
    {{268,-393},{268,-295},{278,-184}},    // hospital deliveries
    {{-251,384},{-273,286},{-273,192}},     // west cold stores
    {{-34,384},{-33,284},{-35,271}},        // hire cars
    {{163,384},{164,289},{189,244}},        // tram depot
};

inline bool trace(int slot,bool skirt,WorldState state,vector<Vec> &path) {
    const auto &spawns=world(state).spawns;
    Vec from=spawns[slot];
    path.clear();
    const auto via=[&](Vec to) {
        vector<Vec> leg;
        if(blocked(to,state) || !nav::path(from,to,state,leg))return false;
        // nav::path uses the last element for the next waypoint.
        path.insert(path.begin(),leg.begin(),leg.end());
        from=to;
        return true;
    };
    if(skirt)for(Vec p:lanes[slot])if(!via(p))return false;
    return via(spawns[(slot+clients/2)%clients]);
}
}
