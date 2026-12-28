#include "foley.hpp"
#include "audio.hpp"
#include "puddles.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
using namespace dc::foley;
#define CHECK(e)                                                                                       \
    do {                                                                                               \
        if (!(e)) throw std::runtime_error(string(__func__) + ":" + std::to_string(__LINE__) + " " #e); \
    } while (0)

namespace {
struct Meter {
    double energy = 0, moment = 0, edges = 0, tail = 0, onset = 0;
    void add(const vector<float> &samples,bool stem=false) {
        CHECK(!samples.empty() && samples.front() == 0 && samples.back() == 0);
        double previous = 0, sum = 0, total = 0;
        for (size_t i = 0; i < samples.size(); ++i) {
            const double x = samples[i];
            CHECK(std::isfinite(x) && std::abs(x) < .93);
            total += x * x;
            moment += i * x * x;
            edges += (x - previous) * (x - previous);
            if (i < rate * .060) onset += x * x;
            if (i > rate * .120) tail += x * x;
            previous = x;
            sum += x;
        }
        // Low-level clothing is intentionally well behind the contact.
        CHECK(std::abs(sum / samples.size()) < .001);
        CHECK(total / samples.size() > (stem ? 1e-8 : 1e-5));
        energy += total;
    }
};

void bank() {
    std::array<Meter, Timber + 1> steps{};
    size_t bytes = 0;
    for (int floor = Road; floor <= Timber; ++floor) {
        Meter movement[5]{};
        for (int gait = 0; gait < 5; ++gait) {
            std::array<vector<float>, takes> variations;
            for (int take = 0; take < takes; ++take) {
                const auto layers = footstep(Floor(floor), gait, take);
                const auto n = layers[0].size();
                CHECK(n > rate / 5 && n < rate * .7);
                for (const auto &layer : layers) {
                    CHECK(layer.size() == n);
                    Meter{}.add(layer,true);
                }
                // A re-export must use the same dry takes as the game.
                if (!take) CHECK(layers == footstep(Floor(floor), gait, take));
                auto &mix = variations[take];
                mix=combine(layers);
                if (!gait)steps[floor].add(mix);
                movement[gait].add(mix);
                bytes += n * sizeof(float);
                for (int other = 0; other < take; ++other) {
                    const auto &prior = variations[other];
                    double dot = 0, a = 0, b = 0;
                    for (size_t i = 0; i < std::min(prior.size(), n); ++i) {
                        a += mix[i] * mix[i];
                        b += prior[i] * prior[i];
                        dot += prior[i] * mix[i];
                    }
                    CHECK(std::abs(dot) < .8 * std::sqrt(a * b));
                }
            }
        }
        const auto &[walk, quiet, sprint, crawl, land] = movement;
        CHECK(quiet.energy < walk.energy && crawl.energy < walk.energy);
        CHECK(land.energy > sprint.energy && sprint.energy > walk.energy);
        CHECK(crawl.moment / crawl.energy > 1.45 * sprint.moment / sprint.energy);
    }
    auto brightness = [&](int floor) { return steps[floor].edges / steps[floor].energy; };
    CHECK(brightness(Metal) > 1.25 * brightness(Timber));
    CHECK(brightness(Earth) > 1.5 * brightness(Road));
    CHECK(brightness(Waterway) > 1.5 * brightness(Earth));
    // Test what reaches the listener. Dry soles settle quickly, while
    // displaced grit and water keep moving well after the initial peak.
    for (int floor : {Road, Metal, Timber}) {
        CHECK(steps[floor].onset > .85 * steps[floor].energy);
        CHECK(steps[floor].tail < .04 * steps[floor].energy);
    }
    // A shoe coming off loose earth carries a few delayed stick and grit
    // impacts. Asphalt should already be falling back to a quiet scrape.
    CHECK(steps[Earth].tail > .04 * steps[Earth].energy);
    CHECK(steps[Waterway].tail > .10 * steps[Waterway].energy);
    CHECK(steps[Waterway].tail / steps[Waterway].energy > 1.5 * steps[Earth].tail / steps[Earth].energy);
    CHECK(bytes < 10 * 1024 * 1024);
    std::cout << (Timber + 1) * 5 * takes << " footfalls checked, " << bytes << " bytes mixed\n";
}

// Sample the actual oriented grids, including mixed-finish and rotated
// buildings. Start from the wrong synthetic terrain to catch fallthrough.
void checkDistrictFloors(Mixer &m) {
    int wood=0, hard=0, metalStairs=0, woodStairs=0, stoneStairs=0, slabs=0,upperWood=0,upperHard=0;
    for(int area:mapSize::rotation) {
        WorldState bits{0,uint8_t(area)};
        const auto &map=trial::layout(area);
        for(auto &r:map.interiors) {
            CHECK(r.columns && r.finishes.size()%r.columns==0);
            const int rows=int(r.finishes.size()/r.columns);
            for(size_t i=0;i<r.finishes.size();i++) {
                if(!r.finishes[i])continue;
                Vec at=r.centre+Vec{r.s,-r.c}*((i%r.columns+.5f-.5f*r.columns)*3)
                                +Vec{r.c,r.s}*((i/r.columns+.5f-.5f*rows)*3);
                CHECK(r.finish(at)==r.finishes[i]);
                CHECK(r.story>2 && r.upper.size()%r.finishes.size()==0);
                for(size_t j=i;j<r.upper.size();j+=r.finishes.size()) {
                    if(!r.upper[j])continue;
                    const float deck=(1+j/r.finishes.size())*r.story;
                    CHECK(r.finish(at,deck)==r.upper[j]);
                    bool tread=false;
                    for(auto s:spatial(bits).get(at).stairs)if(s->onTread(at))tread=true;
                    if(tread)continue;
                    const bool timber=r.upper[j]==71;
                    CHECK(acoustic::stepFloor(at,bits,Waterway,deck)==(timber ? Timber : Road));
                    ++(timber?upperWood:upperHard);
                }
                if(blocked(at,bits))continue;
                const bool timber=r.finishes[i]==71;
                Floor material=acoustic::stepFloor(at,bits,Waterway);
                CHECK(material==(timber ? Timber : Road));
                CHECK(acoustic::stepFloor(at,bits,Waterway,3)==(r.finish(at,3)==71?Timber:Road));
                if(timber && !wood) {
                    Actor ear{}; ear.pos=at;
                    Event step{at,1,Sound::Step,0,Waterway,0,0};
                    m.voices={};
                    m.sound(step,ear,0,bits);
                    CHECK(step.floor==Waterway);
                    step.floor=Timber;
                    CHECK(m.voices[0].data==&m.sampleFor(step));
                }
                if(timber)++wood;else ++hard;
            }
        }
        for(const auto &s:map.stairs) {
            CHECK(s.tread==3 || s.tread==57 || s.tread==55);
            const auto sound=s.tread==3 ? Metal : s.tread==57 ? Timber : Road;
            for(const auto &r:s.runs)
                CHECK(acoustic::stepFloor(s.point(r.centre()),bits,Earth,1.2f)==sound);
            if(s.runs.empty())for(Vec p:{s.point(.55f,-.57f),s.point(-.55f,-.57f),s.point(0,.74f)})
                CHECK(acoustic::stepFloor(p,bits,Earth,1.2f)==sound);
            if(s.tread==3)++metalStairs;else if(s.tread==55)++stoneStairs;else ++woodStairs;
            const Vec p=s.arrival();
            const float height=s.height(1)-elevation(p,bits);
            const auto up=acoustics(p,0,p,bits,0,height);
            const auto down=acoustics(p,0,p,bits,height,0);
            CHECK(up.count==1 && down.count==1);
            CHECK(up.route[0].gain==down.route[0].gain);
            CHECK(std::abs(up.route[0].delay*343-height)<.001f);
            if(up.route[0].cutoff<=850 && up.route[0].gain<.33f)++slabs;
        }
    }
    CHECK(upperWood && upperHard);
    std::cout<<upperWood<<" upstairs timber and "<<upperHard<<" upstairs hard tiles\n";
    std::cout << wood << " timber and " << hard << " hard tiles, " << metalStairs
              << " steel, " << stoneStairs << " concrete and " << woodStairs << " timber stairwells, " << slabs << " blocked floors\n";
    CHECK(wood && hard && metalStairs && woodStairs && slabs);
}

void turning(Mixer &m) {
    auto game=std::make_unique<Game>(364);
    auto &g=*game;
    auto &ear=g.a[0], &walker=g.a[1];
    ear.pos=world(g.bits).spawns[0];
    ear.yaw=0;
    walker.pos=ear.pos+Vec{4,0};
    walker.deck=3.12f;
    g.emit(Sound::Step,1,walker.pos,1);
    CHECK(std::abs(g.events.back().stepDeck()-walker.deck)<=.125f);
    CHECK(g.events.back().floor==rainfall::surface(walker.pos,g.bits,g.time));
    walker.deck=0;
    g.emit(Sound::Step,1,walker.pos,1,24);
    const auto step=g.events.back();
    m.environment=0;
    m.voices={};
    m.reverb={};
    m.ambience(ear,g.p[0],100,0,g.bits);
    m.sound(step,ear,0,g.bits);
    auto &v=m.voices[0];
    CHECK(v.data && v.stepCutoff && v.r>2*v.l && v.earDelay>0);
    CHECK(m.voices[1].data && m.voices[1].stepCutoff);
    const float arrival=v.cursor;
    CHECK(arrival<0);
    // Turn before the step arrives. Neither the boot nor the buckle
    // follows the runner to the other side or restarts on a turn.
    walker.pos=ear.pos-Vec{4,0};
    ear.yaw=pi;
    m.ambience(ear,g.p[0],102,0,g.bits);
    CHECK(v.cursor==arrival && v.l>2*v.r && v.earDelay<0 && m.voices[1].earDelay<0);
    vector<float> pcm(2*4800);
    m.mix(pcm.data(),4800);
    double left=0,right=0;
    for(size_t i=0;i<pcm.size();i+=2) {
        left+=pcm[i]*pcm[i]; right+=pcm[i+1]*pcm[i+1];
    }
    CHECK(left>3*right && right>0);
    float cursor=v.cursor;
    ear.yaw=0;
    m.ambience(ear,g.p[0],108,0,g.bits);
    CHECK(v.cursor==cursor && v.toR>v.toL && v.l>v.r);
    m.mix(pcm.data(),1600);
    CHECK(v.cursor>cursor && v.r>v.l && v.earDelay>0);
    m.voices={};
    m.sound(step,ear,1,g.bits);
    CHECK(m.voices[0].data && !m.voices[0].stepCutoff && std::abs(m.voices[0].lag)<=3);
}
} // namespace

int main() {
    try {
        bank();
        auto mixer=std::make_unique<Mixer>("",false);
        checkDistrictFloors(*mixer);
        turning(*mixer);
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
