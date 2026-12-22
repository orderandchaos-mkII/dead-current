#include "weather.hpp"
#include <iostream>
#include <stdexcept>
#include <type_traits>

using namespace dc;
using namespace dc::foley;
namespace {
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(std::to_string(__LINE__)+" "+#expr); } while (false)

struct Bed {
    double rms,low,high,correlation;
};
Bed listen(float shelter,float gust) {
    Weather weather;
    constexpr int n=rate*20;
    double power=0,low=0,high=0,out=0,ll=0,rr=0,lr=0;
    float bass=0,mid=0;
    for (int i=0;i<n;++i) {
        auto pair=weather.tick(shelter,gust);
        auto [l,r]=pair;
        for (float x:pair) {
            CHECK(std::isfinite(x) && std::abs(x)<.21f);
            float y=.76f*x/(1+.76f*std::abs(x)); // normal master
            out+=y*y;
        }
        ll+=l*l; rr+=r*r; lr+=l*r;
        bass+=.032f*(l-bass);
        mid+=.18f*(l-mid);
        power+=l*l;
        low+=bass*bass;
        high+=(l-mid)*(l-mid);
    }
    return {std::sqrt(out/(2*n)),low/power,high/power,lr/std::sqrt(ll*rr)};
}
void showers() {
    static_assert(std::is_trivially_copyable_v<Weather> && sizeof(Weather)<512);
    auto open=listen(1,1), canvas=listen(.61f,1), room=listen(.22f,1);
    CHECK(open.rms>.015 && open.rms<.021 && canvas.rms>.008 && canvas.rms<.013);
    CHECK(room.rms>.003 && room.rms<.005);
    CHECK(open.high>canvas.high*2 && open.high>room.high*1.6);
    CHECK(canvas.low>1.65*open.low && room.low>1.65*open.low);
    CHECK(open.correlation>.04 && room.correlation>open.correlation && room.correlation<.8);

    // Check for brief near-field droplets from each side during a lull.
    // They should stand out in 5 ms windows without pulling an entire
    // second of the stereo image into one ear.
    Weather w, repeat;
    double l=0,r=0,sl=0,sr=0,least=1,most=-1,power=0;
    int west=0,east=0;
    constexpr int n=rate*20;
    for (int i=0;i<n;++i) {
        auto x=w.tick(1,.3f);
        if (i<rate) CHECK(x==repeat.tick(1,.3f));
        l+=x[0]*x[0]; r+=x[1]*x[1];
        if ((i+1)%(rate/200)==0) {
            if (l>5*r && l>.018) ++west;
            if (r>5*l && r>.018) ++east;
            sl+=l; sr+=r; l=r=0;
        }
        if ((i+1)%rate==0) {
            double skew=(sl-sr)/(sl+sr);
            CHECK(std::abs(skew)<.25);
            least=std::min(least,skew);
            most=std::max(most,skew);
            power+=sl+sr;
            sl=sr=0;
        }
    }
    CHECK(west>0 && east>0 && west+east<90);
    CHECK(least<-.025 && most>.025);
    CHECK(std::sqrt(power/(2*n))>.005 && std::sqrt(power/(2*n))<.01);
}
void passingFront() {
    Weather wind,downpour,aurora,quiet;
    double left=0,right=0,highRain=0,highWind=0,wire=0,still=0;
    float gust=0,rain=0;
    for(int i=0;i<rate*5;i++){
        auto w=wind.tick(1,.9f,0,1,0);
        auto r=downpour.tick(1,.22f,.95f,0,0);
        auto a=aurora.tick(1,.18f,0,0,1);
        auto q=quiet.tick(1,.18f,0,0,0);
        for(auto v:{w,r,a,q})for(auto channel:v)
            CHECK(std::isfinite(channel) && std::abs(channel)<.24f);
        left+=w[0]*w[0];right+=w[1]*w[1];
        highRain+=(r[0]-rain)*(r[0]-rain);
        highWind+=(w[0]-gust)*(w[0]-gust);
        gust=w[0];rain=r[0];
        wire+=a[0]*a[0];still+=q[0]*q[0];
    }
    CHECK(right>left*1.35 && highRain>highWind*3);
    CHECK(wire>still*2);
}
void thunder() {
    for (int take=0;take<takes;++take) {
        auto layers=storm(take);
        auto n=layers[0].size();
        CHECK(n>4*rate && n<=5*rate);
        for (const auto &part:layers) CHECK(part.size()==n && part.front()==0 && part.back()==0);
        double energy[3]={},all=0,late=0,crack=0,reflected=0,bass=0;
        float low=0, peak=0;
        for (size_t i=0;i<n;++i) {
            float sum=0;
            for (size_t j=0;j<layers.size();++j) {
                float x=layers[j][i];
                CHECK(std::isfinite(x) && std::abs(x)<.93f);
                energy[j]+=x*x;
                sum+=x;
            }
            peak=std::max(peak,std::abs(sum));
            low+=.032f*(sum-low);
            bass+=low*low;
            all+=sum*sum;
            if (i>=2*rate) late+=sum*sum;
            if (i<rate/12) crack+=layers[0][i]*layers[0][i];
            if (i<rate/12) reflected+=layers[2][i]*layers[2][i];
        }
        CHECK(peak>.4f && peak<.93f);
        CHECK(std::sqrt(all/n)>.07 && std::sqrt(all/n)<.14);
        CHECK(late>.03*all && late<.33*all && bass>.65*all);
        CHECK(crack>.6*energy[0] && reflected<.05*energy[2]);
        for (double e:energy) CHECK(std::sqrt(e/n)>.02);
    }
    CHECK(storm(2)==storm(2) && storm(0)!=storm(2));
    CHECK(storm(-1)[0].empty() && storm(takes)[0].empty());
}
} // namespace

int main() {
    try {
        showers();
        passingFront();
        thunder();
        std::cout<<"Stereo weather, drop transients, shelter and four thunder takes passed\n";
    } catch (const std::exception &e) {
        std::cerr<<"Weather check failed at "<<e.what()<<'\n';
        return 1;
    }
}
