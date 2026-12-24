#pragma once

// North is -Z. Native and WebGL draw a crop of the same north-up survey.
// One byte per pixel indexes the RGB inks at the start of each gzip stream.
namespace dc::sheet {
constexpr int width=288, height=416, density=4;
constexpr int cols=width*density, rows=height*density;
constexpr int palette=256*3;
enum Ink { Soil, Yard, Water, Tree, OpenRoof, Shutter, Street, Verge, Steel, Lamp };
inline constexpr const char *files[]={
    "switchyard-map.bin.gz","breakwater-map.bin.gz","meridian-map.bin.gz"
};
} // namespace dc::sheet
