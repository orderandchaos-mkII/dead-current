#pragma once
#include <cstdint>
#include <string>
#include <vector>

union SDL_Event;
namespace dc {
struct App;
bool archiveEvent(App &app, const SDL_Event &event);
namespace folio {
inline constexpr const char *stems[] = {
    "mara",       "vale",  "ion",       "courier",   "warden",  "lamplighter", "mire-runner",  "switchback",
    "linekeeper", "choir", "undertide", "listener",  "hart",    "porter",      "bell",         "hollow",
    "moth",       "toll",  "caller", "negative", "kiln", "constable", "inspector", "breaker", "signalman",   "marsh-patrol", "collector",
    "nell",       "hesh", "sable",     "orrin",     "rue"};
constexpr int authority=21, preview=27, count=32, views=3;
constexpr bool creature(int id) {return id>=9 && id<authority && id!=15;}
// Form zero reuses the original Hollow body and head. Reserve its two
// offsets to index the remaining forms by their game IDs.
constexpr int study=views, forms=4, formHead=study+1, district=formHead+1, places=10, paper=district+1, papers=8;
constexpr int entries(int view) {
    return view==paper ? papers : view==district ? places :
           view==study || view==formHead ? forms : count;
}
constexpr int slot(int id,int view) {
    for(int v=0;v<view;++v) id+=entries(v);
    return id;
}
constexpr int slots=slot(0,paper+1);
constexpr int group(int index) {
    for(int v=0;v<=paper;++v) {
        if(index<entries(v))return v;
        index-=entries(v);
    }
    return -1;
}
inline constexpr const char *formName[forms]={"hollow","venin","halo","canker"};
static_assert(sizeof(stems) / sizeof(*stems) == count);
// DCF8 stores little-endian end offsets in view-major order, then independent
// zlib blocks. Equal offsets denote a missing illustration.
constexpr int header = 4 + slots * 4, width = 448, palette = 256 * 3;
constexpr int height(int view) {
    return view == 1 || view==formHead || view==district || view==paper ? width : 672;
}
constexpr int bytes(int view) {
    return palette + width * height(view);
}
bool available(const std::string &path, int id, int view);
bool read(const std::string &path, int id, int view, std::vector<uint8_t> &rgb);
} // namespace folio
} // namespace dc
