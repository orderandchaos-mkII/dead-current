#pragma once
#include "game.hpp"
#include <memory>

namespace dc::foley {
// Mono dry layers share a sample origin. Add at unity before spatialization.
// All synthesis runs offline or at bank construction, never in the device callback.
constexpr int rate = 48000, takes = 4;
using Layers = std::array<std::vector<float>, 3>;
Layers footstep(Floor surface, int gait, int variation);
Layers pulse(int voice, int variation);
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
              mechanisms=magDraw+frameCount, zip=mechanisms+23, selector=zip+1,
              casing=selector+3, programs=casing+surfaces;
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
