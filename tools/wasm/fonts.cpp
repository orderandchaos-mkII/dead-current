#include "type_bake.hpp"

int main(int argc, char **argv) {
    if (argc != 3) return 1;
    std::vector<uint8_t> pixels(1024*464*4,255);
    for (size_t i=3; i<pixels.size(); i+=4) pixels[i]=0;
    dc::Typeface display{},body{};
    dc::bakeType(pixels,display,body,argv[1]);
    gzFile out=gzopen(argv[2],"wb9");
    if (!out) return 1;
    bool ok=gzwrite(out,&display,sizeof(display))==sizeof(display) &&
            gzwrite(out,&body,sizeof(body))==sizeof(body) &&
            gzwrite(out,pixels.data(),pixels.size())==int(pixels.size());
    return (gzclose(out)==Z_OK && ok) ? 0 : 1;
}
