#pragma once
#include <stdexcept>
#include <deque>
#include <type_traits>
#include "game.hpp"
#include <enet/enet.h>
namespace dc {
enum class Type : uint8_t { Hello, Control, Request, Snapshot, Event, Market, Voice, Refused, Strike, Motion, Contents, PackedMotion, VoiceFrame, CrowdMotion };
struct Packet {
    vector<uint8_t> data;
    size_t size = 0, offset = 0;
    explicit Packet(Type type) {
        data.reserve(type==Type::Snapshot || type==Type::Motion ? 1100 : 128);
        put(type);
    }
    Packet(const void *buf, size_t n) {
        if (n) {
            data.resize(n);
            std::memcpy(data.data(), buf, n);
            size = n;
        }
    }
    template <class T> void put(const T &v) {
        static_assert(std::is_trivially_copyable_v<T>);
        data.resize(size+sizeof(T));
        std::memcpy(data.data() + size, &v, sizeof(T));
        size += sizeof(T);
    }
    void put(const Bag &bag);
    bool read(Bag &bag);
    void put(const Pockets &p) { p.encode(data); size = data.size(); }
    bool read(Pockets &p) { return size <= data.size() && p.decode(data.data(),size,offset); }
    template <class T> bool read(T &v) {
        static_assert(std::is_trivially_copyable_v<T>);
        if (size > data.size() || offset > size || sizeof(T) > size-offset)
            return false;
        std::memcpy(&v, data.data() + offset, sizeof(T));
        offset += sizeof(T);
        return true;
    }
    size_t left() const { return offset < size ? size-offset : 0; }
    void send(ENetPeer *peer, uint8_t channel, bool reliable = false) const;
};
Packet controlPacket(uint32_t serial, Input input);
bool readControl(Packet &message, uint32_t &newest, Input &current, bool sameTick);

// Each accepted control belongs to one host tick. A lost input may mean
// "stopped" or "turned round". Never coast or keep firing indefinitely.
// A rejected packet cannot renew the hold. Looking direction survives it.
struct ControlStream {
    static constexpr int lifetime=6; // 100 ms at the 60 Hz authority rate
    uint32_t newest=0;
    int last=-lifetime;
    void reset(Input &input) {
        input={};
        newest=0;
        last=-lifetime;
    }
    bool receive(Packet &m,Input &input,int tickNumber) {
        if (!readControl(m,newest,input,last==tickNumber)) return false;
        last=tickNumber;
        return true;
    }
    void expire(Input &input,int tickNumber) const {
        if (tickNumber-last<lifetime) return;
        input.x=input.z=input.lean=0;
        input.sprint=input.ads=input.fire=0;
    }
};
struct Snapshot {
    Glazing glazing{};
    Haunting haunt{};
    Choir choir{};
    Exchange switchboard{};
    BagWake bags{};
    ParticleFall particle{};
    Rite rite{};
    RaidConditions conditions{};
    bool night = false;
    array<Beacon, 12> beacons{};
    array<Bolt,boltCount> bolts{};
    int tick = 0, round = 0;
    uint32_t ack = 0;
    WorldState bits = 0;
    Player player{};
    array<Portal,clients> fields{};
    Report report{};
    array<Actor, actors> a{};
    Bag inspected{};
    Pockets carried, inspectedPacks;
    array<uint8_t,(lootLimit+7)/8> occupied{}, searched{};
    std::conditional_t<mapSize::full,uint16_t,uint8_t> count = 0;
    array<Vec, lootLimit> pos{};
    array<float, lootLimit> deck{};
    array<uint8_t, lootLimit> kind{}, outfit{}, pouch{};
    vector<std::pair<uint16_t,FallenLook>> appearances;
    array<Find, lootLimit> shown{};
};
Packet encodeStrike(const Strike &s);
bool decodeStrike(Packet m, Strike &out);
Packet encodeSnapshot(const Game &g, int id);
bool decodeSnapshot(Packet m, Snapshot &out);
void applySnapshot(const Snapshot &snap, Game &g, int id);
// A private reliable stream per peer carries variable-size storage. Motion
// is a separate, independently decodable sample, including unusually busy frames.
struct Replication {
    uint32_t revision=0, sequence=0;
    Packet contents{Type::Contents}, market{Type::Market};
    bool refresh(const Game &game,int id);
    bool refreshMarket(const Game &game,int id);
    Packet motion(const Game &game,int id);
};
struct StorageSync {
    Snapshot cache{};
    uint32_t revision=0, wanted=0, applied=0, sequence=0;
    int opened=-1;
    bool ready() const { return applied && applied==wanted; }
    bool receive(Packet message,Game &game,int id);
    bool observe(Packet message,Snapshot &motion,Game &game,int id);
    bool accept(Game &game,int id);
};
bool receiveMarket(Packet message,Game &game,int id);
// Local simulation advances at the same fixed rate regardless of render rate.
// The authority owns collisions and inventory. Reapply only newer movement inputs.
struct Prediction {
    struct Move {
        uint32_t number;
        Input input;
        bool jump;
    };
    std::deque<Move> pending;
    bool jumpQueued=false;
    uint32_t serial = 0;
    double elapsed=0;
    Actor actor{};
    Player player{};
    bool valid = false;
    // Show only the wind-up while the request is in flight. The next
    // snapshot owns the drive, contact, stamina, sounds and any victim.
    // Do not put unconfirmed swings in the replayed movement history.
    uint8_t winding=0;
    Grip drawing=Grip::Fists;
    void anticipate(Grip grip) {
        if(valid && !actor.swing.frame && !winding) {
            winding=1;
            drawing=grip;
        }
    }
    Swing viewSwing() const {
        const auto &s=actor.swing;
        if(!winding || !valid || drawing!=s.grip)return s;
        int held=std::min({int(winding),30-int(winding),int(s.rule().strike*.42f)});
        if(held<=s.frame)return s;
        return {drawing,uint8_t(held)};
    }
    // Bind the reliable request to one local movement tick. A snapshot
    // already in flight makes canJump false. A refusal drops the preview
    // with the corresponding input ack. Portal assists, wounds and audio
    // belong to the authority.
    void anticipateJump() {
        if(valid && player.canJump(actor) && !player.portal.open())jumpQueued=true;
    }
    void predictMotion(Input in,WorldState bits,bool jump=false) {
        if(jump && !player.portal.open() && player.canJump(actor))player.launchJump(player.health.jumpScale());
        const bool landing=actor.jump>0;
        movement(actor,player,in,bits);
        if(landing && !actor.jump)player.vy=0;
        player.footfall(actor,landing);
    }
    void advance(Input in, WorldState bits) {
        if (!valid)
            return;
        if(winding && ++winding>=30)winding=0;
        pending.push_back({++serial,in,jumpQueued});
        jumpQueued=false;
        if (pending.size() > 32)
            pending.pop_front();
        predictMotion(in,bits,pending.back().jump);
    }
    // One input sample per rendered frame at most. The fractional
    // remainder belongs to the next tick, including on 75/90/144 Hz screens.
    bool sample(Input in,WorldState bits,float dt) {
        if (!valid) return false;
        elapsed+=dt;
        const auto before=serial;
        while(elapsed>=tick) {
            advance(in,bits);
            elapsed-=tick;
        }
        return serial!=before;
    }
    void reconcile(const Snapshot &s, int id) {
        actor = s.a[id];
        player = s.player;
        valid = actor.hp > 0 && !actor.fall.active() && !s.haunt.holds(id) && !s.choir.holds(id);
        if(!valid || actor.vault.active() || actor.swing.grip!=drawing || actor.swing.frame>=viewSwing().frame)winding=0;
        if (!valid) {
            pending.clear();
            jumpQueued=false;
            elapsed=0;
        }
        while (!pending.empty() && pending.front().number <= s.ack)
            pending.pop_front();
        for (auto &m : pending)
            predictMotion(m.input,s.bits,m.jump);
    }
};
struct Client {
    StorageSync storage;
    Prediction prediction;
    ENetHost *host = nullptr;
    ENetPeer *peer = nullptr;
    uint32_t lastPoll = 0;
    array<uint32_t,4> bookmark{};
    bool guestSave=false;
    bool numberedVoice = false;
    uint16_t voiceSerial = 0;
    int id = -1;
    bool refused = false, disconnected = false, incompatible=false;
    Problem problem{};
    double since = 0;
    array<Actor, actors> previous{};
    void join(const string &address, uint16_t port,const dialogue::Library *cast=nullptr);
    void poll(Game &g, struct Audio &audio);
    void sendInput(Input i);
    void voice(struct Audio &audio);
    void command(Command c);
    ~Client();
};
void serve(uint16_t port, bool night = false, int area = mapSize::first);
} // namespace dc
