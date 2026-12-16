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
    "moth",       "toll",  "constable", "inspector", "breaker", "signalman",   "marsh-patrol", "collector",
    "nell",       "hesh", "sable",     "orrin",     "rue",         "caller"};
constexpr int preview = 24, count = 30, views = 3, slots = count * views;
static_assert(sizeof(stems) / sizeof(*stems) == count);
// DCF1: little-endian end offsets in view-major order, then independent
// zlib blocks. Equal offsets denote a missing illustration.
constexpr int header = 4 + slots * 4, width = 448, palette = 256 * 3;
constexpr int height(int view) {
    return view == 1 ? width : 672;
}
constexpr int bytes(int view) {
    return palette + width * height(view);
}
bool available(const std::string &path, int id, int view);
bool read(const std::string &path, int id, int view, std::vector<uint8_t> &rgb);
} // namespace folio
} // namespace dc
