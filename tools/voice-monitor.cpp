// Match the game's half-rate source interpolation and live mask processing.
#include "vocal.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
int main(int argc,char **argv) {
    if(argc!=2 || std::atoi(argv[1])<0 || std::atoi(argv[1])>4)return 1;
    dc::Vocal gear{dc::Cover(std::atoi(argv[1]))};
    int16_t a=0,b=0;
    if(!std::fread(&a,2,1,stdin))return 2;
    while(std::fread(&b,2,1,stdin)) {
        for(float x:{float(a),.5f*(a+b)}) {
            auto y=int16_t(std::clamp(std::lround((gear.cover==dc::Cover::Open ? x : 32768.f*gear.performance(x/32768.f))),-32767l,32767l));
            if(!std::fwrite(&y,2,1,stdout))return 3;
        }
        a=b;
    }
}
