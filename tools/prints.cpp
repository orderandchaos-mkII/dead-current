// Pack the original print sheets into a mip-friendly RGB array.
// c++ -std=c++17 tools/prints.cpp $(pkg-config --cflags --libs libpng) -lz -o build/prints && build/prints
#include <png.h>
#include <zlib.h>
#include <vector>
#include <stdexcept>
#include <iostream>

int main() {
    constexpr int side=256, layers=24;
    std::vector<uint8_t> data(side*side*layers*3);
    int layer=0;
    for(const char *path: {"art/prints/district.png","art/prints/household.png",
                          "art/prints/flyers.png","art/prints/afterhours.png"}) {
        png_image image{};
        image.version=PNG_IMAGE_VERSION;
        if (!png_image_begin_read_from_file(&image,path) || image.width!=1536 || image.height!=1024)
            throw std::runtime_error(path);
        image.format=PNG_FORMAT_RGB;
        std::vector<uint8_t> sheet(PNG_IMAGE_SIZE(image));
        if (!png_image_finish_read(&image,nullptr,sheet.data(),0,nullptr))
            throw std::runtime_error(image.message);
        for(int i=0;i<6;i++,layer++)
            for(int v=0;v<side;v++)
                for(int u=0;u<side;u++) {
                    int x=512*(i%3)+2*u,y=512*(i/3)+2*v;
                    int s=(x+y*1536)*3,d=(layer*side*side+v*side+u)*3;
                    for(int c=0;c<3;c++)
                        data[d+c]=(sheet[s+c]+sheet[s+c+3]+sheet[s+c+4608]+sheet[s+c+4611]+2)/4;
                }
    }
    auto file=gzopen("assets/prints.bin.gz","wb9");
    if (!file||gzwrite(file,data.data(),unsigned(data.size()))!=int(data.size())||gzclose(file)!=Z_OK)
        throw std::runtime_error("Packing the print room failed");
    std::cout<<layer<<" prints packed at "<<side<<" px\n";
}
