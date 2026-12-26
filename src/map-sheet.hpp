#pragma once

// North is -Z. Native and WebGL draw a crop of the same north-up survey.
// One byte per pixel indexes the RGB inks at the start of each gzip stream.
namespace dc::sheet {
constexpr int width=288, height=416, density=4;
constexpr int cols=width*density, rows=height*density;
constexpr int palette=256*3;
enum Ink { Soil, Yard, Water, Tree, OpenRoof, Shutter, Street, Verge, Steel, Lamp };
// Keep the same texture size. The larger municipal sheet covers
// 612 × 884 m, preserving square pixels and a narrow bleed on each axis.
constexpr float extent(int area){return area==4 ? 2.25f : area==3 ? 2.125f : 1.f;}
inline constexpr const char *files[]={
    "switchyard-map.bin.gz","breakwater-map.bin.gz","meridian-map.bin.gz",
#ifdef DC_HIGHCROSS
    "highcross-map.bin.gz",
#endif
#ifdef DC_BLACKPINE
    "blackpine-map.bin.gz",
#endif
};
} // namespace dc::sheet
