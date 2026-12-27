#include "navigation.hpp"
#include <chrono>
#include <cstdio>

int main(int argc,char **argv){
    if(argc!=3)return 2;
    for(int area:dc::mapSize::rotation) {
        if(argv[1]!=std::string(dc::mapSize::slug(area)))continue;
        const auto start=std::chrono::steady_clock::now();
        const std::string path=argv[2],scratch=path+".tmp";
        if(!dc::nav::bake(scratch,area) || std::rename(scratch.c_str(),path.c_str())!=0){
            std::fprintf(stderr,"Unable to round-trip district paths for %s\n",argv[1]);
            std::remove(scratch.c_str());
            return 1;
        }
        const std::chrono::duration<double> elapsed=std::chrono::steady_clock::now()-start;
        std::printf("%s / both navigation graphs match, %.2fs\n",argv[1],elapsed.count());
        return 0;
    }
    return 2;
}
