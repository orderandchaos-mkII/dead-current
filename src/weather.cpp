#include "weather.hpp"

namespace dc::foley {
namespace {
float noise(uint32_t &s) {
    s=1664525u*s+1013904223u;
    return float(s>>8)/8388608-1;
}
} // namespace
float Weather::random() { return noise(seed); }

std::array<float,2> Weather::tick(float shelter,float gust,float rainfall,float crosswind,float aurora) {
    // Each squall moves the shared pressure wave across the stereo field.
    // Random slopes between sparse control points avoid a cyclic LFO.
    if (change<=0) {
        change=int(rate*(2.2f+1.37f*random()));
        drift=(random()*.34f-pan)/change;
        shift=(1+.14f*random()-density)/change;
    }
    --change;
    pan+=drift;
    density+=shift;
    float air=random();
    wind+=.016f*(air-wind);
    pressure+=.0029f*(wind-pressure);
    const float cover=(shelter-.61f)/.39f;
    const float canopy=1-std::abs(cover);
    const float indoor=std::max(0.f,-cover);

    // Isolated foreground splashes. A wet initial snap excites a short
    // rising cavity tone. Some release another drop from the same side.
    if (--untilDrop<=0) {
        if (!doublet) {
            float far=.08f+.09f*(1+random());
            bool west=random()<pan;
            left=west ? 1:far;
            right=west ? far:1;
        }
        pitch=(.154f+.066f*random())*(1-.37f*canopy);
        glide=.000035f+.000012f*random();
        splash=(.047f+.015f*random())*(doublet?.64f:1.f);
        doublet=!doublet && random()<-.48f;
        untilDrop=doublet ? int(rate*(.113f+.053f*random()))
                           : int(rate*(1.13f+.76f*random())/(.58f+.55f*rainfall));
        drop={0,splash};
        remaining=rate/16;
    }
    float bead=0;
    if (remaining>0) {
        pitch+=glide;
        bead=drop.step(0,pitch,.9972f)+splash*random();
        splash*=.981f;
        --remaining;
    }

    std::array<float,2> stereo{};
    for (int ch=0;ch<2;++ch) {
        auto &s=side[ch];
        float n=random(), across=ch ? pan:-pan;
        // High, diffuse rain loses its edge indoors. Under canvas the
        // same spray gives way to a field of soft drum-like impacts.
        s.spray+=(.17f+.39f*shelter)*(n-s.spray);
        s.mist+=.089f*(s.spray-s.mist);
        s.draft+=.021f*(n-s.draft);
        float patter=random()<(-1+.004f*rainfall) ? random():0;
        float fabric=s.fabric.step(patter,.055f,.995f);
        float glass=s.glass.step(patter,.245f-.071f*indoor,.990f);
        float rain=(s.spray-s.mist)*(.052f-.024f*canopy-.021f*indoor);
        rain+=fabric*(.014f+.061f*canopy)+glass*(.024f+.047f*indoor);
        float breeze=(.18f+.078f*indoor)*(wind-pressure)*(1+across)+.115f*s.draft;
        float facing=1.f+(ch?crosswind:-crosswind)*.28f;
        // A narrow pair of resonances in the wind. The rush through the
        // wire comes ahead of the rain. During a dry aurora a weak higher
        // partial hangs in the air after the wind passes.
        float strain=std::max(0.f,gust-rainfall);
        float whistle=s.wire.step(n,.023f+.008f*gust+.0011f*across,.9986f);
        float overtone=s.carrier.step(n,.045f+.0013f*across,.9993f);
        breeze+=.00052f*strain*whistle;
        float singing=aurora*(.00037f*whistle+.00026f*overtone);
        float close=bead*(ch ? right:left);
        stereo[ch]=shelter*((rain*density*(1-.56f*across)*rainfall+breeze*gust*facing+singing)
                            *(1.17f+.19f*indoor)+close*(.63f+.37f*rainfall)*std::min(1.f,rainfall*5));
    }
    return stereo;
}

namespace {
struct Pole {
    float y=0;
    float operator()(float x,float k) { return y+=k*(x-y); }
};
struct Cell {
    float duration, strike, rumble, wall;
};
// Duration, strike spacing, time to the rear of the storm, reflection
// spacing. The dry sample starts at the flash's sound arrival. Travel
// time to the listener is supplied separately by the game.
constexpr Cell cells[]={{4.61f,1.f,1.86f,1.f},{4.17f,.71f,1.29f,.79f},
                        {4.89f,1.34f,2.28f,1.28f},{4.43f,.88f,1.51f,1.11f}};
} // namespace

Layers storm(int take) {
    if (take<0 || take>=takes) return {};
    static_assert(std::size(cells)==takes);
    const auto cell=cells[take];
    int count=int(std::round(rate*cell.duration));
    Layers out;
    for (auto &part:out) part.resize(count);
    auto &[crack,roll,reflected]=out;
    uint32_t seed=0x295b3251u+take*41947u;
    Pole shred,shock,low,deep,mid,bass,body,grain,wall,diffuse,slap;
    double energy[3]={};
    for (int i=0;i<count;++i) {
        float t=float(i)/rate;
        float n=noise(seed);
        // Split the pressure front into irregular, increasingly distant
        // branches. Each branch has a bright snap and a slower tearing edge.
        float edge=shred(n,.51f);
        float tear=shock(edge,.083f);
        float front=0;
        for (float onset:{0.f,.034f,.087f,.184f,.285f}) {
            float age=t-onset*cell.strike;
            if (age<0 || age>.45f) continue;
            front+=std::exp(-onset*6)*(std::exp(-age*45)*(edge-tear)
                    +1.48f*std::exp(-age*13)*tear);
        }
        float attack=std::min(1.f,t*1300);
        crack[i]=t<1.9f ? attack*(front+.56f*std::exp(-7*t)*std::sin(2*pi*(68*t+1.7f*(1-std::exp(-75*t)))))
                         : 0;

        // Passing sheets of pressure arrive at different times. A pair
        // of independent bands keeps the rumble audible on small speakers.
        float lowAir=low(noise(seed),.013f);
        float under=deep(lowAir,.0037f);
        float boom=bass(lowAir-under,.009f);
        float growl=mid(noise(seed),.037f);
        float gravel=body(growl,.025f);
        float crest=1+.41f*std::sin(t*11/cell.strike)+.23f*std::sin(t*7*cell.wall);
        float swell=std::exp(-1.12f*t)*crest+.57f*std::exp(-1.94f*std::abs(t-cell.rumble))
                   +.27f*std::exp(-2.41f*std::abs(t-cell.rumble-1.09f));
        float tail=std::min(1.f,(count-i-1)*3.f/rate);
        roll[i]=(boom*3.7f+gravel*.52f)*swell*std::min(1.f,24*t)*tail;

        // Scatter the same transient against the facing blocks. The raw
        // returns pass through two low-passes and an independent grit layer.
        float returns=0;
        for (float delay:{.092f,.167f,.333f,.529f,.806f,1.21f,1.77f}) {
            int j=i-int(delay*cell.wall*rate);
            if (j>=0) returns+=(crack[j]+.38f*roll[j])/(1+delay*1.48f);
        }
        float slapback=slap(returns,.17f);
        float grit=grain(noise(seed),.084f);
        float haze=wall(slapback,.052f);
        reflected[i]=(haze+.46f*(slapback-haze)+grit*.19f*std::min(1.f,t*6)*swell
                      -diffuse(haze,.014f))*tail;
        for (int j=0;j<3;++j) energy[j]+=out[j][i]*out[j][i];
    }
    float gain[]={.036f,.083f,.042f};
    for (int j=0;j<3;++j) gain[j]*=std::sqrt(float(count/std::max(1.e-8,energy[j])));
    for (int i=0;i<count;++i) {
        float sum=0;
        for (int j=0;j<3;++j) sum+=(out[j][i]*=gain[j]);
        float limit=1/std::sqrt(1+1.3f*sum*sum);
        for (auto &part:out) part[i]*=limit;
    }
    return out;
}
} // namespace dc::foley
