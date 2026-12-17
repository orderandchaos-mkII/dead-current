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
// The fourth directory holds field illustrations. Form zero uses the
// original Hollow plate, so that offset stays empty.
constexpr int study=views, forms=4, district=study+1, places=2, paper=district+1, papers=8;
constexpr int slots=count*views+forms+places+papers;
constexpr int slot(int id,int view) {
    return (view==paper ? count*views+forms+places : view==district ? count*views+forms : view*count)+id;
}
constexpr int group(int index) {
    return index>=slot(0,paper) ? paper : index>=slot(0,district) ? district : index/count;
}
inline constexpr const char *formName[forms]={"hollow","venin","halo","canker"};
static_assert(sizeof(stems) / sizeof(*stems) == count);
// DCF4 stores little-endian end offsets in view-major order, then independent
// zlib blocks. Equal offsets denote a missing illustration.
constexpr int header = 4 + slots * 4, width = 448, palette = 256 * 3;
constexpr int height(int view) {
    return view == 1 || view==district || view==paper ? width : 672;
}
constexpr int bytes(int view) {
    return palette + width * height(view);
}
bool available(const std::string &path, int id, int view);
bool read(const std::string &path, int id, int view, std::vector<uint8_t> &rgb);
} // namespace folio
} // namespace dc
