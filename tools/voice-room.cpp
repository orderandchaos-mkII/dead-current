// Render one fixed listening position using the game's actual dialogue path.
// Input records are <role:u16,tone:u16,frames:u32> + dry s16 at 24 kHz.
// Each output has 2*frames + 21600 stereo frames at 48 kHz including decay.
// The authoring host and this process share the same native byte order.
#include "audio.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>

int main(int argc, char **argv) {
    using namespace dc;
    const bool inside=argc==3 && std::string(argv[2])=="--inside";
    const bool outside=argc==3 && std::string(argv[2])=="--outside";
    if (argc!=2 && !inside && !outside) return 1;
    auto mix = std::make_unique<Mixer>(argv[1],false);
    mix->environment = 0;
    Actor ear{};
    // Monitor in the Highcross control room from the first street shutter.
    const auto &portals=trial::layout(mapSize::first).thresholds;
    auto t=std::find_if(portals.begin(),portals.end(),[](auto &door){return door.gate==0;});
    if(t==portals.end())return 4;
    ear.pos=t->at-t->out*1.20f;
    ear.yaw = 0;
    for (;;) {
        uint16_t header[2];
        uint32_t count;
        auto got = std::fread(header, 1, sizeof header, stdin);
        if (!got && std::feof(stdin)) return 0;
        if (got != sizeof header || std::fread(&count, sizeof count, 1, stdin) != 1 ||
            count < 2400 || count > dialogue::rate*8 || header[0] >= dialogue::roles ||
            header[1] >= dialogue::slots) return 2;
        Event e{};
        e.kind = Sound::Dialogue;
        e.who = 1;
        e.pos = ear.pos+Vec{.53f,.34f};
        if (inside || outside) {
            e.swallowed=1;
            e.pos={58.7f,47.16f};
            ear.pos=inside ? e.pos : e.pos+Vec{-3,4};
        }
        e.take = uint8_t(header[0]);
        e.tone = uint8_t(header[1]);
        e.mass = uint8_t(dialogue::covers[e.take]);
        e.volume = e.tone == dialogue::Quiet ? .51f : e.tone == dialogue::Panic ? 1.13f : .87f;
        std::vector<int16_t> dry(count);
        if (std::fread(dry.data(), sizeof(int16_t), count, stdin) != count) return 3;
        mix->voices = {};
        mix->reverb = {};
        auto &sample = mix->lines[e.take*dialogue::slots + e.tone];
        sample.resize(count);
        for (uint32_t i=0; i<count; ++i) sample[i] = dry[i]/32768.f;
        mix->sound(e, ear, inside ? e.who : 0, WorldState(0));
        int early = 0;
        for (const auto &v:mix->voices) if (v.data && v.reflection) ++early;
        if (!e.swallowed && early < 1) return 4;
        const int frames = count*2 + 21600;
        std::vector<int16_t> output(frames*2);
        double energy[2]{};
        for (int i=0; i<frames; i+=512) {
            float stereo[1024];
            const int block = std::min(512, frames-i);
            mix->mix(stereo,block);
            for (int k=0; k<block*2; ++k) {
                // Fixed monitor gain. Preserve the difference in level between
                // a whisper and a yell and let the tail decay before the cut.
                const float fade = std::min(1.f, (frames-i-k/2-1)/1440.f);
                const float x = stereo[k]*fade*1.65f;
                if (!std::isfinite(x) || std::abs(x) >= 1) return 5;
                energy[k&1] += x*x;
                output[2*i+k] = int16_t(std::lround(x*32767));
            }
        }
        if (energy[0]<.01 || energy[1]<.01 || (!e.swallowed && energy[1]<=energy[0]*1.25)) return 6;
        if (std::fwrite(output.data(), sizeof(int16_t), output.size(), stdout) != output.size() ||
            std::fflush(stdout)) return 7;
    }
}
