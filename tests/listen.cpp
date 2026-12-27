#include "audio.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace dc;
int main(int argc, char **argv) {
    const string mode = argc==3 ? argv[2] : "";
    if (argc < 2 || argc > 3 || (argc==3 && mode!="horrors" && mode!="hollows" && mode!="plates")) {
        std::cerr << "Usage: sound-check file.wav [horrors|hollows|plates]\n";
        return 1;
    }
    // Deterministic headphone fixture. All synthesis and routing are from the game.
    Mixer mixer;
    Actor listener{};
    listener.pos = {0, 60};
    std::vector<int16_t> out;
    float peak = 0;
    double sum = 0;
    float block[960];
    const bool hollows = mode=="hollows", plates = mode=="plates", horrors = mode=="horrors";
    const int blocks = plates ? 500 : hollows ? 1800 : 2400;
    if (hollows || plates) {
        listener.pos={};
        mixer.shelter=.22f;
        mixer.insideRoom=true;
        mixer.targetHum=plates ? 0 : .012f;
        if (plates) mixer.environment=.19f;
    }
    for (int i = 0; i < blocks; i++) {
        int t = i % 400;
        const int section = i / 400;
        WorldState bits{uint16_t(section == 0 ? 0 : 0x3fff)};
        listener.yaw = section == 2 ? pi : 0;
        if (plates) {
            // Wearer, nearby actor on the left, then another on the right.
            const int8_t who=i<188 ? 0 : i<323 ? 7 : 1;
            const Vec at=who==0 ? listener.pos : who==7 ? Vec{-2,-1} : Vec{3,-1};
            if (i==26 || i==70 || i==190 || i==325)
                mixer.sound({at,.68f,Sound::PlateHit,who,Metal,0,0},listener,0,bits);
            if (i==110 || i==232 || i==367)
                mixer.sound({at,1,Sound::PlateBreak,who,Metal,0,0},listener,0,bits);
        } else if (hollows) {
            // The first four calls demonstrate attack timing. The final pair
            // repeats a single charged cry outside Relay 09, closed then open.
            struct Cue { int onset; Sound kind; Vec position; int8_t owner; };
            constexpr Cue reel[]={
                {38,Sound::RushTell,{-3,-3},7}, {155,Sound::VenomTell,{3,-2},8},
                {298,Sound::ArcTell,{-1,-4},9}, {479,Sound::BileTell,{2,-3},10},
                {636,Sound::Alert,{-4,-1},7}, {718,Sound::HollowHit,{-2,-2},7},
                {795,Sound::DoorBatter,{3,-2},8}, {887,Sound::Dazed,{-1,-3},9},
                {982,Sound::LurePing,{-3,-1},0}, {1076,Sound::FogHiss,{1,-1},0},
                {1218,Sound::Alarm,{4,-3},0}, {1344,Sound::Poisoned,{},0},
                {1456,Sound::ArcTell,{3.5f,40},9}, {1627,Sound::ArcTell,{3.5f,40},9}
            };
            listener.yaw=0;
            if (i>=1450) listener.pos={4,46};
            for (auto &cue:reel)
                if (i==cue.onset)
                    mixer.sound({cue.position,1, cue.kind,cue.owner,Metal,0,0},listener,0,i>=1627?1:0);
        } else if (horrors) {
            if (section < 2) {
                if (i == 35 || i == 89 || i == 143)
                    mixer.sound({listener.pos, 1, Sound::Step, 0, Road, 14, 0}, listener, 0, bits);
                if (i == 218 || i == 272 || i == 326)
                    mixer.sound({{5, 55}, 1.22f, Sound::Answer, 7, Earth, 0, 0}, listener, 0, bits);
                if (i >= 395 && i < 650 && i % 50 == 0)
                    mixer.sound(
                        {{5 - (i - 395) * .02f, 55 + (i - 395) * .02f}, .92f, Sound::Scrape, 7, Road, 0, 0},
                        listener, 0, bits);
                if (i == 654)
                    mixer.sound({{0, 58}, .86f, Sound::Cry, 7, Road, 0, 0}, listener, 0, bits);
            } else if (section < 4) {
                listener.pos = {0, 50};
                listener.yaw = 0;
                mixer.insideRoom = true;
                if ((i - 800) % 63 == 0 && i < 1480) {
                    auto n = uint8_t((i - 800) / 63);
                    mixer.sound({{5, 50}, 1, Sound::Note, -1, Metal, n, 0}, listener, 0, bits);
                    mixer.sound({{n % 2 ? 5.f : -5.f, 43.6f}, 1.24f, Sound::Choir, -1, Metal, n, 0},
                                listener, 0, bits);
                }
            } else {
                listener.pos = {41, 46};
                mixer.insideRoom = false;
                if (i >= 1610 && i <= 1800 && i % 39 == 0)
                    mixer.sound({listener.pos, 1, Sound::Step, 0, Waterway, 23, 0}, listener, 0, bits);
                if (i == 1750 || i == 2050)
                    mixer.sound({{39, 43}, 1.23f, Sound::Undertide, -1, Waterway, 0, 0}, listener, 0, bits);
            }
        } else {
            if (section <= 2 && t >= 32 && t < 340 && (t - 32) % 68 == 0) {
                mixer.sound({{5, 50}, 1, Sound::Step, 1, Metal, 16, 0}, listener, 0, bits);
            }
            if (section==1) bits.position(1,std::max(0,WorldState::travel-t*60/100));
            if (i == 400)
                mixer.sound({world(bits).doors[1], .7f, Sound::Door, -1, Metal, 0, 0}, listener, 0, bits);
            if ((section == 3 || section == 4) && t >= 28 && t < 350 && (t - 28) % 48 == 0) {
                Actor walker{};
                walker.speed = 3;
                Player equipment;
                equipment.gear = Profile{}.gear;
                if (section == 4)
                    for (int j = 0; j < 3; j++) equipment.gear.set(readyCount + 2 * j, Motor);
                auto pos = Vec{(t - 172) * .036f, 58};
                mixer.sound(
                    {pos, loud(equipment, walker), Sound::Step, 1, Road, uint8_t(equipment.load()), 0},
                    listener, 0, bits);
            }
            if (section == 5) {
                if (t == 0)
                    mixer.sound({{-38, 15}, 1, Sound::Thunder, -1, Road, 0, 0}, listener, 0, bits);
                if (t % 66 == 0 && t < 264)
                    mixer.sound({{5, 50}, 1, Sound::Note, -1, Metal, uint8_t(t / 66), 0}, listener, 0,
                                bits);
                if (t == 145)
                    mixer.sound({{-4, 50}, 1, Sound::Cry, 2, Metal, 0, 0}, listener, 0, bits);
            }
        }
        mixer.mix(block, 480);
        for (float v : block) {
            if (!std::isfinite(v) || std::abs(v) >= 1)
                return 2;
            peak = std::max(peak, std::abs(v));
            sum += v * v;
            float fade = std::min(1.f, std::min((i + 1) / 20.f, (blocks - i) / 50.f));
            out.push_back(int16_t(v * fade * 32767));
        }
    }
    std::ofstream f(argv[1], std::ios::binary);
    auto write = [&](uint32_t v, int bytes = 4) {
        for (int i = 0; i < bytes; i++)
            f.put(char(v >> (i * 8)));
    };
    f << "RIFF";
    write(36 + out.size() * 2);
    f << "WAVEfmt ";
    write(16);
    write(1, 2);
    write(2, 2);
    write(48000);
    write(192000);
    write(4, 2);
    write(16, 2);
    f << "data";
    write(out.size() * 2);
    f.write(reinterpret_cast<char *>(out.data()), out.size() * 2);
    std::cout << blocks/100 << " s, 48 kHz stereo, peak " << peak << ", RMS " << std::sqrt(sum / out.size()) << "\n";
    return !f || peak < .1f;
}
