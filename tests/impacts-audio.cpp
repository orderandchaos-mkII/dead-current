#include "impacts_audio.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
using namespace dc::impacts;
using Samples=std::vector<float>;
constexpr int ms=rate/1000;
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(std::to_string(__LINE__)+" "+#expr); } while (false)

double window(const Samples &s,int start,int end,bool edges=false) {
    double total=0;
    for (int i=start*ms;i<end*ms;++i) {
        double x=edges ? s.at(i+1)-s.at(i) : s.at(i);
        total+=x*x;
    }
    return total;
}

double correlation(const Samples &a,const Samples &b) {
    double x=0,y=0,xy=0;
    for (size_t i=0;i<std::min(a.size(),b.size());++i) {
        x+=a[i]*a[i]; y+=b[i]*b[i]; xy+=a[i]*b[i];
    }
    return xy/std::sqrt(x*y);
}

void check(Kind kind,const Samples &s) {
    int end=int(s.size())/ms;
    CHECK(end>=160 && end<700 && s.front()==0 && s.back()==0);
    double e=0,dc=0,peak=0,low=0,high=0,b=0,m=0;
    for (double x:s) {
        CHECK(std::isfinite(x));
        e+=x*x; dc+=x; peak=std::max(peak,std::abs(x));
        b+=.032*(x-b); m+=.18*(x-m);
        low+=b*b; high+=(x-m)*(x-m);
    }
    double rms=std::sqrt(e/s.size()), onset=window(s,0,20)/e, late=window(s,150,end)/e;
    low/=e; high/=e;
    CHECK(rms>.115 && rms<.174 && peak>.54 && peak<.846 && std::abs(dc/s.size())<.003);
    CHECK(window(s,end-10,end)<.0002*e);
    // Guard the envelope as well as the spectrum. These are material and
    // timing cues, so an audible but incorrectly indexed take is a failure.
    switch (kind) {
    case Kind::Stone: CHECK(high>.3 && onset>.5 && late<.01); break;
    case Kind::Sheet: CHECK(low>.18 && high>.19 && onset<.48 && late>.015); break;
    case Kind::Water: CHECK(high>.25 && onset<.37 && late>.022); break;
    case Kind::Soil: CHECK(low>.32 && high<.21 && late<.002); break;
    case Kind::Wood: CHECK(low>.19 && high<.27 && onset>.51 && late>.001); break;
    case Kind::Contact: CHECK(low>.25 && onset>.60); break;
    case Kind::Plate: CHECK(low>.4 && high<.1 && window(s,120,220)<.02*window(s,0,100)); break;
    case Kind::Break:
        CHECK(low<.42 && high>.24);
        CHECK(window(s,0,15,true)/window(s,0,15)>3*window(s,51,67,true)/window(s,51,67));
        CHECK(window(s,267,287)>10*window(s,240,260));
        CHECK(window(s,352,372)>10*window(s,325,345));
        CHECK(window(s,352,372)<window(s,267,287));
        break;
    case Kind::Flyby: CHECK(onset>.11 && onset<.18 && low>.18 && high>.19); break;
    case Kind::Venin: CHECK(onset<.08 && low<.11 && high>.34); break;
    case Kind::Halo: CHECK(onset>.08 && low<.13 && high>.39 && late>.023); break;
    case Kind::Canker: CHECK(onset<.11 && low>.3 && high<.14); break;
    case Kind::Fall:
        CHECK(onset<.06 && late>.09 && high>.11 && low>.4);
        CHECK(window(s,48,75)>window(s,15,42)*4);
        break;
    case Kind::Collapse:
        CHECK(onset<.06 && late>.22 && high<.11 && low>.4);
        CHECK(window(s,61,98)>window(s,10,47)*2);
        break;
    case Kind::Spurt:
        CHECK(onset<.44 && late>.12);
        CHECK(window(s,139,181)>2*window(s,109,138));
        CHECK(window(s,291,370)>.004*e);
        break;
    default: CHECK(false);
    }
}

// Optional dry comparison. Alternate the near ear, using the game's
// equal-power pan law and interaural delay without weather or room returns.
void proof(const char *path) {
    Samples output(2*9000*ms);
    int start=150;
    for (int k=0;k<int(Kind::Count);++k) {
        auto kind=Kind(k);
        const auto &sample=clip(kind);
        float pan=kind==Kind::Plate || kind==Kind::Break ? 0 : k%2 ? .6f : -.6f;
        int lag=int(27*pan);
        for (size_t i=0;i<sample.size();++i) {
            size_t at=start*ms+i;
            output.at(2*(at+std::max(0,lag)))+=sample[i]*std::sqrt(.5f-.43f*pan);
            output.at(2*(at+std::max(0,-lag))+1)+=sample[i]*std::sqrt(.5f+.43f*pan);
        }
        start+=kind>=Kind::Fall ? 840 : kind==Kind::Break ? 700 : 490;
    }
    std::ofstream out(path,std::ios::binary);
    auto write=[&](uint32_t x,int n) {
        for (int i=0;i<n;++i) out.put(char((x>>(8*i))&255));
    };
    uint32_t bytes=uint32_t(output.size())*2;
    out.write("RIFF",4); write(36+bytes,4); out.write("WAVEfmt ",8); write(16,4);
    write(1,2); write(2,2); write(rate,4); write(4*rate,4); write(4,2); write(16,2);
    out.write("data",4); write(bytes,4);
    for (float x:output) { CHECK(std::abs(x)<1); write(uint16_t(std::lround(x*32767)),2); }
    out.close();
    CHECK(out.good());
}
} // namespace

int main(int argc,char **argv) {
    try {
        CHECK(argc<=2);
        prepare();
        CHECK(clip(Kind::Count).empty() && clip(Kind(255)).empty());
        size_t bytes=0;
        std::vector<const Samples *> bank;
        for (int k=0;k<int(Kind::Count);++k) for (int t=0;t<takes;++t) {
            auto kind=Kind(k);
            const auto &s=clip(kind,t);
            CHECK(&clip(kind,t+takes)==&s);
            check(kind,s);
            for (auto prev:bank) CHECK(std::abs(correlation(*prev,s))<.52);
            bytes+=s.size()*sizeof(float);
            bank.push_back(&s);
        }
        prepare();
        CHECK(&clip(Kind::Stone)==bank.front() && bytes<=3*1024*1024);
        if (argc==2) proof(argv[1]);
        std::cout<<bank.size()<<" distinct impacts, "<<bytes<<" bytes shared mono PCM\n";
    } catch (const std::exception &e) {
        std::cerr<<"Impact check failed at "<<e.what()<<'\n';
        return 1;
    }
}
