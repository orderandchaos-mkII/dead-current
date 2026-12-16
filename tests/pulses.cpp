#include "foley.hpp"
#include <iostream>
#include <stdexcept>

namespace {
using namespace dc::foley;
using Samples=std::vector<float>;
constexpr int ms=rate/1000;
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(std::to_string(__LINE__)+" "+#expr); } while (false)

double energy(const Samples &s,int begin,int end) {
    double e=0;
    for (int i=begin*ms;i<end*ms;++i) e+=s.at(i)*s.at(i);
    return e;
}
double correlation(const Samples &a,const Samples &b) {
    double aa=0,bb=0,ab=0;
    for (size_t i=0;i<std::min(a.size(),b.size());++i) {
        aa+=a[i]*a[i];
        bb+=b[i]*b[i];
        ab+=a[i]*b[i];
    }
    return ab/std::sqrt(aa*bb);
}
// A broad spectrum at the start can hide a pure ringing tail in a
// whole-sample FFT. Look for local repeats in 24 ms windows instead.
// Pre-emphasis suppresses slow pressure changes. Quiet windows and very
// short lags (ordinary neighbouring sample correlation) are ignored.
double ringing(const Samples &s) {
    constexpr int n=24*ms;
    double peak=0;
    for (int start=0;start<=300*ms && start+n<int(s.size());start+=15*ms) {
        double x[n],power=0;
        for (int i=0;i<n;++i) {
            x[i]=s[start+i]-.88*s[start+i+1];
            power+=x[i]*x[i];
        }
        if (power<.2) continue;
        for (int lag=18;lag<=256;lag+=2) {
            double sum=0;
            for (int i=lag;i<n;++i) sum+=x[i]*x[i-lag];
            peak=std::max(peak,std::abs(sum)/power);
        }
    }
    return peak;
}
Samples check(int voice,int variation) {
    auto stems=pulse(voice,variation);
    const auto n=stems[0].size();
    CHECK(n>=400*ms && n<=700*ms);
    Samples mix(n);
    for (size_t j=0;j<stems.size();++j) {
        const auto &stem=stems[j];
        CHECK(stem.size()==n && stem.front()==0 && stem.back()==0);
        double power=0;
        for (size_t i=0;i<n;++i) {
            CHECK(std::isfinite(stem[i]) && std::abs(stem[i])<.93f);
            power+=stem[i]*stem[i];
            mix[i]+=stem[i];
        }
        CHECK(std::sqrt(power/n)>.042 && ringing(stem)<.44);
        for (size_t k=0;k<j;++k) CHECK(std::abs(correlation(stem,stems[k]))<.35);
    }
    if (variation==1) CHECK(stems==pulse(voice,variation));
    const auto &[impact,body,tail]=stems;
    CHECK(energy(impact,0,2)>6 && energy(impact,0,18)>15*energy(impact,80,105));
    CHECK(energy(body,13,40)>26 && energy(tail,38,134)>6);
    CHECK(std::sqrt(energy(mix,0,25)/(25*ms))>.38);
    double power=0,peak=0,dc=0,low=0,high=0,bass=0,mid=0;
    for (double x:mix) {
        power+=x*x;
        dc+=x;
        peak=std::max(peak,std::abs(x));
        bass+=.026*(x-bass);
        mid+=.18*(x-mid);
        low+=bass*bass;
        high+=(x-mid)*(x-mid);
    }
    CHECK(peak>.70 && peak<.93 && std::abs(dc/n)<.0025);
    CHECK(std::sqrt(power/n)>.128 && std::sqrt(power/n)<.222);
    CHECK(low/power>.13 && high/power>.18);
    // Retain some dry texture outdoors without relying on room reflections.
    double late=energy(mix,200,400)/power;
    CHECK(late>.004 && late<.14);
    CHECK(energy(mix,int(n/ms)-14,int(n/ms))<power*.002);
    switch (voice) {
    case 0: // Lumen's low transformer roll lasts longest.
        CHECK(low/power>.26 && high/power<.29 && late>.06);
        break;
    case 1: // Vesper's short, bright static peaks early in the return.
        CHECK(high/power>.35 && low/power<.26 && late<.025);
        CHECK(energy(tail,35,100)>3*energy(tail,5,34));
        break;
    case 2: // The loose carriage drops after a gap in the dry tail.
        CHECK(high/power>.29 && low/power<.25);
        CHECK(energy(tail,184,249)>1.65*energy(tail,145,182));
        break;
    case 3: // A staggered second impact, then the low winding motor.
        CHECK(low/power>.21 && high/power<.31 && late<.055);
        CHECK(energy(impact,36,55)>8*energy(impact,19,33));
        break;
    }
    return mix;
}
} // namespace

int main() {
    try {
        for (int bad:{-1,4,255}) {
            CHECK(pulse(bad,0)==Layers{});
            CHECK(pulse(0,bad)==Layers{});
        }
        std::vector<Samples> bank;
        size_t bytes=0;
        for (int voice=0;voice<4;++voice) for (int take=0;take<takes;++take) {
            auto mix=check(voice,take);
            for (const auto &other:bank) CHECK(std::abs(correlation(mix,other))<.52);
            bytes+=mix.size()*sizeof(float);
            bank.push_back(std::move(mix));
        }
        CHECK(bytes<1700000);
        std::cout<<"16 pulse takes, 48 dry stems, "<<bytes<<" bytes mixed\n";
    } catch (const std::exception &e) {
        std::cerr<<"Pulse check failed at "<<e.what()<<'\n';
        return 1;
    }
}
