#include "foley.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
using namespace dc::foley;
namespace {
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(std::to_string(__LINE__)+" "+#expr); } while (false)

double correlation(const vector<float> &a,const vector<float> &b) {
    CHECK(a.size()==b.size());
    double aa=0,bb=0,ab=0;
    for (size_t i=0;i<a.size();++i) {
        aa+=a[i]*a[i];
        bb+=b[i]*b[i];
        ab+=a[i]*b[i];
    }
    return ab/std::sqrt(aa*bb);
}
vector<float> check(int species,bool warning,int take) {
    auto layers=hollow(species,warning,take);
    auto n=layers[0].size();
    if (warning) CHECK(n==size_t(tellTicks[species])*(rate/60));
    else CHECK(n>rate*14/10 && n<rate*19/10);
    vector<float> mix(n);
    for (size_t j=0;j<layers.size();++j) {
        const auto &part=layers[j];
        CHECK(part.size()==n && part.front()==0 && part.back()==0);
        double p=0;
        for (size_t i=0;i<n;++i) {
            CHECK(std::isfinite(part[i]) && std::abs(part[i])<.93f);
            p+=part[i]*part[i];
            mix[i]+=part[i];
        }
        // Each exported stem must contribute independently at unity gain.
        CHECK(std::sqrt(p/n)>.019);
        for (size_t k=0;k<j;++k) CHECK(std::abs(correlation(part,layers[k]))<.55);
    }
    double energy=0,low=0,high=0,first=0,last=0;
    float bass=0,mid=0;
    for (size_t i=0;i<n;++i) {
        float x=mix[i];
        CHECK(std::abs(x)<.86f);
        bass+=.032f*(x-bass);
        mid+=.18f*(x-mid);
        low+=bass*bass;
        high+=(x-mid)*(x-mid);
        energy+=x*x;
        if (i<rate/10) first+=x*x;
        if (i>=n-rate/10) last+=x*x;
    }
    // Keep the cues identifiable through all four variations. In
    // particular the attack rhythm and release cannot drift with pitch.
    double rms=std::sqrt(energy/n);
    CHECK(rms>.12 && rms<.205 && first>28);
    low/=energy;
    high/=energy;
    switch (species) {
    case Rasp:
        if (warning) CHECK(low>.34 && low<.53 && high>.07 && last>1.5*first);
        else CHECK(low>.54 && high>.036 && high<.17);
        break;
    case Venin: CHECK(high>.33 && low<.21); break;
    case Halo:
        CHECK(low<.39 && high<.24 && high>.06);
        if (warning) CHECK(last>1.7*first);
        break;
    case Canker: CHECK(low>.58 && high<.036); break;
    }
    return mix;
}
} // namespace

int main() {
    try {
        static_assert(takes==4 && rate==48000);
        for (int species=Rasp;species<=Canker;++species)
            for (bool warning:{false,true}) {
                auto first=hollow(species,warning,0);
                array<vector<float>,takes> mix;
                for (int take=0;take<takes;++take) {
                    mix[take]=check(species,warning,take);
                    for (int i=0;i<take;++i)
                        CHECK(std::abs(correlation(mix[i],mix[take]))<.69);
                }
                CHECK(first==hollow(species,warning,0));
            }
        CHECK(hollow(-1,false,0)[0].empty() && hollow(4,true,0)[0].empty());
        CHECK(hollow(0,false,-1)[0].empty() && hollow(0,false,takes)[0].empty());
        std::cout<<"32 dry Hollow voices and 96 time-aligned stems passed\n";
    } catch (const std::exception &e) {
        std::cerr<<"Hollow voice check failed at "<<e.what()<<'\n';
        return 1;
    }
}
