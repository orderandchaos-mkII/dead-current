#include "audio.hpp"
#include "drips.hpp"
#include <iostream>
#include <stdexcept>
#include <utility>

using namespace dc;
#define CHECK(x) do { if (!(x)) throw std::runtime_error(#x); } while (false)

namespace {
int count(const Mixer &m, const vector<float> &sample) {
    return int(std::count_if(m.voices.begin(), m.voices.end(),
                             [&](const auto &v) { return v.data == &sample; }));
}
const Mixer::Voice &single(const Mixer &m, const vector<float> &sample) {
    CHECK(count(m, sample) == 1);
    return *std::find_if(m.voices.begin(), m.voices.end(),
                         [&](const auto &v) { return v.data == &sample; });
}
void telephones() {
    Mixer m;
    Actor ear{};
    Player p{};
    ear.pos = {0, -62};
    m.ambience(ear, p, 160, 0, {});
    CHECK(!count(m, m.phoneRing));
    // A slow frame crosses the onset. Duplicate and slightly older snapshots
    // cannot replay the same bell strike.
    for (int t : {164, 164, 161, 164}) m.ambience(ear, p, t, 0, {});
    auto v = single(m, m.phoneRing);
    CHECK(v.r > 2 * v.l && v.alpha > .8f && v.send > .2f && v.cursor < -400);
    CHECK(v.background && v.owner < 0);
    m.effects = 0;
    m.environment = 0;
    float out[2048];
    m.mix(out, 1024);
    for (float sample : out) CHECK(sample == 0);
    m.environment = 1;
    m.mix(out, 1024);
    double left = 0, right = 0;
    for (int i = 0; i < 2048; i += 2) {
        left += out[i] * out[i];
        right += out[i + 1] * out[i + 1];
    }
    CHECK(right > .1 && right > 2 * left);
    m.voices = {};
    ear.pos = {3.44f, -65.85f};
    m.ambience(ear, p, 218, 0, {});
    auto wall = single(m, m.phoneRing);
    CHECK(wall.alpha < .15f && wall.r + wall.l < .5f * (v.r + v.l));
    m.voices = {};
    ear.pos = {-9, 30};
    ear.yaw = pi;
    m.ambience(ear, p, 422, 0, {});
    auto booth = single(m, m.phoneRing);
    CHECK(booth.l > booth.r && booth.rate != v.rate);
    m.voices = {};
    ear.pos = {-5, 30};
    m.ambience(ear, p, 477, 0, {});
    auto opening = single(m, m.phoneRing);
    CHECK(opening.r > opening.l && opening.r > 2 * booth.l && opening.alpha > booth.alpha);
    m.ambience(ear, p, 478, 0, {0, 1});
    CHECK(!count(m, m.phoneRing));
    m.ambience(ear, p, 477 + 1631, 0, {0, 1});
    CHECK(!count(m, m.phoneRing));
    // Count onsets, not active voices. The dead time between pairs matters.
    int rings = 0;
    ear.pos = {0, -62};
    for (int t = 0; t < 2700; t += 4) {
        m.voices = {};
        m.ambience(ear, p, t, 0, {});
        rings += count(m, m.phoneRing);
    }
    CHECK(rings == 6);
    ear.pos = {0, 0};
    m.ambience(ear, p, 162, 0, {});
    CHECK(!count(m, m.phoneRing));
}
void ferry() {
    Mixer m;
    Actor ear{};
    ear.pos = {37, 51};
    ear.yaw = pi / 2;
    Player p{};
    WorldState bits{0, 1};
    m.ambience(ear, p, ferryImpact[0], 0, {});
    CHECK(!count(m, m.coatDrop));
    float rate = 0;
    for (int i = 0; i < int(std::size(ferryDrops)); ++i) {
        int t = ferryImpact[i];
        m.voices = {};
        m.ambience(ear, p, t - 1, 0, bits);
        CHECK(!count(m, m.coatDrop));
        m.ambience(ear, p, t + 2, 0, bits);
        auto v = single(m, m.coatDrop);
        auto path = acoustics(ear.pos, ear.yaw, ferryDrops[i], bits).route[0];
        CHECK(v.background && v.lag == int(path.pan * 27));
        CHECK(std::abs(v.cursor + Mixer::hz * path.delay) < .01f);
        CHECK(v.rate != rate && std::max(v.l, v.r) < .13f);
        rate = v.rate;
    }
    m.voices = {};
    ear.pos = {53, 51};
    m.ambience(ear, p, ferryImpact[1] + ferryPeriod[1], 0, bits);
    CHECK(!count(m, m.coatDrop));
    ear.pos = {37, 51};
    for (auto &v : m.voices) v.data = &m.bank[0];
    m.ambience(ear, p, ferryImpact[2] + ferryPeriod[2], 0, bits);
    CHECK(count(m, m.bank[0]) == int(m.voices.size()));
}
void boardwalk() {
    Mixer m;
    Player p{};
    Actor ear{};
    ear.pos = {42, 32};
    CHECK(ground({42, 5}, {}) == Timber);
    CHECK(ground({43, 32}, {0, 1}) == Timber);
    CHECK(ground({49, 32}, {0, 1}) == Waterway);
    m.ambience(ear, p, 401, 0, {0, 1});
    m.sound({{43, 32}, 1, Sound::Step, 2, Timber, 7, 0}, ear, 0, {0, 1});
    const auto &board = m.bank[Mixer::firstStep + Timber];
    auto dry = single(m, board);
    CHECK(!dry.background && dry.r > dry.l && !count(m, m.bank[int(Sound::Clink)]));
    auto energy = [&](int ms0, int ms1) {
        float sum = 0;
        for (int i = ms0 * Mixer::hz / 1000; i < ms1 * Mixer::hz / 1000; ++i)
            sum += board.at(i) * board.at(i);
        return sum;
    };
    // The timber has a short knock and a quieter grain release. A loud
    // synthetic second hit at a fixed delay should not be necessary.
    CHECK(energy(0, 50) > 10 * energy(70, 120));
    CHECK(energy(70, 120) > 3 * energy(120, 240));
    CHECK(energy(0, 20) > 20 * energy(240, 260));
    for (auto floor : {Road, Metal, Earth, Waterway})
        CHECK(board != m.bank[Mixer::firstStep + floor]);
    m.voices = {};
    m.sound({{43, 32}, 1, Sound::Step, 2, Timber, 17, 0}, ear, 0, {0, 1});
    const auto &pack=single(m, m.bank[int(Sound::Clink)]);
    CHECK(pack.cursor < single(m, board).cursor);
    CHECK(pack.r < .1f * single(m, board).r && pack.l < .1f * single(m, board).l);
}
void ridges() {
    for (int area = 0; area < districtCount; ++area) {
        WorldState bits{0, uint8_t(area)};
        Vec ear = area ? Vec{-72, -38} : Vec{-74, 30};
        Vec source = ear + Vec{4, 0};
        auto length = [&] {
            return std::hypot(dist(ear, source), elevation(ear, bits) - elevation(source, bits));
        };
        // A clear slope increases distance without introducing a wall filter.
        auto slope = acoustics(ear, pi / 2, source, bits);
        CHECK(slope.count == 1 && slope.route[0].cutoff > 12000);
        CHECK(length() > 4.1f && std::abs(slope.route[0].delay * 343 - length()) < .0001f);
        // The two lower flanks of the same ridge receive a slower, muffled cue.
        ear = area ? Vec{-40, -64} : Vec{-48, 68};
        source = ear + Vec{28, 0};
        auto out = acoustics(ear, pi / 2, source, bits);
        auto back = acoustics(source, -pi / 2, ear, bits);
        CHECK(out.count == 1 && back.count == 1 && out.route[0].cutoff < 2500);
        CHECK(out.route[0].delay * 343 > length() + .05f && out.route[0].gain < .15f);
        CHECK(std::abs(out.route[0].delay - back.route[0].delay) < .00001f);
        CHECK(std::abs(out.route[0].gain - back.route[0].gain) < .0001f);
    }
}
void hollowCues() {
    Mixer m;
    Actor ear{};
    m.environment=0;
    m.insideRoom=true;
    static_assert(int(Sound::BileTell)==int(Sound::RushTell)+3);
    constexpr int intentTicks[]{27,36,49,43};
    for (int k=int(Sound::RushTell); k<=int(Sound::BreathCanker); ++k) {
        Sound kind=Sound(k);
        const bool warning=kind<=Sound::BileTell;
        const bool presence=kind>=Sound::BreathRasp && kind<=Sound::BreathCanker;
        const auto &sample=m.bank[k];
        if (warning)
            CHECK(sample.size()==size_t(intentTicks[k-int(Sound::RushTell)]*Mixer::hz/60));
        CHECK(!sample.empty() && sample.front()==0 && std::abs(sample.back())<.005f);
        // Compare broad spectral regions, so oscillator refinement is safe
        // but an accidental copy, silent patch or swapped cue is audible here.
        float bass=0, mid=0;
        double total=0, low=0, high=0, start=0, finish=0;
        for (size_t i=0; i<sample.size(); ++i) {
            const float x=sample[i];
            CHECK(std::isfinite(x) && std::abs(x)<.86f);
            bass+=.032f*(x-bass);
            mid+=.18f*(x-mid);
            total+=x*x;
            low+=bass*bass;
            high+=(x-mid)*(x-mid);
            if (i<4800) start+=x*x;
            if (i>=sample.size()-4800) finish+=x*x;
        }
        double rms=std::sqrt(total/sample.size());
        CHECK(rms>.11 && rms<.205 && start>28);
        if (kind==Sound::RushTell) CHECK(low/total>.34 && low/total<.53 && high/total>.07);
        if (kind==Sound::VenomTell) CHECK(high/total>.33 && low/total<.21);
        if (kind==Sound::ArcTell) CHECK(low/total<.32 && high/total<.24 && finish>start*1.7);
        if (kind==Sound::BileTell) CHECK(low/total>.58 && high/total<.065);
        if (kind==Sound::PlateHit) CHECK(low/total>.36 && high/total<.1 && finish<.02*start);
        if (kind==Sound::PlateBreak) CHECK(low/total<.42 && high/total>.15);
        m.voices={};
        m.reverb={};
        Vec source{3,-3};
        const bool deployed=kind==Sound::LurePing || kind==Sound::FogHiss || kind==Sound::Alarm;
        const bool symptom=kind==Sound::Poisoned;
        int8_t who=deployed || symptom ? 0 : 7;
        m.sound({source,1,kind,who,Metal,0,0},ear,0,{});
        auto v=single(m,sample);
        CHECK(!v.background && v.owner<0 && (v.route==0)==(warning || presence));
        if (warning || presence) CHECK(v.rate==1);
        if (symptom) CHECK(v.l==v.r && v.cursor==0);
        else CHECK(v.r>v.l*1.9f && v.cursor<-550 && v.lag>0);
        float peak=0, block[960];
        double left=0, right=0;
        for (size_t i=0; i<sample.size()+2400; i+=480) {
            m.mix(block,480);
            for (int j=0; j<960; j+=2) {
                CHECK(std::isfinite(block[j]+block[j+1]));
                peak=std::max({peak,std::abs(block[j]),std::abs(block[j+1])});
                left+=block[j]*block[j];
                right+=block[j+1]*block[j+1];
            }
        }
        CHECK(peak>.06f && peak<.49f && (symptom || right>2*left));
        m.voices={};
        m.sound({{66,0},1,kind,7,Metal,0,0},ear,0,{});
        CHECK(!count(m,sample));
    }
}
void plates() {
    Mixer m;
    auto initial=m.seed;
    const auto &crack=m.bank[int(Sound::PlateBreak)];
    // Energy and normalised first-difference energy distinguish a falling
    // crack from a single dull knock, without locking the sound to one pitch.
    auto window=[&](int startMs, int endMs) {
        double power=0, edges=0;
        constexpr int perMs=Mixer::hz/1000;
        for (int i=startMs*perMs; i<endMs*perMs; ++i) {
            float x=crack.at(i), change=crack.at(i+1)-x;
            power+=x*x;
            edges+=change*change;
        }
        return std::pair{power,edges/std::max(1e-10,power)};
    };
    CHECK(window(0,15).second>3*window(51,67).second);
    CHECK(window(267,287).first>10*window(240,260).first);
    CHECK(window(352,372).first>10*window(325,345).first);
    CHECK(window(352,372).first<window(267,287).first);
    for (auto kind : {Sound::PlateHit,Sound::PlateBreak}) {
        const auto &sample=m.bank[int(kind)];
        Actor ear{};
        ear.pos={4,46};
        auto play=[&](int8_t who, Vec pos, WorldState bits) {
            m.voices={};
            m.sound({pos,kind==Sound::PlateHit ? .68f : 1.f,kind,who,Metal,0,0},ear,1,bits);
        };
        // Local prediction can already have moved the wearer past the
        // source. Everyone else hears the event through the Relay door.
        Vec source{3.5f,40};
        play(1,source,0);
        auto local=single(m,sample);
        CHECK(local.l==local.r && local.cursor==0 && local.lag==0 && local.owner<0);
        play(0,source,1);
        auto open=single(m,sample);
        CHECK(open.l>open.r && open.cursor<0 && open.alpha>.8f && open.l<local.l);
        play(7,source,0);
        auto shut=single(m,sample);
        CHECK(shut.alpha<.15f && shut.l<open.l*.4f);
        float radius=kind==Sound::PlateHit ? 12.f : 16.f;
        play(7,{4,46-radius},1);
        CHECK(!count(m,sample));
    }
    CHECK(m.seed==initial); // Plate events do not change the next footstep.
}
void presence() {
    Mixer m;
    m.environment=0;
    Actor ear{};
    // Check what reaches the headphones, including the filter, time of
    // flight, distance fade and tail. Use the clear northern Kestrel track.
    for (int k=int(Sound::BreathRasp); k<=int(Sound::BreathCanker); ++k) {
        auto level=[&](Vec source, WorldState bits) {
            m.voices={};
            m.reverb={};
            m.sound({source,1.1f,Sound(k),7,Metal,0,0},ear,0,bits);
            double power=0;
            float block[960];
            for (int n=0;n<Mixer::hz*2;n+=480) {
                m.mix(block,480);
                for (float x:block) power+=x*x;
            }
            return std::sqrt(power/(4*Mixer::hz));
        };
        ear.pos={-66,-62};
        auto reach=[&](float d) { return level(ear.pos+Vec{d,0},{}); };
        double clear=reach(28), nearLimit=reach(33), fading=reach(36), tail=reach(39);
        CHECK(clear>.015 && clear<.05 && nearLimit>.0075 && nearLimit<.75*clear);
        CHECK(fading>.001 && fading<.7*nearLimit && tail>0 && tail<.2*fading);
        CHECK(reach(40)==0);
        // Through the open Relay threshold and then through the closed door.
        ear.pos={4,46};
        double open=level({3.5f,40},1), closed=level({3.5f,40},0);
        CHECK(open>.03 && closed>.002 && closed<.52*open);
    }
}
void tracking() {
    Mixer m;
    Actor ear{};
    Player p{};
    ear.pos={4,46};
    m.environment=0;
    m.ambience(ear,p,100,0,1);
    const auto &arc=m.bank[int(Sound::ArcTell)];
    m.sound({{3.5f,40},1,Sound::ArcTell,8,Metal,0,0},ear,0,1);
    auto open=single(m,arc);
    CHECK(open.l>open.r && open.alpha>.8f && open.cursor<0);
    float block[4096];
    m.mix(block,2048);
    ear.yaw=pi;
    m.ambience(ear,p,104,0,0);
    m.mix(block,2048);
    auto behind=single(m,arc);
    CHECK(behind.r>behind.l && behind.lag>0);
    CHECK(behind.alpha<.15f && behind.r+behind.l<.4f*(open.r+open.l));
    CHECK(std::abs(behind.cursor-open.cursor-4096)<.02f);
    // Competing incidental sounds cannot mask the warning during its lead-in.
    m.voices={};
    constexpr Path direct{0,1,17000,0};
    for (size_t i=0; i<m.voices.size(); ++i) m.play(m.bank[int(Sound::Clink)],direct,.55f);
    ear.pos={};
    m.sound({{3,-3},1,Sound::RushTell,7,Earth,0,0},ear,0,{});
    const auto &rush=m.bank[int(Sound::RushTell)];
    CHECK(single(m,rush).rate==1);
    m.play(m.bank[int(Sound::Door)],direct,1);
    CHECK(count(m,rush)==1);
    m.effects=0;
    m.reverb={};
    m.mix(block,2048);
    for (float v:block) CHECK(v==0);
}
} // namespace

int main() {
    try {
        telephones();
        ferry();
        ridges();
        boardwalk();
        hollowCues();
        plates();
        presence();
        tracking();
        std::cout << "Payphones, ferry drops, ridges, boardwalk steps, Hollow and armour cues passed\n";
    } catch (const std::exception &e) {
        std::cerr << "Ambient sound check failed: " << e.what() << '\n';
        return 1;
    }
}
