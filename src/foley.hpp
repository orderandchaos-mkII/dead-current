#pragma once
#include "game.hpp"
#include <memory>

namespace dc::foley {
// Mono dry layers share a sample origin. Add at unity before spatialization.
// All synthesis runs offline or at bank construction, never in the device callback.
constexpr int rate = 48000, takes = 4;
using Layers = std::array<std::vector<float>, 3>;
Layers footstep(Floor surface, int gait, int variation);
// Keep only short, isolated movements underneath the mastered report.
// A stop starts on the same sample at every pitch. The Watch relay is
// timed to the take, the others to the physical mechanism.
struct Stop {
    int tone, ms;
    static constexpr int length=48*(rate/1000);
    static constexpr float stretch[takes]={1.f,.93f,1.059f,.972f};
    int start(int take) const {
        return int(std::ceil(ms*(rate/1000)*(tone==3 ? stretch[take] : 1.f)));
    }
};
constexpr Stop stops[]={
    {1,38},{1,142},              // Vesper
    {2,38},{2,142},              // Kite
    {3,142},                     // Watch
    {5,28},{5,101},{5,213},      // Shrike
    {6,38},{6,142},{6,283}       // Morrow
};
constexpr size_t stopSamples=std::size(stops)*takes*Stop::length;
Layers pulse(int voice, int variation, vector<float> *movement=nullptr);
Layers hollow(int species, bool warning, int variation);
Layers creature(int program,int variation);
Layers grunt(bool broken,int take);
Layers storm(int variation);
Layers texture(Sound kind, int tone, int variation);

constexpr int surfaces = int(Timber)+1, gaits = 5, forms = 4;
constexpr int reports = gaits*surfaces, calls = reports+frameCount+1, warnings = calls+forms,
              claws = warnings+forms, gear = claws+forms, latch = gear+1, fatigue = latch+1,
              stormCloud = fatigue+1, search = stormCloud+1, challenge = search+1,
              listen=challenge+forms, launch=listen+forms, landing=launch+forms,
              chorus=landing+1, tide=chorus+1, breach=tide+1, lash=breach+1, bite=lash+1,
              expel=bite+1, sob=expel+1, pain=sob+1, fracture=pain+1,
              swipe=fracture+1, contact=swipe+3, magDraw=contact+int(ContactSound::Count),
              mechanisms=magDraw+frameCount, zip=mechanisms+23, coilFit=zip+1,
              casing=coilFit+3, programs=casing+surfaces;
struct Cue {
    string name;
    array<const char *,3> stems;
    Sound kind;
    int tone;
    Floor surface = Road;
};
const Cue &describe(int program);
int program(Sound kind, int tone=0, Floor surface=Road);
Layers render(int program, int take);
vector<float> combine(const Layers &parts);
string filename(int program,int take);
struct Bank {
    array<array<vector<float>,takes>,programs> clips;
    vector<int16_t> movements; // [stop][take][sample], kept packed on both platforms
    array<bool,takes> thunderOverride{};
    size_t bytes() const;
    bool load(const string &path);
    bool save(const string &path) const;
    void generate();
    // Apply edited mono mixes before any voice can refer to the buffers.
    int replace(const string &folder,vector<string> &errors);
};
std::shared_ptr<const Bank> prepare(const string &assets);
bool writeWave(const string &path,const vector<float> &samples);
bool readWave(const string &path,vector<float> &samples,string &problem);
} // namespace dc::foley
