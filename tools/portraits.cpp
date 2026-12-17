// Pack the square portrait prints, archive thumbnails and paper into the
// unused space beside the field folio. This is an offline asset compiler.
// c++ -std=c++17 -Isrc -O2 tools/portraits.cpp $(pkg-config --cflags --libs libpng) -lz -o build/portraits
#include "archive.hpp"
#include "portrait_atlas.hpp"
#include <png.h>
#include <zlib.h>
#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

int main() {
    using namespace dc;
    using namespace portraits;
    std::vector<unsigned char> pixels(width * height * 4, 0);
    auto pack = [&](const std::string &file, Rect r) {
        png_image image{};
        image.version = PNG_IMAGE_VERSION;
        if (!png_image_begin_read_from_file(&image, file.c_str()) || image.width != image.height ||
            image.width < r.size)
            throw std::runtime_error("Expected a square print in " + file);
        image.format = PNG_FORMAT_RGB;
        std::vector<unsigned char> rgb(PNG_IMAGE_SIZE(image));
        if (!png_image_finish_read(&image, nullptr, rgb.data(), 0, nullptr))
            throw std::runtime_error(image.message);
        const int src = image.width;
        png_image_free(&image);
        const int w = r.inner(), samples = std::clamp((src + w - 1) / w, 5, 24), total = samples * samples;
        if (r.x < 0 || r.y < 0 || r.x + r.size > width || r.y + r.size > height)
            throw std::runtime_error("Portrait overflow");
        for (int j = 0; j < r.size; j++)
            for (int i = 0; i < r.size; i++) {
                auto dest = pixels.data() + ((r.x + i) + (r.y + j) * width) * 4;
                if (dest[3])
                    throw std::runtime_error("Overlapping portraits");
                int x = std::clamp(i - r.inset, 0, w - 1), y = std::clamp(j - r.inset, 0, w - 1);
                int sum[3]{};
                for (int v = 0; v < samples; v++)
                    for (int u = 0; u < samples; u++) {
                        int sx = ((2 * samples * x + 2 * u + 1) * src) / (2 * samples * w);
                        int sy = ((2 * samples * y + 2 * v + 1) * src) / (2 * samples * w);
                        for (int c = 0; c < 3; c++)
                            sum[c] += rgb[(sy * src + sx) * 3 + c];
                    }
                for (int c = 0; c < 3; c++)
                    dest[c] = (sum[c] + total / 2) / total;
                dest[3] = 255;
            }
    };
    for (int i = 0; i < folio::count; i++)
        pack((i!=18 && i<folio::preview ? "art/headshots/" : "art/aftershock/heads/") + std::string(folio::stems[i]) + ".png", face(i));
    pack("art/ink-items/portrait-paper.png", paper);
    auto f = gzopen("assets/traders.bin.gz", "wb9");
    if (!f || gzwrite(f, "DCT3", 4) != 4 ||
        gzwrite(f, pixels.data(), pixels.size()) != int(pixels.size()) || gzclose(f) != Z_OK)
        return 1;
    std::cout << folio::count << " headshots and the item paper packed into " << width << " x " << height
              << " RGBA\n";
}
