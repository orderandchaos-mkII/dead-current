#pragma once
#include "game.hpp"
#include <stdexcept>
namespace dc {
// Isolate inventory and layout tests from combat while still running every
// timed discovery against the real stock. Search tests use full raid ticks.
inline void finishSearch(Game &g,int id=0) {
    int remaining=storeSize;
    while (g.p[id].searchUntil) {
        if (!remaining--) throw std::runtime_error("Search did not finish");
        g.time=std::max(g.time,int(g.p[id].searchUntil));
        g.updateSearch(id);
    }
    if (g.p[id].opened<0) throw std::runtime_error("Container out of reach");
}
} // namespace dc
