#pragma once
#include "storm.hpp"

namespace dc::foley {
// Dedicated weather playback. No sound here borrows a combat voice. The game
// thread updates the listener, the audio thread only advances sample clocks.
class StormAudio {
    using Stereo = array<float,2>;
    using Frame = array<int16_t,2>;
    enum Sound { Wind, Street, Glass, Carrier, Strain, Induction, Peal, Rip, Fork, Crawler, Drops, Count };
    static constexpr int sourceRate=24000;
    using Tracks = array<vector<Frame>,Count>;
    Tracks tracks;
    struct Player {
        double position=0;
        Stereo read(const vector<Frame> &clip,float speed,bool loop=false);
    };
    struct Wave {
        Vec origin{};
        int elapsed=0;
        float pan=0,aim=0,far=0,gain=0,rate=1;
        bool across=false;
        Sound head=Rip;
        Player front,roll,branch;
        Stereo low{},distant{};
        void turn(const Actor &ear);
    };
    array<Wave,2> waves{};
    Player wind,lee,street,spray,glass,carrier,drone,strain,spark;
    Player bead;
    uint32_t seed=0;
    int nextDrop=0,dropEnd=0;
    float beadSpeed=1;
    Stereo beadGain{};
    Stereo drip(float intensity,float shelter,float crosswind);
    int district=-1,last=-1;
    uint32_t weatherSeed=0;
    float slant=0,hard=0,soak=0,surge=0,charge=0,sparkRate=1,mask=0;
    float toSlant=0,toHard=0;
    bool strained=false;
    Stereo airLow{},rainLow{},opening{},toOpening{};
    void doors(const Actor &ear,WorldState bits,int room);
public:
    bool load(const string &file);
    bool ready() const {return !tracks[Wind].empty();}
    void reset();
    void leaveRaid(){ if(district>=0)reset(); }
    void listen(const Actor &ear,int now,WorldState bits,const storm::Weather &air,int room);
    void strike(const Event &event,const Actor &ear);
    // Add to the continuous droplet and pressure synth. Return the mono
    // excitation for the listener's actual room on the weather bus.
    float mix(Stereo &bed,float shelter,float gust,float rain,float crosswind,
              float aurora,float foreground);
};
} // namespace dc::foley
