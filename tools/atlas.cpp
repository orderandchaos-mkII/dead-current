// Historical ink sheets only. Use tools/render-icons.py for the live DCI3 atlas.
// This reference packer writes into build/ only. From the project root:
// blender -b --factory-startup --disable-autoexec --python-exit-code 1 -P tools/blender-supplies.py -- --ammo --output build/energy-items.bin.gz
// c++ -std=c++17 -Isrc tools/atlas.cpp $(pkg-config --cflags --libs libpng) -lz -o build/atlas
// ./build/atlas
#include "gear.hpp"
#include <cstring>
#include <png.h>
#include <zlib.h>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace dc;
constexpr int legacyCount=KiteSpark+1;
using InventorySizes = std::array<uint8_t,legacyCount*2>;
using InventoryOrigins = std::array<uint16_t,legacyCount*2>;

// DCI2 packs cutouts in catalogue order using their true widths. Four
// transparent texels on every side protect neighbouring cells when filtered.
// Derive offsets once at load time and use the same layout in the baker.
inline InventoryOrigins inventoryOrigins(const InventorySizes &sizes) {
    InventoryOrigins result{};
    int x=0,y=0;
    for (int i=0;i<legacyCount;++i) {
        int w=sizes[i*2], h=sizes[i*2+1];
        if (!w || !h || std::max(w,h)!=92)
            throw std::runtime_error("Invalid inventory art bounds");
        if (x+w+8>1024) {
            x=0;
            y+=100;
        }
        if (y+100>512) throw std::runtime_error("Inventory artwork exceeds atlas");
        result[2*i]=x+4;
        result[2*i+1]=y+4;
        x+=w+8;
    }
    return result;
}
using Bytes = std::vector<uint8_t>;
struct Page {
    const char *file;
    Item cells[9];
    int x[3][2], y1, y2;
};
static constexpr Page pages[] = {
    {"supplies", {Water, Ration, Patch, Cell, Bandage, Trauma, Stim, Salts, Glowstick}, {{396,827},{396,827},{396,827}}, 422,834},
    {"field", {Flare, Torch, NightGlass, Liner, Satchel, Courier, Survey, Hauler, Webbing}, {{416,821},{416,821},{416,821}}, 409,803},
    {"equipment", {Shell, Visor, Weave, Carapace, Lumen, Vesper, Kite, Motor, Cable}, {{408,823},{408,823},{408,823}}, 426,835},
    {"modules", {Prism, Oracle, Reservoir, Flux, Hush, Surge, Echo, Glass, Circuit}, {{398,846},{407,827},{412,816}}, 435,818},
    {"salvage", {Tape, Amber, Pearl, Recording, Sample, BlackBox, Cassette, Coil, Idol}, {{418,829},{483,774},{428,838}}, 415,824}
};
int main() {
    static_assert(Idol==44 && Antiserum==45 && LumenShard==50 && legacyCount==53);
    InventorySizes sizes{};
    std::array<Bytes,legacyCount> images;
    for (auto &page : pages) {
        std::string path = "art/ink-items/" + std::string(page.file) + ".png";
        png_image image{};
        image.version = PNG_IMAGE_VERSION;
        if (!png_image_begin_read_from_file(&image, path.c_str()) || image.width != 1254 || image.height != 1254)
            throw std::runtime_error(path);
        image.format = PNG_FORMAT_RGBA;
        Bytes rgba(PNG_IMAGE_SIZE(image));
        if (!png_image_finish_read(&image, nullptr, rgba.data(), 0, nullptr))
            throw std::runtime_error(image.message);
        png_image_free(&image);
        int ys[] = {0, page.y1, page.y2, 1254};
        auto pixel = [&](int x, int y) { return &rgba[(y * 1254 + x) * 4]; };
        for (int n = 0; n < 9; n++) {
            Item k = page.cells[n];
            int col = n % 3, row = n / 3;
            int xs[] = {0, page.x[row][0], page.x[row][1], 1254};
            int x0 = 1254, y0 = 1254, x1 = 0, y1 = 0;
            for (int y = ys[row]; y < ys[row + 1]; y++)
                for (int x = xs[col]; x < xs[col + 1]; x++)
                    if (pixel(x, y)[3] > 48) {
                        x0 = std::min(x0, x); x1 = std::max(x1, x + 1);
                        y0 = std::min(y0, y); y1 = std::max(y1, y + 1);
                    }
            if (x1 - x0 < 50 || y1 - y0 < 50 || sizes[k * 2])
                throw std::runtime_error(items[k].name);
            if (x0 == xs[col] || x1 == xs[col+1] || y0 == ys[row] || y1 == ys[row+1])
                throw std::runtime_error(std::string("Art crosses gutter at ") + items[k].name);
            float scale = 92.f / std::max(x1 - x0, y1 - y0);
            int w = sizes[k * 2] = std::round((x1 - x0) * scale);
            int h = sizes[k * 2 + 1] = std::round((y1 - y0) * scale);
            Bytes &image=images[k];
            image.resize(w*h*4);
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++) {
                    // Filter in premultiplied colour, then return to straight alpha for the UI.
                    int sums[4]{};
                    for (int v = 0; v < 6; v++)
                        for (int u = 0; u < 6; u++) {
                            auto p = pixel(x0 + (x * 12 + 2 * u + 1) * (x1 - x0) / (w * 12),
                                           y0 + (y * 12 + 2 * v + 1) * (y1 - y0) / (h * 12));
                            for (int c = 0; c < 3; c++) sums[c] += p[c] * p[3];
                            sums[3] += p[3];
                        }
                    if (!sums[3]) continue;
                    int dest = (y*w+x)*4;
                    for (int c = 0; c < 3; c++) image[dest + c] = sums[c] / sums[3];
                    image[dest + 3] = (sums[3] + 18) / 36;
                }
        }
    }
    // Blender source plates contain one row of 100-pixel cells. Extract
    // the exact reviewed RGBA samples without a second resampling pass.
    auto plate=[&](const char *path, Item first, int count) {
        auto file=gzopen(path,"rb");
        if (!file) throw std::runtime_error(std::string("Missing plate ")+path);
        char magic[4];
        int width=count*100;
        Bytes rgba(width*100*4);
        bool valid=gzread(file,magic,4)==4 && !std::memcmp(magic,"DCI1",4) &&
                   gzread(file,sizes.data()+first*2,count*2)==count*2 &&
                   gzread(file,rgba.data(),rgba.size())==int(rgba.size()) && gzgetc(file)==-1 && gzeof(file);
        if (gzclose(file)!=Z_OK || !valid) throw std::runtime_error(path);
        for (int i=0;i<count;++i) {
            int k=first+i,w=sizes[2*k],h=sizes[2*k+1];
            if (!w || !h || std::max(w,h)!=92) throw std::runtime_error(items[k].name);
            auto &img=images[k];
            img.resize(w*h*4);
            for (int y=0;y<h;++y)
                std::memcpy(img.data()+y*w*4,rgba.data()+((y+4)*width+4+i*100)*4,w*4);
        }
    };
    plate("assets/escape-items.bin.gz",Antiserum,5);
    plate("build/energy-items.bin.gz",LumenShard,3);
    const auto origins=inventoryOrigins(sizes);
    Bytes atlas(1024*512*4);
    for (int k=0;k<legacyCount;++k) {
        int x=origins[2*k],y=origins[2*k+1],w=sizes[2*k],h=sizes[2*k+1];
        for (int j=0;j<h;++j)
            std::memcpy(atlas.data()+((y+j)*1024+x)*4,images[k].data()+j*w*4,w*4);
    }
    auto f = gzopen("build/ink-edition.bin.gz", "wb9");
    if (!f || gzwrite(f, "DCI2", 4)!=4 || gzwrite(f, sizes.data(), sizes.size())!=int(sizes.size()) ||
        gzwrite(f, atlas.data(), atlas.size())!=int(atlas.size()) || gzclose(f) != Z_OK)
        return 1;
    std::cout << int(legacyCount) << " items packed into 1024 x 512 RGBA\n";
}
