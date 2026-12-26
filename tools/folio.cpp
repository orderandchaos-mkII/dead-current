// Build from the project root with
// c++ -std=c++17 -O2 tools/folio.cpp $(pkg-config --cflags --libs libpng) -lz -o build/folio
#include "../src/archive.hpp"
#include <png.h>
#include <zlib.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
using namespace dc::folio;
using Bytes = std::vector<uint8_t>;
namespace fs = std::filesystem;
using std::string;

fs::path source(const fs::path &art, int id, int view) {
    if (view==paper) return art / "scraps" / (id<4 ? "kestrel.png" : "silt-marsh.png");
    if (view==district) {
        constexpr const char *shots[places]={"Y-track","B-front2","M-reverse","H-avenue","P-works",
                                            "Y-track-night","B-front2-night","M-reverse-night","H-avenue-night","P-works-night"};
        return art / "districts" / "raids" / (string(shots[id])+".png");
    }
    if (view==formHead) return art / "headshots" / (string(formName[id])+".png");
    if (view==study) return art / "horrors" / (string(formName[id])+".png");
    if (view == 2)
        return art / "portraits/traders.png";
    if (!view && (id==19 || id==20)) return art / "horrors" / (string(stems[id])+".png");
    if (id==18 || id>=preview)
        return art / "aftershock" / (view==1 ? "heads" : "figures") / (string(stems[id])+".png");
    auto dir = view == 1 ? "headshots" : id < 3 ? "ink-traders" : id < 18 ? "characters" : "authority";
    return art / dir / (string(stems[id]) + ".png");
}

Bytes sample(const fs::path &file, int id, int view) {
    png_image image{};
    image.version = PNG_IMAGE_VERSION;
    if (!png_image_begin_read_from_file(&image, file.c_str()))
        throw std::runtime_error(file.string() + " " + image.message);
    image.format = PNG_FORMAT_RGB;
    Bytes src(PNG_IMAGE_SIZE(image));
    if (!png_image_finish_read(&image, nullptr, src.data(), 0, nullptr))
        throw std::runtime_error(file.string() + " " + image.message);
    int w = image.width, h = image.height, outH = height(view);
    png_image_free(&image);
    int left = view == 2 ? id * w / 3 + 3 : 0;
    int right = view == 2 ? (id + 1) * w / 3 - 3 : w;
    int top=0;
    if(view==district && w>=h) {
        left=(w-h)/2;
        right=left+h;
    }
    if(view==paper) {
        if(w!=h || w%2 || w<40)throw std::runtime_error("Invalid sheet "+file.string());
        // Retain the full row stride. The margins belong to the printer.
        const int tile=w/2;
        left=(id%2)*tile+4;
        right=left+tile-8;
        top=(id%4/2)*tile+4;
        h=tile-8;
    }
    if (h <= 0 || right <= left || std::abs(double(right - left) / h - double(width) / outH) > .03)
        throw std::runtime_error("Unexpected proportions in " + file.string());
    Bytes rgb(width * outH * 3);
    for (int y = 0; y < outH; ++y)
        for (int x = 0; x < width; ++x) {
            int sum[3]{};
            for (int j = 0; j < 4; ++j)
                for (int i = 0; i < 4; ++i) {
                    int sx = left + (x * 8 + i * 2 + 1) * (right - left) / (width * 8);
                    int sy = top + (y * 8 + j * 2 + 1) * h / (outH * 8);
                    for (int c = 0; c < 3; ++c)
                        sum[c] += src[3 * (sy * w + sx) + c];
                }
            for (int c = 0; c < 3; ++c)
                rgb[3 * (y * width + x) + c] = uint8_t((sum[c] + 8) / 16);
        }
    return rgb;
}

