#pragma once
#include "render.hpp"
#include <ft2build.h>
#include FT_FREETYPE_H

namespace dc {
// Both the desktop renderer and the offline web packer use this rasterizer.
inline void bakeType(vector<uint8_t> &pixels, Typeface &display, Typeface &body, const string &dir) {
    // Reserve two 232-row strips above the solid rectangle swatch at y=476.
    // Lay out tall glyphs first, leaving gutters for the small HUD mip levels.
    FT_Library lib;
    if (FT_Init_FreeType(&lib))
        throw std::runtime_error("FreeType unavailable");
    auto raster = [&](FT_Face face, Typeface &type, bool heading, int em) {
        if (FT_Set_Pixel_Sizes(face, 0, em))
            return false;
        array<int, 95> order{};
        auto &glyph = type.glyph;
        for (int ch = 32; ch < 127; ch++) {
            if (!FT_Get_Char_Index(face, ch) || FT_Load_Char(face, ch, FT_LOAD_RENDER))
                return false;
            auto g = face->glyph;
            const auto &b = g->bitmap;
            if (b.width > 192 || b.rows > 192 || (b.width && b.pixel_mode != FT_PIXEL_MODE_GRAY))
                return false;
            order[ch - 32] = ch;
            glyph[ch] = {0, 0, float(b.width), float(b.rows), float(g->bitmap_left),
                         float(g->bitmap_top), g->advance.x / 64.f};
        }
        std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return glyph[a].h > glyph[b].h; });
        constexpr int pad = 6, strip = 232;
        int x = pad, y = pad, height = 0;
        for (int ch : order) {
            auto &g = glyph[ch];
            if (!g.w)
                continue;
            if (x + g.w + pad > 1024) {
                x = pad;
                y += height + 2 * pad;
                height = 0;
            }
            if (y + g.h + pad > strip)
                return false;
            g.u = x / 1024.f;
            g.v = (y + (heading ? 0 : strip)) / 1024.f;
            x += int(g.w) + 2 * pad;
            height = std::max(height, int(g.h));
        }
        // Match cap height across families. Only the mono heading fallback
        // needs narrowing. Tighten word spaces to keep padded labels aligned.
        const float cap = glyph['H'].y;
        if (cap < em * .4f || cap > em * 1.2f)
            return false;
        type.sy = (heading ? .755f : .735f) / cap;
        type.sx = type.sy * (heading && FT_IS_FIXED_WIDTH(face) ? .892f : 1.f);
        glyph[' '].advance = std::min(glyph[' '].advance, .33f / type.sx);
        for (int ch : order) {
            const auto &g = glyph[ch];
            if (!g.w)
                continue;
            if (FT_Load_Char(face, ch, FT_LOAD_RENDER))
                return false;
            const auto &b = face->glyph->bitmap;
            if (b.width != g.w || b.rows != g.h || b.pixel_mode != FT_PIXEL_MODE_GRAY)
                return false;
            int start = int(g.v * 1024) * 1024 + int(g.u * 1024);
            for (int j = 0; j < int(g.h); ++j)
                for (int i = 0; i < int(g.w); ++i)
                    pixels[(start + j * 1024 + i) * 4 + 3] = b.buffer[j * b.pitch + i];
        }
        return true;
    };
    auto load = [&](Typeface &type, bool heading, std::initializer_list<const char *> names) {
        auto attempt = [&](const char *path) {
            FT_Face face;
            if (!path || !*path || FT_New_Face(lib, path, 0, &face))
                return false;
            bool ready = raster(face, type, heading, 52) || raster(face, type, heading, 44) ||
                         raster(face, type, heading, 36);
            FT_Done_Face(face);
            return ready;
        };
        if (attempt(std::getenv(heading ? "DC_FONT_DISPLAY" : "DC_FONT_BODY")) ||
            attempt(std::getenv("DC_FONT")))
            return true;
        for (const char *name : names)
            if (attempt((dir + "fonts/" + name).c_str()))
                return true;
        return false;
    };
    bool haveDisplay = load(display, true, {"D-DINCondensed-Bold.otf", "D-DINCondensed-Bold.ttf",
                                            "D-DIN-Condensed-Bold.ttf", "OverpassMono-Bold.ttf"});
    bool haveBody = load(body, false, {"SpaceGrotesk-SemiBold.ttf", "SpaceGrotesk-Medium.ttf",
                                       "Inter-SemiBold.ttf"});
    FT_Done_FreeType(lib);
    if (!haveDisplay && !haveBody)
        throw std::runtime_error("Restore the fonts in " + dir + "fonts/ or set DC_FONT");
    if (!haveDisplay)
        display = body;
    if (!haveBody)
        body = display;
}
} // namespace dc
