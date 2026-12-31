#pragma once
#include "game.hpp"
#include "weather.hpp"
#include "storm-audio.hpp"
#include "dialogue.hpp"
#include "retch.hpp"
#include "foliage.hpp"
#include "rooms.hpp"
#include "report-audio.hpp"
#include <SDL3/SDL.h>
#include <opus.h>
namespace dc {
namespace atmosphere {struct CanSound;}
const vector<float> &visitorClip(Visitor kind,Call cue,bool alternate=false);
vector<float> bagEntrance();
vector<float> porterFoley(bool slam);
struct Path {
    float pan, gain, cutoff, delay;
    Vec apparent{}; // source or audible opening for this path
    float unshaded=0; // propagation filter before the listener turns away
};
struct Paths {
    array<Path, 2> route{};
    int count = 0;
};
Paths acoustics(Vec listener, float yaw, Vec source, WorldState bits,float listenerDeck=0,float sourceDeck=0);
// The server and the local mixer must agree on which distant reports
// travel to a listener. AI investigation uses its own much shorter radii.
constexpr float reportReach(const Event &e) {
    return e.muzzle==Veil ? 112.f : e.timbre&4 ? 143.f : (e.timbre&3)==1 ? 245.f : 380.f;
}
inline bool relaySound(const Event &e,Vec ear) {
    if(e.kind==Sound::Retch)return retch::valid(e) && dist(ear,e.pos)<retch::reach(e.tone);
    if(e.kind==Sound::Foliage)return leafSound::valid(e) && dist(ear,e.pos)<leafSound::reach(e);
    return e.kind==Sound::Thunder || dist(ear,e.pos)<(e.kind==Sound::Pulse ? reportReach(e) : 65.f);
}
Paths gunshotPaths(Vec listener,float yaw,const Event &shot,WorldState bits);
struct Mixer {
    static constexpr int hz = 48000;
    struct Voice {
        const vector<float> *data = nullptr;
        std::shared_ptr<const vector<float>> held;
        bool farewell=false;
        uint8_t mouth=0, sealStart=0;
        float damped=0, cavity=0, throat=0;
        float cursor = 0, rate = 1, lp = 0, alpha = 1, l = 0, r = 0, send = 0;
        int lag = 0, offset = 0;
        array<float, 32> history{};
        int owner = -1;
        float speechLift = 0;
        Vocal vocal{};
        int performer=-1, fade=0;
        int receiver=-1;
        bool chorister=false;
        int rail=-1; // Start sample on the carriage track, or -1 for other voices.
        float reach=0;
        ShotColour shot;
        float shadow=0;
        bool background = false, presence = false, reflection = false;
        bool texture = false, looping = false;
        int sourceIndex = -1;
        // Calls and attack wind-ups follow the listener through a turn.
        int route = -1;
        uint32_t call=0;
        float initialDelay=0;
        Vec source{};
        float volume = 0, toL = 0, toR = 0, toAlpha = 1, earDelay = 0;
        void aim(Path path);
        // A short contact stays at its apparent origin. Turning the head
        // updates just the ear cues, without reopening doors or restarting it.
        float stepCutoff=0, stepGain=0, stepRise=0;
        void plant(Path path,float rise,const Actor &ear);
        void faceStep(const Actor &ear);
    };
    array<Voice, 48> voices{};
    // A separate bounded pool keeps the combat and dialogue budget intact.
    static constexpr int localLoops=8;
    static constexpr int canLoop=localLoops+5,canHit=canLoop+1;
    array<Voice, canHit+1> local{};
    vector<float> tinClink,tinRoll;
    void debris(const Actor &,WorldState,atmosphere::CanSound &);
    array<vector<float>,localLoops+2> textures;
    bool hasFieldBank=false;
    int fieldTick=-1,fieldMap=-1;
    void loadAmbience(const string &directory);
    void localSounds(const Actor &,int time,WorldState,const Game *game=nullptr);
    void stopLocal();
    std::shared_ptr<const foley::Bank> originals;
    static constexpr int firstStep = int(Sound::LastSound) + 1;
    array<vector<float>, firstStep + int(Timber) + 1> bank;
    vector<float> phoneRing, coatDrop, valveBank, windowBreak;
    array<vector<float>,2> receiverClicks;
    array<vector<float>,retch::clips> retches;
    array<vector<float>,leafSound::Count*leafSound::takes> leaves;
    array<vector<uint8_t>,handset::Count> phoneBank;
    array<int,3> listening{{-1,-1,-1}};
    bool readTelephones(const string &path);
    void handsets(const Actor &ear,int time,int id,WorldState bits,const Exchange &board);
    // Each talker has a continuous direct path and at most one doorway path.
    static constexpr int speechFrame=hz/50, speechBacklog=7*speechFrame;
    array<array<vector<float>,2>,clients> speech;
    struct NearbyShot {
        int remaining=0;
        float level=0;
        float strength(int frame=0) const {
            return level*clamp(float(remaining-frame)/(hz*.25f),0.f,1.f);
        }
    } nearbyShot;
    array<Vocal,clients> microphone{};
    array<vector<float>,std::size(dialogue::takes)> lines;
    array<vector<uint8_t>,std::size(dialogue::orders)> commands;
    std::shared_ptr<const vector<float>> fieldClip(const Event &e);
    std::shared_ptr<const dialogue::Library> cast;
    using Clip=std::shared_ptr<const vector<float>>;
    struct Cached {uint32_t key=0;Clip pcm;bool field=false;};
    array<Cached,12> cache{};
    unsigned replace=0;
    Clip prepare(uint32_t key);
    bool readLines(const string &path);
    bool readCommands(const string &path);
    void line(const Event &e,const Actor &ear,int id,WorldState bits);
    void monitor(int role,int cue,Cover cover,uint32_t key=0);
    void followCast(const Game &game,bool inRaid);
    array<int, clients> nextSpeech{};
    RoomTail reverb;
    foley::Weather weather;
    foley::StormAudio stormAudio;
    int lastBeat = -1;
    struct Exertion {
        int listener=-1, last=-1, next=0, take=-1;
    } breath;
    int lastDistrict = -1, lastDistrictTick = -1;
    int lastWarningTick = -1;
    uint32_t seed = 413;
    uint32_t clicks=0;
    float shelter = 1, master = .76f, gust = .5f, targetGust = .5f, hum = 0, targetHum = 0;
    float rain=0,targetRain=0,crosswind=0,targetCrosswind=0,aurora=0,targetAurora=0;
    float effects = 1, environment = 1, chat = 1;
    uint32_t phase = 0, currentCall=0;
    int flybyRound=-1;
    array<int,actors> lastPass{};
    bool muted = false, insideRoom = false, underCover = false;
    explicit Mixer(const string &assets={},bool extended=true);
    void chime(bool confirm);
    const vector<float> &sampleFor(const Event &e) const;
    float random() {
        seed = 1664525 * seed + 1013904223;
        return float(seed >> 8) / 8388608 - 1;
    }
    Voice *play(const vector<float> &sample, Path path, float volume, float speed = 1,
              int owner = -1, int route = -1, Vec source = {}, bool presence = false, bool reflection = false,
              const Event *spoken = nullptr, int rail = -1);
    void sound(Event e, const Actor &ear, int id, WorldState bits,int time=0);
    void spent(const Event &e,const Actor &ear,WorldState bits,int time);
    void impactsFor(const Game &g,const Actor &ear,int id);
    void districtSounds(const Actor &ear, int time, WorldState bits,const Exchange &board={});
    void breathing(const Actor &ear,const Player &p,int time,int id);
    void ambience(const Actor &ear, const Player &p, int time, int id, WorldState bits,const Exchange &board={},const Game *game=nullptr);
    void talk(int id, Vec pos, const Actor &ear, WorldState bits, const float *pcm,
              Cover cover=Cover::Open, uint32_t pollMs=0);
    void mix(float *dst, int frames);
};
struct Audio {
    explicit Audio(const string &assets={}) : mixer(assets) {}
    Mixer mixer;
    SDL_AudioStream *out = nullptr, *mic = nullptr;
    OpusEncoder *encoder = nullptr;
    array<OpusDecoder *, clients> decoders{};
    struct Reception { int serial=-1; uint64_t at=0; };
    array<Reception,clients> received{};
    bool muteChat = false;
    void setChatMuted(bool on);
    void start();
    bool capture(bool on);
    int encode(unsigned char *packet);
    void receive(int id, Vec pos, const Actor &ear, WorldState bits, const unsigned char *buf, int size,
                 Cover cover=Cover::Open, uint32_t pollMs=0, int serial=-1);
    void lock() {
        if (out)
            SDL_LockAudioStream(out);
    }
    void unlock() {
        if (out)
            SDL_UnlockAudioStream(out);
    }
    ~Audio();
};
} // namespace dc