// Build a separate 256-ink palette for each print. Splitting by the square root
// of frequency keeps small, bright accents even on mostly dark illustrations.
struct Bin {
    int sum[3]{}, n = 0;
    uint8_t slot = 0;
    int value(int channel) const { return sum[channel] / n; }
};
int key(const uint8_t *p) {
    return (p[0] >> 3) * 1024 + (p[1] >> 3) * 32 + (p[2] >> 3);
}
void split(Bin **begin, Bin **end, int first, int colors, Bytes &result) {
    if (colors == 1 || end - begin == 1) {
        int total = 0, sum[3]{};
        for (auto p = begin; p != end; ++p) {
            (*p)->slot = uint8_t(first);
            total += (*p)->n;
            for (int c = 0; c < 3; ++c)
                sum[c] += (*p)->sum[c];
        }
        for (int c = 0; c < 3; ++c)
            result[first * 3 + c] = uint8_t((sum[c] + total / 2) / total);
        return;
    }
    int axis = 0, range = -1;
    auto less = [](int c) {
        return
            [c](Bin *a, Bin *b) { return a->value(c) != b->value(c) ? a->value(c) < b->value(c) : a < b; };
    };
    for (int c = 0; c < 3; ++c) {
        auto bounds = std::minmax_element(begin, end, less(c));
        int distance = (*bounds.second)->value(c) - (*bounds.first)->value(c);
        if (distance > range) {
            axis = c;
            range = distance;
        }
    }
    std::sort(begin, end, less(axis));
    double half = 0;
    for (auto p = begin; p != end; ++p)
        half += std::sqrt((*p)->n) * .5;
    auto mid = begin;
    do {
        half -= std::sqrt((*mid++)->n);
    } while (mid < end - 1 && half > 0);
    split(begin, mid, first, colors / 2, result);
    split(mid, end, first + colors / 2, colors / 2, result);
}

Bytes compressPlate(const Bytes &rgb) {
    std::vector<Bin> bins(1 << 15);
    std::vector<Bin *> used;
    for (size_t i = 0; i < rgb.size(); i += 3) {
        Bin &b = bins[key(rgb.data() + i)];
        if (!b.n++)
            used.push_back(&b);
        for (int c = 0; c < 3; ++c)
            b.sum[c] += rgb[i + c];
    }
    Bytes indexed(palette + rgb.size() / 3);
    split(used.data(), used.data() + used.size(), 0, 256, indexed);
    for (size_t i = 0; i < rgb.size(); i += 3)
        indexed[palette + i / 3] = bins[key(rgb.data() + i)].slot;
    uLongf size = compressBound(indexed.size());
    Bytes packed(size);
    if (compress2(packed.data(), &size, indexed.data(), indexed.size(), Z_BEST_COMPRESSION) != Z_OK)
        throw std::runtime_error("Folio compression failed");
    packed.resize(size);
    return packed;
}

void build(const fs::path &art, const fs::path &output, bool partial) {
    auto temporary = output.string() + ".tmp";
    std::ofstream out(temporary, std::ios::binary);
    out.exceptions(std::ios::failbit | std::ios::badbit);
    std::array<uint8_t, header> directory{'D', 'C', 'F', '8'};
    out.write(reinterpret_cast<const char *>(directory.data()), directory.size());
    for (int view = 0; view <= paper; ++view) {
        int n = 0;
        for (int id = 0; id < entries(view); ++id) {
            auto file = source(art, id, view);
            if ((view==study || view==formHead) ? id>0 : (view!=2 || id<3)) {
                if (fs::exists(file)) {
                    Bytes pixels;
                    try {
                        pixels = sample(file, id, view);
                    } catch (const std::runtime_error &e) {
                        if (!partial)
                            throw;
                        std::cerr << "Skipping " << e.what() << '\n';
                    }
                    if (!pixels.empty()) {
                        auto packed = compressPlate(pixels);
                        out.write(reinterpret_cast<const char *>(packed.data()), packed.size());
                        ++n;
                    }
                } else if (!partial)
                    throw std::runtime_error("Missing " + file.string());
            }
            uint32_t offset = uint32_t(out.tellp());
            for (int byte = 0; byte < 4; ++byte)
                directory[4 + slot(id,view) * 4 + byte] = uint8_t(offset >> (8 * byte));
        }
        std::cout << n << (view == 0 ? " full bodies\n" : view == 1 ? " headshots\n" : view==2 ? " first editions\n"  : view == study ? " Hollow variants\n" : view==formHead ? " Hollow headshots\n" : view==district ? " district prints\n" : " scraps\n");
    }
    out.seekp(0);
    out.write(reinterpret_cast<const char *>(directory.data()), directory.size());
    out.close();
    fs::rename(temporary, output);
    std::cout << output << "  " << fs::file_size(output) << " bytes\n";
}
} // namespace

int main(int argc, char **argv) {
    bool partial = argc > 1 && std::string(argv[1]) == "--partial";
    int first = partial ? 2 : 1;
    if (argc > first + 2) {
        std::cerr << "folio [--partial] [art] [assets/folio.bin]\n";
        return 1;
    }
    const std::string output = argc > first + 1 ? argv[first + 1] : "assets/folio.bin";
    try {
        build(argc > first ? argv[first] : "art", output, partial);
    } catch (const std::exception &e) {
        std::remove((output + ".tmp").c_str());
        std::cerr << e.what() << '\n';
        return 1;
    }
}
