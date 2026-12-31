#include "net.hpp"
#include "motion-preset.hpp"
#include "leap.hpp"
#include "audio.hpp"
#include "voice.hpp"
#include "wardrobe-save.hpp"
#include <chrono>
#include <zlib.h>
#include <thread>
#include <iostream>
namespace dc {
// Same-build little-endian playtest protocol. Channels isolate transactional actions,
// movement, transient sound events and voice from one another.
static constexpr uint32_t version = mapSize::blackpine>=0 ? 0x4443007c : mapSize::full ? 0x4443007d : 0x4443007b;
static uint32_t protocol(const dialogue::Library *cast) {
    // This playtest protocol requires identical banks. No audio, catalogue
    // strings or private reviewer notes ever travel with a spoken event.
    return version ^ (cast ? 0x80000000u | (cast->fingerprint & 0x7fffffffu) : 0);
}
// Colours, counts and grid ownership are deterministic. Send only nonempty
// stock rows and actual stacks, never 512 bytes of mostly empty squares.
void Packet::put(const Bag &bag) {
    uint8_t rows=0;
    for(int k=0;k<Count;k++) if(!isStackable(k) && bag[k]) ++rows;
    put(rows);
    for(int k=0;k<Count;k++) if(!isStackable(k) && bag[k]) {
        put(uint8_t(k)); put(uint16_t(bag[k])); put(bag.places[k]);
    }
    uint16_t fills=0;
    for(auto stack:bag.stacks) if(stack) ++fills;
    const bool extended=bag.upper!=Bag::Upper{};
    put(uint16_t(fills | (extended ? 0x8000 : 0)));
    if(extended)put(bag.upper);
    for(int p=0;p<storeSize;p++) if(bag.stacks[p]) {
        put(uint8_t(p));put(bag.stacks[p]);
    }
}
bool Packet::read(Bag &out) {
    Bag b{};
    uint8_t rows=0;
    if(!read(rows) || rows>Count) return false;
    for(int i=0;i<rows;i++) {
        uint8_t k;
        uint16_t copies;
        if(!read(k) || !isItem(k) || isStackable(k) || b[k] || !read(copies) || !copies ||
           !read(b.places[k])) return false;
        b[k]=copies;
    }
    int last=-1;
    uint16_t fills;
    if(!read(fills)) return false;
    if(fills&0x8000) {
        if(!read(b.upper) || b.upper==Bag::Upper{})return false;
        fills&=0x7fff;
    }
    if(fills>storeSize)return false;
    for(int i=0;i<fills;i++) {
        uint8_t p;
        if(!read(p) || p<=last || !read(b.stacks[p])) return false;
        Item k=b.stackAt(p);
        if (!b.stacks[p]) return false;
        if (k!=None) {
            if(b.unitsAt(p)>maxStack(k)) return false;
            if(!b.places[k]) b.places[k]=p+1;
            b[k]+=b.unitsAt(p);
        }
        // Extra equipment anchors name a physical copy. validLayout checks
        // their ordinals, rotation flags and footprints against the rows.
        last=p;
    }
    if(!b.validLayout()) return false;
    out=b;
    return true;
}
void Packet::send(ENetPeer *peer, uint8_t channel, bool reliable) const {
    if (!peer || peer->state != ENET_PEER_STATE_CONNECTED)
        return;
    // A simultaneous mass crossing can exceed one datagram. Keep motion
    // disposable even then, so a stale sample cannot stall newer frames.
    const auto flags=reliable ? ENET_PACKET_FLAG_RELIABLE :
                     channel==1 ? ENET_PACKET_FLAG_UNRELIABLE_FRAGMENT : 0;
    ENetPacket *p = enet_packet_create(data.data(), size, flags);
    if (p && enet_peer_send(peer, channel, p))
        enet_packet_destroy(p);
}
Packet controlPacket(uint32_t serial, Input input) {
    Packet m(Type::Control);
    m.put(serial);
    m.put(input);
    return m;
}
bool readControl(Packet &m, uint32_t &newest, Input &current, bool sameTick) {
    Input i{};
    uint32_t serial;
    Type type;
    m.offset=0;
    // A tap may share the last simulation serial. ENet orders the press and
    // release, which may both arrive before the next authority tick.
    if (!m.read(type) || type!=Type::Control || !m.read(serial) || serial<newest ||
        !m.read(i) || m.left() || i.sprint>1 || i.ads>1 || i.fire>1 ||
        !std::isfinite(i.yaw) || !std::isfinite(i.pitch) || std::abs(i.pitch)>1.5f ||
        std::abs(i.x)>1 || std::abs(i.z)>1 || std::abs(i.lean)>1) return false;
    newest=serial;
    if (sameTick) i.fire|=current.fire;
    current=i;
    return true;
}
struct Packed {
    int16_t x, z, yaw;
    uint16_t hp;
    uint8_t pose, faction, jump, speed;
    int8_t lean, pitch;
    uint8_t look;
};
// Search and listening are mutually exclusive. Both high bits together
// mark a grounded combat pose. Its unused jump byte carries the continuous
// crouch depth and its compact pitch also carries the direction of travel.
static uint8_t packedLook(const Actor &a) {
    if (a.faction!=1 && a.faction!=scavFaction) return a.look;
    if (a.braced && !a.jump) return a.look|0xc0;
    return a.creeping()? a.look&~scavSearch : a.look&~listeningWalk;
}
static bool readLook(Actor &a) {
    if ((a.look&0xc0)!=0xc0 || (a.faction!=1 && a.faction!=scavFaction)) return false;
    a.look&=0x3f;
    a.braced=true;
    return true;
}
// Use the same 1/64 m grid as the packed world, including the disconnected
// stair landings. Centimetres overflow int16 at the east and west approaches.
static constexpr int resolution = mapSize::full ? mapSize::units : 100;
static constexpr float unit = 1.f/resolution;
static int16_t coordinate(float f) {
    return int16_t(clamp(std::round(f*resolution),-32768.f,32767.f));
}
static uint8_t leapFrame(const Actor &a) {
    return uint8_t(a.leap|(a.overRail?128:0));
}
static bool readLeap(Packet &m,Actor &a) {
    uint8_t frame;
    if(!m.read(frame))return false;
    a.overRail=frame&128;
    a.leap=frame&127;
    return a.leap && a.leap<leap::profile(a).duration();
}
// Replay the local runner's exact plan during reconciliation. Observers
// need only the relative shape of the arc and palm contact. Anchor that
// shape to this packet's feet so a late join needs no previous snapshot.
struct VaultSample {
    uint8_t frame,rise,cross,drop,yaw,pace,approach,width,runout,height,descent;
    int8_t lip,x,z;
};
static_assert(sizeof(VaultSample)==14);
static VaultSample sampleVault(const Vault &v,float facing) {
    auto cm=[](float m){return int(std::round(m*100));};
    const auto hand=v.hand-(v.origin+v.dir*v.near);
    // Relative bearing and contact also keep identical moves compressible
    // across the garrison, even when facing in different directions.
    const float turn=std::remainder(std::atan2(v.dir.x,-v.dir.z)-facing,2*pi);
    const int yaw=int(std::round(turn*(128/pi)));
    // Preserve the hand-assist and sprint thresholds on either side of
    // the rounding boundary. A zero descent is reserved for a climb.
    const int pace=int(std::round(v.entry*32)),h=cm(v.lipY-v.startY);
    return {v.frame,v.rise,v.cross,v.drop,uint8_t(yaw),
        uint8_t(v.running()?clamp(pace,138,217):std::min(137,pace)),
        uint8_t(cm(v.near)),uint8_t(cm(v.far-v.near)),uint8_t(cm(v.distance-v.far)),
        uint8_t(v.hands()?std::max(56,h):std::min(54,h)),
        uint8_t(v.climb()?0:std::max(1,cm(v.lipY-v.endY))),
        int8_t(cm(v.lipY-v.handY)),int8_t(cm(hand.z*v.dir.x-hand.x*v.dir.z)),
        int8_t(cm(hand.x*v.dir.x+hand.z*v.dir.z))};
}
static bool applyVault(const VaultSample &p,Actor &q,float feet,int area) {
    auto &v=q.vault;
    if(!p.rise || !p.cross || !p.drop)return false;
    v.frame=p.frame;v.rise=p.rise;v.cross=p.cross;v.drop=p.drop;
    v.entry=p.pace/32.f;v.dir=front(q.yaw+p.yaw*(pi/128));
    v.near=p.approach*.01f;v.far=v.near+p.width*.01f;
    v.distance=v.far+p.runout*.01f;
    v.lipY=p.height*.01f;v.endY=v.lipY-p.descent*.01f;
    float y;
    v.origin=q.pos-v.at(v.frame,y);
    v.startY=feet-y;
    v.lipY+=v.startY;v.endY+=v.startY;
    v.hand=v.origin+v.dir*(v.near+p.z*.01f)+Vec{-v.dir.z,v.dir.x}*(p.x*.01f);
    v.handY=v.lipY-p.lip*.01f;
    // Only stand-alone fall events lack a map. Both ends must fit the same district.
    if(area<0)return v.valid(0) || (mapSize::highcross>=0 && v.valid(mapSize::highcross)) ||
        (mapSize::blackpine>=0 && v.valid(mapSize::blackpine));
    return v.valid(area);
}
// Group the observations of other runners by field. In a busy frame
// repeated timings, heights and hand offsets then compress together,
// independently of actor positions, health and view angles. The first
// remote crossing carries the batch. Grounded frames pay nothing.
struct VaultBatch {
    VaultSample samples[actors];
    uint8_t count=0,next=0;
    void flush(Packet &m) {
        if(!count)return;
        m.put(count);
        for(size_t field=0;field<sizeof(VaultSample);++field)
            for(int i=0;i<count;++i)m.put(reinterpret_cast<const unsigned char *>(&samples[i])[field]);
        count=0;
    }
    bool read(Packet &m,Actor &q,float height,int area) {
        if(!next) {
            if(!m.read(count) || !count || count>actors)return false;
            for(size_t field=0;field<sizeof(VaultSample);++field)
                for(int i=0;i<count;++i)
                    if(!m.read(reinterpret_cast<unsigned char *>(&samples[i])[field]))return false;
        }
        return next<count && applyVault(samples[next++],q,height,area);
    }
};
Packet encodeStrike(const Strike &s) {
    Packet m(Type::Strike);
    m.put(s.kind);
    m.put(s.owner);
    // A fall identifies a loot slot and a glass break identifies a pane. Flight events carry a single
    // byte of strength in place of the unused two-byte index.
    if (s.kind<=Fx::Contact) m.put(s.strength);
    else m.put(s.index);
    m.put(s.frame);
    m.put(s.round);
    m.put(s.seed);
    m.put(s.from);
    m.put(s.to);
    if (s.kind==Fx::Fall) {
        // A fall has no source altitude or chord. Reuse those two floats
        // for the struck region, contact offset and incoming velocity.
        auto impact=s.impulse;
        if (!impact.active()) impact.rise=std::isfinite(s.h) && s.h>=-1 && s.h<=6
            ? int16_t(std::round(s.h*256)) : int16_t(32767);
        m.put(impact);
    } else {
        m.put(s.y);
        m.put(s.h);
    }
    if (s.kind<=Fx::Contact) m.put(s.lift);
    if (s.kind == Fx::Surface) {
        m.put(s.normal);
        m.put(s.ny);
    }
    if (s.kind == Fx::Fall) {
        m.put(s.body.yaw);
        // Reuse the old four-byte speed field. No extra snapshot or
        // reliable-event bandwidth for the direction of the fall.
        const float speed=s.body.speed;
        m.put(uint16_t(speed>=0 && speed<30 ? int(speed*2000.f) : 65535));
        m.put(s.body.bearing);
        m.put(s.body.ascent);
        m.put(s.body.braced && !s.body.jump ? s.body.duck : s.body.jump);
        m.put(s.body.lean);
        m.put(uint8_t(s.body.pose|(s.body.stride<<2)));
        const bool crossing=s.body.vault.active() || s.body.leap;
        const bool dressed=!s.body.outfit.empty();
        m.put(uint8_t(s.body.faction|(s.body.fall.active()?128:0)|(s.body.deck?64:0)|(crossing?32:0)|(dressed?16:0)|(s.body.fit.bits?8:0)));
        m.put(packedLook(s.body));
        if(s.body.fit.bits)m.put(s.body.fit);
        if(dressed)m.put(s.body.outfit);
        if(s.body.deck)m.put(coordinate(s.body.deck));
        if (s.body.faction==2) {
            m.put(s.body.glance);
            m.put(s.body.focusHeight);
            m.put(s.body.leap?leapFrame(s.body):s.body.gesture);
            m.put(s.body.rhythm);
        } else {
            m.put(s.body.pitch);
            if(crossing)m.put(sampleVault(s.body.vault,s.body.yaw));
            if(s.body.fall.active())m.put(s.body.fall);
        }
    }
    return m;
}
bool decodeStrike(Packet m, Strike &out) {
    Strike s{};
    m.offset = 0;
    Type type;
    if (!m.read(type) || type != Type::Strike || !m.read(s.kind) || !m.read(s.owner) ||
        (s.kind<=Fx::Contact ? !m.read(s.strength) : !m.read(s.index)) || !m.read(s.frame) || !m.read(s.round) || !m.read(s.seed) ||
        !m.read(s.from) || !m.read(s.to)) return false;
    if (s.kind==Fx::Fall) {
        if (!m.read(s.impulse) || !s.impulse.valid()) return false;
        s.h=s.impulse.height();
    } else if (!m.read(s.y) || !m.read(s.h)) return false;
    if (s.kind<=Fx::Contact && !m.read(s.lift)) return false;
    if (s.kind == Fx::Surface && (!m.read(s.normal) || !m.read(s.ny))) return false;
    if (s.kind == Fx::Fall) {
        s.body.pos = s.to;
        uint16_t speed;
        if (!m.read(s.body.yaw) || !m.read(speed) || !m.read(s.body.bearing) || !m.read(s.body.ascent) ||
            !m.read(s.body.jump) || !m.read(s.body.lean) || !m.read(s.body.pose) ||
            !m.read(s.body.faction) || !m.read(s.body.look)) return false;
        const bool thrown=s.body.faction&128;
        if((s.body.faction&8) && (!m.read(s.body.fit) || !s.body.fit.bits))return false;
        if((s.body.faction&16) && !m.read(s.body.outfit))return false;
        if(s.body.faction&64) {
            int16_t y;
            if (!m.read(y) || y<0 || y*unit>64) return false;
            s.body.deck=y*unit;
        }
        const bool crossing=s.body.faction&32;
        s.body.faction&=7;
        if(!s.body.validDress())return false;
        if(thrown && s.body.faction==2)return false;
        s.body.speed=speed*.0005f;
        s.body.stride=s.body.pose>>2;
        s.body.pose&=3;
        if(readLook(s.body)){s.body.duck=s.body.jump;s.body.jump=0;if(!(s.body.duck>=0 && s.body.duck<=1))return false;}
        if (s.body.faction==2) {
            if (!m.read(s.body.glance) || !m.read(s.body.focusHeight) ||
                (crossing?!readLeap(m,s.body):!m.read(s.body.gesture)) ||
                !m.read(s.body.rhythm)) return false;
        } else {
            if(!m.read(s.body.pitch) || (thrown && (!m.read(s.body.fall) || !s.body.fall.valid())))return false;
            // Fall events have no district datum. The ragdoll takes the
            // grip relative to the feet and supplies its own world floor.
            VaultSample sample;
            if(crossing && (thrown || s.body.braced || !m.read(sample) ||
                !applyVault(sample,s.body,s.body.deck+s.body.jump,-1)))return false;
        }
    }
    if (m.left() || !s.valid()) return false;
    out = s;
    return true;
}
static void writeContents(Packet &m,const Game &g,int id) {
    const auto &sites=world(g.bits).sites;
    const int opened=g.p[id].opened;
    if (opened >= 0)
        m.put(g.visibleBag(id));
    const auto count = static_cast<decltype(Snapshot::count)>(std::min<size_t>(g.loot.size(), lootLimit));
    m.put(count);
    // A shared map already identifies each fixed object. Send a byte of
    // occupancy per eight sites. Most groups have no searches or visible
    // items, so a directory bit records which groups need a second mask.
    const size_t directory=m.size;
    m.size+=(sites.size()+63)/64;
    m.data.resize(m.size);
    for(int first=0;first<int(sites.size());first+=8) {
        uint8_t occupied=0,detail=0;
        const int end=std::min(first+8,int(std::min<size_t>(count,sites.size())));
        for(int i=first;i<end;++i) {
            const bool stocked=g.loot[i].stocked();
            if(stocked)occupied|=1<<(i%8);
            if(sites[i].loose() ? stocked && g.a[id].hp>0 &&
                  dist(sites[i].display(),g.a[id].pos)<=18.f : g.loot[i].searched)
                detail|=1<<(i%8);
        }
        m.put(occupied);
        if(!detail)continue;
        m.data[directory+first/64]|=1<<((first/8)%8);
        m.put(detail);
        for(int i=first;i<end;++i)if((detail&(1<<(i%8))) && sites[i].loose()) {
            const auto find=g.loot[i].find();
            m.put(find.item);
            m.put(find.units);
        }
    }
    // Raider drops and bodies have no fixed map position.
    for(int i=int(sites.size());i<count;++i) {
        const auto &c=g.loot[i];
        // The four clothes tags use the costume bits of a non-body.
        // Tag 15 carries a raider's worn kit for a late observer. Keep
        // unmodified containers and all other corpses at their old size.
        const uint8_t costume=c.appearance.gear ? 15 : c.deck ? 14 : c.parcel()?c.pouch:c.outfit>12?13:c.outfit;
        m.put(uint8_t((c.stocked() ? 4 : 0) | c.type | (costume << 3) | (c.searched ? 128 : 0)));
        if(costume==15) {
            m.put(uint8_t(c.outfit|(c.deck?128:0)|(!c.appearance.style.empty()?64:0)));
            m.put(c.appearance.gear);m.put(c.appearance.fit);
            if(c.deck)m.put(coordinate(c.deck));
            if(!c.appearance.style.empty())m.put(c.appearance.style);
        } else if(costume==14) {m.put(coordinate(c.deck));m.put(c.outfit);}
        else if(costume==13)m.put(c.outfit);
        m.put(coordinate(c.pos.x));
        m.put(coordinate(c.pos.z));
    }
}
static bool readContents(Packet &m, Snapshot &s) {
    const auto &sites=world(s.bits).sites;
    if (s.player.opened >= 0 && (!m.read(s.inspected) || !s.inspected.validLayout()))
        return false;
    if (!m.read(s.count) || s.count < sites.size() || s.count > s.pos.size() || s.player.opened >= s.count)
        return false;
    const size_t directory=m.offset,bytes=(sites.size()+63)/64;
    if(bytes>m.left())return false;
    m.offset+=bytes;
    for(int first=0;first<int(sites.size());first+=8) {
        auto &occupied=s.occupied[first/8];
        uint8_t detail=0;
        if(!m.read(occupied))return false;
        if(m.data[directory+first/64]&(1<<((first/8)%8)))
            if(!m.read(detail) || !detail)return false;
        const int end=std::min(first+8,int(sites.size()));
        // Dynamic drops share the last byte. Reject non-zero padding.
        if((occupied|detail)>>(end-first))return false;
        for(int i=first;i<end;++i) {
            const uint8_t bit=1<<(i%8);
            s.pos[i]=sites[i];
            if(!sites[i].loose()) {
                if(detail&bit)s.searched[i/8]|=bit;
                if(i==s.player.opened && !(occupied&bit) && s.inspected.slots())return false;
                continue;
            }
            if(s.player.opened==i)return false;
            if(!(detail&bit))continue;
            auto &find=s.shown[i];
            if (!(occupied&bit) || !m.read(find.item) || !m.read(find.units) || !find.units ||
                !isItem(find.item) || find.units>maxStack(find.item))return false;
            if (sites[i].displayFrame()) {
                if (!isFrame(find.item) || find.units!=1 ||
                    (sites[i].pool!=Pool::BenchGun && isSidearm(find.item))) return false;
            } else if (sites[i].pool==Pool::Rounds || sites[i].pool==Pool::LooseAmmo) {
                if ((find.item!=Buck && find.item!=LumenShard && find.item!=VesperRibbon &&
                     find.item!=KiteSpark) || find.units>6) return false;
            } else if (!isSurfaceItem(find.item)) return false;
        }
    }
    s.appearances.clear();
    for(int i=int(sites.size());i<s.count;++i) {
        uint8_t flags;
        if(!m.read(flags))return false;
        s.kind[i] = flags & 3;
        s.outfit[i] = (flags >> 3) & 15;
        if(s.outfit[i]==15) {
            uint8_t code;
            FallenLook look;
            if(s.kind[i]!=1 || !m.read(code) || !m.read(look.gear) || !m.read(look.fit))return false;
            s.outfit[i]=code&63;
            if(code&128) {
                int16_t y;
                if(!m.read(y) || y<0 || y*unit>64)return false;
                s.deck[i]=y*unit;
            }
            if((code&64) && !m.read(look.style))return false;
            if(!look.valid(s.outfit[i]))return false;
            s.appearances.emplace_back(uint16_t(i),look);
        }
        const bool upstairs=s.outfit[i]==14;
        if(upstairs) {
            int16_t y;
            if(!m.read(y) || y<0 || y*unit>64 || !m.read(s.outfit[i]) || s.kind[i]==3 ||
                s.outfit[i]>=13+visitorCount)return false;
            s.deck[i]=y*unit;
        }
        if(s.kind[i]==3) {
            if(i<int(sites.size()) || s.outfit[i]>=carriedBags)return false;
            s.pouch[i]=s.outfit[i];s.outfit[i]=0;
        }
        if (flags & 128) s.searched[i/8] |= 1 << (i%8);
        if ((!upstairs && s.outfit[i] > 13) || (s.outfit[i] && s.kind[i] != 1)) return false;
        if(!upstairs && s.outfit[i]==13 && (!m.read(s.outfit[i]) || s.outfit[i]<13 ||
            s.outfit[i]>=13+visitorCount))return false;
        // A searched box may be stocked while the viewer hasn't
        // uncovered the first item yet.
        if (i==s.player.opened && !(flags & 4) && s.inspected.slots()) return false;
        if (flags & 4)
            s.occupied[i / 8] |= 1 << (i % 8);
        int16_t x,z;
        if (!m.read(x) || !m.read(z))return false;
        s.pos[i]={x*unit,z*unit};
    }
    // A lone tag must never be able to redirect search onto another drop.
    for(int i=int(sites.size());i<s.count;i++) {
        if(s.kind[i]!=3)continue;
        int last=i+carriedBags;
        if(last>=s.count || s.outfit[last]!=porterRemains)return false;
        for(int j=0;j<carriedBags;j++)
            if(s.kind[i+j]!=3 || s.pouch[i+j]!=j || dist(s.pos[i+j],s.pos[last])>.01f)return false;
        i=last;
    }
    return true;
}
// Only the owner receives the after-action report. A live motion update
// carries no history. Repeat the sparse result in case a final packet drops.
static void putReport(Packet &m,const Report &r) {
    m.put(r.outcome); m.put(r.district); m.put(r.role);
    m.put(RaidTick(r.duration)); m.put(r.credits);
    static_assert(huntKinds<=16);
    uint16_t hunts=0;
    for(int k=0;k<huntKinds;++k)if(r.horrorKills[k])hunts|=uint16_t(1u<<k);
    m.put(hunts);
    for(auto n:r.horrorKills)if(n)m.put(n);
    for (int i=0;i<=zoneCount;i++) for(int k=0;k<harmCount;k++) if(r.loss[i][k]>0) {
        m.put(uint8_t(i*harmCount+k));
        // Most hits are whole points. Keep a float escape for bleed,
        // poison and any large or fractional entry. Zero is absent.
        const float value=r.loss[i][k];
        const bool whole=value<=255 && value==std::floor(value);
        m.put(whole ? uint8_t(value) : uint8_t(0));
        if(!whole)m.put(value);
    }
    m.put(uint8_t(255));
}
static bool getReport(Packet &m,Report &r,int result) {
    RaidTick elapsed;
    if (!m.read(r.outcome) || r.outcome<=End::Live || r.outcome>End::Consumed ||
        (result>0)!=(r.outcome==End::Extracted) || !m.read(r.district) || !mapSize::playable(r.district) ||
        !m.read(r.role) || r.role>=raiderCount || !m.read(elapsed) || elapsed<0 || elapsed>limit ||
        !m.read(r.credits) || r.credits<0) return false;
    r.duration=elapsed;
    uint16_t hunts=0;
    if(!m.read(hunts) || (hunts>>huntKinds))return false;
    r.horrorKills={};
    for(int k=0;k<huntKinds;++k)if(hunts & (1u<<k))
        if(!m.read(r.horrorKills[k]) || !r.horrorKills[k])return false;
    int prior=-1;
    for (;;) {
        uint8_t key; float value;
        if(!m.read(key)) return false;
        if(key==255) return true;
        uint8_t points;
        if(key<=prior || key>=(zoneCount+1)*harmCount || !m.read(points))return false;
        if(points)value=points;
        else if(!m.read(value) || !(value>0 && value<=100000.f))return false;
        r.loss[key/harmCount][key%harmCount]=value;
        prior=key;
    }
}
// A stock gun costs one byte. Number the visible fittings in catalogue
// order per socket so even a fully modified gun adds just three more.
// The two winding bits identify a real part. Pack charge stays private.
// Every snapshot stands alone, including for late joins and silent swaps.
namespace {
struct SocketTable {
    struct Slot {
        Item choices[Count+1]{};
        unsigned count=1; // 0 means empty
    } slots[coilSlot]{};
    uint64_t combinations=1;
    constexpr SocketTable() {
        for(int k=0;k<Count;++k) {
            const int i=items[k].slot;
            if(i<0 || i>=coilSlot)continue;
            for(auto frame:frames)if(frameAccepts(frame,k)) {
                auto &slot=slots[i];
                slot.choices[slot.count++]=Item(k);
                break;
            }
        }
        for(auto &slot:slots)combinations*=slot.count;
    }
};
constexpr SocketTable fittings{};
static_assert(fittings.combinations<=1u<<24 && frameCount<16);

void writeWeapon(Packet &m,const HeldWeapon &gun) {
    if(!isFrame(gun.frame)){m.put(uint8_t(0));return;}
    uint32_t code=0;
    for(int i=coilSlot-1;i>=0;--i) {
        const auto &slot=fittings.slots[i];
        code*=slot.count;
        if(gun.parts[i]!=None)for(unsigned j=1;j<slot.count;++j)
            if(slot.choices[j]==gun.parts[i]){code+=j;break;}
    }
    m.put(uint8_t((frameIndex(gun.frame)+1)|(windingIndex(gun.parts[coilSlot])<<4)|(gun.raised?64:0)|(code?128:0)));
    if(code) {
        m.put(uint16_t(code));
        m.put(uint8_t(code>>16));
    }
}
bool readWeapon(Packet &m,Actor &a) {
    uint8_t tag;
    if(!m.read(tag))return false;
    if(!tag)return true;
    const int n=(tag&15)-1;
    if(n<0 || n>=frameCount)return false;
    auto &gun=a.weapon;
    gun.frame=frames[n];
    const int winding=(tag>>4)&3;
    if(winding>=int(std::size(windings)))return false;
    gun.parts[coilSlot]=windings[winding].part;
    gun.raised=tag&64;
    if(a.faction==1)a.swing.grip=isSidearm(gun.frame)?Grip::Short:Grip::Long;
    if(isSidearm(gun.frame)!=(a.swing.grip==Grip::Short))return false;
    if(tag&128) {
        uint16_t low;
        uint8_t high;
        if(!m.read(low) || !m.read(high))return false;
        uint32_t code=low|(uint32_t(high)<<16);
        if(!code || code>=fittings.combinations)return false;
        for(int i=0;i<coilSlot;++i) {
            const auto &slot=fittings.slots[i];
            const unsigned choice=code%slot.count;
            if(choice)gun.parts[i]=slot.choices[choice];
            code/=slot.count;
        }
    }
    const auto k=gun.model();
    return k.valid() && k.laser()==a.laser;
}
}
namespace {
// Explicit little-endian words keep the wire format independent of
// std::bitset's representation. Player equipment uses only the low byte.
struct ActorMask {
    array<uint32_t,(actors+31)/32> words{};
    void set(int j) { words[j/32]|=1u<<(j%32); }
    bool has(int j) const { return (words[j/32]>>(j%32))&1u; }
    bool valid() const {
        if constexpr(actors%32!=0)return !(words.back()>>(actors%32));
        return true;
    }
};
using BoltSource=std::conditional_t<(actors>64),uint16_t,uint8_t>;

// Up to 16 active projectiles can coincide with a full party. A common
// ground-level flight takes 13 bytes instead of 18. Keep the original
// coordinate grid and exact ticks, including for a late join. Long shots,
// upper floors and full snapshots use the absolute form.
constexpr uint16_t shortFlight=0x8000;
constexpr int flightBias=2048;
static_assert(actors*4<=512);
void putBolt(Packet &m,const Bolt &q,int tick,bool split) {
    const auto source=BoltSource(q.owner*4+q.kind);
    const auto x=coordinate(q.start.x),z=coordinate(q.start.z),y=coordinate(q.y);
    const auto u=coordinate(q.end.x),v=coordinate(q.end.z),h=coordinate(q.h);
    const int dx=u-x+flightBias,dz=v-z+flightBias;
    const int age=tick-q.fired,duration=q.arrival-q.fired,contact=q.impact?q.impact-q.fired+1:0;
    if (split && sizeof(BoltSource)==2 && unsigned(dx)<4096 && unsigned(dz)<4096 &&
        unsigned(y)<128 && unsigned(h)<128 && unsigned(age)<1024 &&
        unsigned(duration)<128 && unsigned(contact)<128) {
        // The source uses nine bits. The six spare bits below the tag
        // and the low nibble of the last word carry the age.
        m.put(uint16_t(shortFlight | source | ((age>>4)<<9)));
        m.put(x); m.put(z);
        m.put(uint8_t(dx)); m.put(uint8_t(dz));
        m.put(uint8_t((dx>>8) | ((dz>>8)<<4)));
        m.put(uint32_t(age&15) | (uint32_t(y)<<4) | (uint32_t(h)<<11) |
              (uint32_t(duration)<<18) | (uint32_t(contact)<<25));
        return;
    }
    m.put(source);
    m.put(x); m.put(z); m.put(y); m.put(u); m.put(v); m.put(h);
    m.put(uint16_t(age)); m.put(uint8_t(duration)); m.put(uint8_t(contact));
}
bool readBolt(Packet &m,Bolt &q,int tick,bool split) {
    BoltSource source;
    uint8_t duration,contact;
    uint16_t age;
    int16_t x,z,y,u,v,h;
    if (!m.read(source) || !m.read(x) || !m.read(z)) return false;
    if (source&shortFlight) {
        uint8_t dx,dz,high;
        uint32_t fields;
        if (!split || !m.read(dx) || !m.read(dz) || !m.read(high) || !m.read(fields)) return false;
        const int endX=x+dx+((high&15)<<8)-flightBias;
        const int endZ=z+dz+((high>>4)<<8)-flightBias;
        if (endX<INT16_MIN || endX>INT16_MAX || endZ<INT16_MIN || endZ>INT16_MAX) return false;
        u=int16_t(endX); v=int16_t(endZ);
        age=uint16_t((((source>>9)&63)<<4) | (fields&15));
        source&=511;
        y=(fields>>4)&127; h=(fields>>11)&127;
        duration=(fields>>18)&127; contact=fields>>25;
    } else if (!m.read(y) || !m.read(u) || !m.read(v) || !m.read(h) ||
               !m.read(age) || !m.read(duration) || !m.read(contact)) return false;
    if (source/4<clients || source/4>=actors || !(source%4) || duration<9 || duration>150 ||
        age>tick || (contact && (contact>age+1 || contact>duration+1)) ||
        (!contact && age>=duration)) return false;
    const int fired=tick-age, impact=contact ? fired+contact-1 : 0;
    for (int value:{x,z,u,v}) if (std::abs(value)>(mapSize::full?mapSize::half:90)*resolution) return false;
    if (std::abs(y)>60*resolution || std::abs(h)>60*resolution) return false;
    q={{x*unit,z*unit},{u*unit,v*unit},y*unit,h*unit,fired,fired+duration,
       impact,int8_t(source/4),Hollow(source%4)};
    return q.live(tick);
}
}
// The large districts can have dozens of guards and visitors in view.
// Keep identical fields together so busy-frame compression can reuse a
// run of uniforms or poses even when every actor moves differently.
template<bool writing,class IO>
static bool actorColumns(array<Packed,actors> &data, const ActorMask &mask,
                         const ActorMask &motion, bool split, IO transfer) {
    const auto column=[&](auto field,const ActorMask &present) {
        for(int i=0;i<actors;i++)if(present.has(i) && !transfer(data[i].*field))return false;
        return true;
    };
    // Wounds, uniforms and combat stances change independently. Group
    // each flag across the present actors so a single changed flag can't
    // break a whole run of uniforms in Deflate. No padding or baseline.
    const auto flags=[&](uint8_t Packed::*field) {
        if(!mapSize::full || !split)return column(field,mask);
        array<uint8_t,actors> bytes{};
        int count=0;
        for(int i=0;i<actors;++i)count+=mask.has(i);
        if constexpr(!writing)
            for(int i=0;i<count;++i)if(!transfer(bytes[i]))return false;
        int slot=0;
        for(int i=0;i<actors;++i)if(mask.has(i)) {
            auto &value=data[i].*field;
            for(int bit=0,k=slot;bit<8;++bit,k+=count) {
                if constexpr(writing)bytes[k/8]|=((value>>bit)&1)<<(k%8);
                else value|=((bytes[k/8]>>(k%8))&1)<<bit;
            }
            ++slot;
        }
        if constexpr(writing)
            for(int i=0;i<count;++i)if(!transfer(bytes[i]))return false;
        return true;
    };
    return column(&Packed::pose,mask) && flags(&Packed::faction) && flags(&Packed::look) &&
           column(&Packed::jump,motion) && column(&Packed::speed,motion) &&
           column(&Packed::lean,motion) && column(&Packed::pitch,motion);
}

// Live peers get full angular precision for every player and every
// nearby actor. At 64 m the maximum error of a byte bearing moves a
// metre-long silhouette by 12 mm. Preserve all XYZ data and every AI
// sample. Make the distance decision from the actual integer fields
// on the wire so both sides read exactly the same number of bytes.
static bool fineBearing(const array<Packed,actors> &poses,const ActorMask &mask,int i,bool split) {
    if (!mapSize::full || !split || i<clients)return true;
    constexpr int64_t reach=64*resolution;
    for(int j=0;j<clients;++j)if(mask.has(j)){
        const int64_t x=poses[i].x-poses[j].x,z=poses[i].z-poses[j].z;
        if(x*x+z*z<=reach*reach)return true;
    }
    return false;
}
struct PositionSpan {
    uint16_t offset=0, size=0;
    bool valid(size_t limit) const {
        return offset>0 && size>0 && size<=actors*6 && size_t(offset)+size<=limit;
    }
};
static Packet writeMotion(const Game &g,int id,uint32_t sequence=0,uint32_t revision=0,PositionSpan *span=nullptr) {
    const bool split=revision!=0;
    Packet m(split?Type::Motion:Type::Snapshot);
    if (split) {m.put(sequence);m.put(revision);}
    m.put<HauntMotion>(g.haunt);
    if(g.haunt.dressedMeal()) {
        m.put(g.haunt.mealOutfit);
        m.put(g.haunt.mealFit);
    }
    m.put(g.time);
    m.put(g.round);
    m.put(g.acknowledged[id]);
    m.put(g.bits.doors);
    m.put(g.bits.unlatched);
    m.put(g.bits.district);
    m.put(g.bits.weatherSeed);
    m.put(g.bags.site);
    if(g.bags.active()) {
        m.put(g.bags.opener);m.put(g.bags.began);
        m.put(g.bags.dx);m.put(g.bags.dz);
    }
#ifdef DC_FULL_DISTRICTS
    m.put(uint8_t((g.bits.liftTravel<<1) | int(g.bits.moving())));
#else
    m.put(uint8_t(g.bits.moving()));
#endif
    if (g.bits.moving()) m.put(g.bits.rails);
    const auto &r=g.conditions;
    m.put(r.watch); m.put(r.breakers); m.put(r.onCall); m.put(r.surge);
    m.put(r.serviceUntil); m.put(r.first); m.put(r.sounded);
    m.put(g.p[id]);
    if (g.p[id].result)putReport(m,g.reports[id]);
    // Local state already includes this player's field. Each additional
    // visible field takes two bytes, including the collapse animation.
    uint8_t fields=0;
    for(int i=0;i<clients;++i)if(i!=id && g.p[i].portal.station>=0)fields|=1<<i;
    static_assert(clients<=6);
    uint8_t dressed=0,equipped=0;
    for(int j=0;j<clients;++j)if(g.a[j].hp>0) {
        if(!g.a[j].outfit.empty())dressed|=1<<j;
        if(g.a[j].fit.bits)equipped|=1<<j;
    }
    if(dressed || equipped)fields|=64;
    if(mapSize::full && g.particle.active(g.time))fields|=128;
    m.put(fields);
    if(fields&64) {
        m.put(uint8_t(dressed|(equipped?128:0)));
        if(equipped)m.put(equipped);
    }
    if(fields&128) {
        m.put(coordinate(g.particle.site.x));m.put(coordinate(g.particle.site.z));
        m.put(uint8_t(g.particle.age(g.time)));m.put(g.particle.bearing);
    }
    for(int i=0;i<clients;++i)if(fields&(1<<i)){
        const auto &v=g.p[i].portal;
        m.put(uint8_t(v.station|(v.collapse?128:0)));
        m.put(v.ticks?v.ticks:v.collapse);
    }
    const int opened = g.p[id].opened;
    uint8_t flags = uint8_t(g.night) | (g.carried[id].empty() ? 0 : 2) |
                    ((opened >= 0 && !g.visiblePacks(id).empty()) ? 4 : 0);
    uint8_t moving = 0;
    for (auto &shot:g.bolts) moving += shot.live(g.time);
    if (split) flags&=1;
    uint8_t tumbling=0;
    for(const auto &v:g.a)if(v.hp>0 && v.fall.active())++tumbling;
    if(tumbling)flags|=128;
    if (moving) flags|=8;
    if (g.choir.stage!=Choir::Quiet) flags|=16;
    if (g.switchboard.live()) flags|=32;
    if (g.rite.seals || g.rite.owner>=0) flags|=64;
    m.put(flags);
    // Optional physical state. No encounter roll, future calls or bearer ID.
    static_assert(sizeof(Exchange)==48);
    if (flags&16) m.put(g.choir);
    if (flags&32) m.put(g.switchboard);
    if (flags&64) {
        m.put(g.rite.started); m.put(g.rite.owner); m.put(g.rite.station); m.put(g.rite.seals);
    }
    uint8_t active = 0;
    for (auto &s : g.beacons) active += s.until > g.time;
    m.put(active);
    for (auto &s : g.beacons)
        if (s.until > g.time) {
            m.put(coordinate(s.pos.x));
            m.put(coordinate(s.pos.z));
            m.put(uint16_t((s.until - g.time)|(s.deck?0x8000:0)));
            m.put(s.kind);
            if(s.deck)m.put(coordinate(s.deck));
        }
    // Single-player and small groups should not pay for idle client
    // slots or a telephone creature that hasn't crossed the line.
    ActorMask mask,motion;
    for(int j=0;j<actors;++j) {
        const auto &q=g.a[j];
        if(q.hp || q.faction || q.look || q.pos.x || q.pos.z || q.swing.frame || q.wound!=Bleed::None) mask.set(j);
    }
    // Jump, gait speed and the two lean axes are often all zero.
    // Pack those four bytes only when at least one is significant.
    VaultBatch vaults;
    for(int j=0;j<actors;++j) {
        if(!mask.has(j))continue;
        const auto &q=g.a[j];
        // Preserve a vault or throw that is still playing. A disabled
        // slot needs no gait samples while waiting for its next body.
        if(split && j>=clients && q.hp<=0 && !q.vault.active() && !q.leap && !q.onCover)continue;
        if(j!=id && q.vault.active() && !q.leap)
            vaults.samples[vaults.count++]=sampleVault(q.vault,q.yaw);
        // With a level view the plan already describes the stride and
        // lateral lean is locked. Only the absolute lift is needed.
        if(q.vault.active() && !q.pitch)continue;
        if(q.jump || q.speed || q.braced || q.lean || q.pitch || q.glance || q.focusHeight)motion.set(j);
    }
    m.put(mask);m.put(motion);
    // On the motion stream publish NPC health as one column first.
    // That gives the reader a presence test for free. A queued NPC
    // has no visible coordinates and the reliable remains already
    // describe fallen bodies. Player cameras persist through death.
    if(split)for(int j=clients;j<actors;++j)if(mask.has(j))
        m.put(uint8_t(std::ceil(clamp(g.a[j].hp,0.f,255.f))));
    // Position and yaw have high entropy. Group them before the repeated
    // pose, health and gait records so the busy-frame compressor can match
    // uniforms across a crowd. A dropped frame needs no previous baseline.
    array<Packed,actors> packed{};
    if(span)span->offset=uint16_t(m.size);
    for (int i=0;i<actors;++i) if (mask.has(i)) {
        const auto &v=g.a[i];
        auto &q=packed[i];
        if(split && i>=clients && v.hp<=0)continue;
        const float yaw=std::remainder(v.yaw,2*pi);
        q.x=coordinate(v.pos.x);
        q.z=coordinate(v.pos.z);
        m.put(q.x);
        m.put(q.z);
        if(fineBearing(packed,mask,i,split))m.put(int16_t(yaw*10000));
        else m.put(uint8_t(std::lround(yaw*(128.f/pi))&255));
    }
    if(span)span->size=uint16_t(m.size-span->offset);
    for (auto &q : g.a) {
        const int index=int(&q-g.a.data());
        if(!mask.has(index))continue;
        bool braced=q.braced && !q.jump && (q.faction==1 || q.faction==scavFaction);
        int8_t pitch=q.faction==2 ? q.focusHeight : int8_t(q.pitch*80);
        if(braced) {
            const int angle=int(std::round(q.bearing*(4.f/127)))&7;
            pitch=int8_t(angle*32+16+clamp(int(std::round(q.pitch*24)),-15,15));
        }
        Packed a{0,0,0,
                 uint16_t(std::ceil(clamp(q.hp,0.f,65535.f))),
                 // Six unused pose bits carry the foot phase without
                 // growing motion snapshots. Players retain all inputs.
                 uint8_t((q.vault.active() || q.onCover || q.leap ? 3 : q.pose) | (braced || q.creeping() || q.limp || q.faction==2 ? int(q.stride)<<2 : 0)),
                 uint8_t(q.faction<=scavFaction ? q.faction | (unsigned(q.wound)<<2) | (unsigned(q.limp)<<4) : 255),
                 uint8_t(braced ? std::round(q.duck*255.f) : clamp(q.jump*100,0.f,255.f)),
                 uint8_t(clamp(q.speed*20,0.f,255.f)),
                 q.faction==2 ? q.glance : int8_t(q.lean * 100),
                 pitch, uint8_t(packedLook(q) | (!q.faction && q.laser ? 128 : 0))};
        packed[index]=a;
    }
    actorColumns<true>(packed,mask,motion,split,[&](auto value){m.put(value);return true;});
    for (int index=0;index<actors;++index)if(mask.has(index)) {
        const auto &q=g.a[index];
        const auto &a=packed[index];
        if (index<clients) {
            // Reserve the high bit for a non-terrain floor. Ground snapshots
            // retain the same size at full lobby and loot density.
            m.put(uint16_t(a.hp|(q.deck?0x8000:0)|(q.heave?0x4000:0)));
            if(q.deck)m.put(coordinate(q.deck));
            if(q.heave)m.put(q.heave);
        }
        else if(!split)m.put(uint8_t(a.hp));
        const auto actorBit=index<clients ? 1u<<index : 0;
        if(equipped&actorBit)m.put(q.fit);
        if(dressed&actorBit)m.put(q.outfit);
        // The unused fourth stance carries an optional record. Ordinary
        // runners, guards and rivals retain the original packet size.
        if(q.leap)m.put(leapFrame(q));
        else if(q.vault.active()) {
            m.put(uint8_t(&q==&g.a[id]?0:4));
            if(!q.pitch)m.put(a.jump);
            if(&q==&g.a[id])m.put(q.vault);
            else vaults.flush(m);
        }
        else if(q.onCover) {
            m.put(uint8_t(1+q.pose));
            if(&q-g.a.data()>=clients)m.put(coordinate(q.deck));
        }
        // The leap byte replaces the attack gesture for this stance.
        if (q.faction==2 && !q.leap)m.put(q.gesture);
        if (&q-g.a.data()<clients) {
            m.put(uint8_t((unsigned(q.swing.grip)<<6)|q.swing.frame));
            if(q.swing.frame)m.put(q.swing.contact);
            if(q.hp>0 && !q.faction && q.swing.grip!=Grip::Fists)writeWeapon(m,q.weapon);
        } else if(!split && q.hp>0 && q.faction==1)writeWeapon(m,q.weapon);
    }
    // Send absolute samples only for active throws. A lost packet or
    // joining halfway through the roll needs no previous pose to decode.
    if(tumbling) {
        m.put(tumbling);
        for(int j=0;j<actors;++j)if(g.a[j].hp>0 && g.a[j].fall.active()) {
            m.put(uint8_t(j));m.put(g.a[j].fall);
        }
    }
    if (!split) writeContents(m,g,id);
    if (moving) {
        m.put(moving);
        for (auto &q:g.bolts) if (q.live(g.time)) putBolt(m,q,g.time,split);
    }
#ifdef DC_FULL_DISTRICTS
    // A repeated mask repairs dropped events and gives late arrivals the
    // same sightlines. No changes costs one byte for the district.
    uint8_t dirty=0;
    for(unsigned i=0;i<g.glazing.words.size();++i) if(g.glazing.words[i])dirty|=1u<<i;
    m.put(dirty);
    for(auto word:g.glazing.words)if(word)m.put(word);
#endif
    if (flags&2) m.put(g.carried[id]);
    if (flags&4) m.put(g.visiblePacks(id));
    return m;
}
Packet encodeSnapshot(const Game &g,int id) { return writeMotion(g,id); }
static bool readMotion(Packet &m, Snapshot &s,bool split,uint32_t &sequence,uint32_t &revision) {
    m.offset = 0;
    Type type;
    s = {};
    auto &r=s.conditions;
    if (!m.read(type) || type!=(split?Type::Motion:Type::Snapshot)) return false;
    if (split && (!m.read(sequence) || !sequence || !m.read(revision) || !revision)) return false;
    uint8_t sliding=0;
    constexpr int maxBreach=mapSize::full?mapSize::half:180;
    if (!m.read<HauntMotion>(s.haunt) ||
        (s.haunt.dressedMeal() && (!m.read(s.haunt.mealOutfit) || !m.read(s.haunt.mealFit))) ||
        !(std::abs(s.haunt.breach.x)<=maxBreach && std::abs(s.haunt.breach.z)<=maxBreach) ||
        s.haunt.choirAt < -10000 || s.haunt.choirAt>limit+1 || s.haunt.breachAt < -10000 || s.haunt.breachAt>limit ||
        !m.read(s.tick) || s.tick<0 || s.tick>limit || !s.haunt.validLeap(s.tick) ||
        !m.read(s.round) || !m.read(s.ack) || !m.read(s.bits.doors) || (s.bits.doors&0xc000) ||
        !m.read(s.bits.unlatched) || s.bits.unlatched>(mapSize::full?7:0) ||
        !m.read(s.bits.district) || !mapSize::playable(s.bits.district) || !m.read(s.bits.weatherSeed) ||
        !m.read(s.bags.site) || (s.bags.active() &&
          (s.bags.site>=world(s.bits).sites.size() || s.bags.site>127 || !world(s.bits).sites[s.bags.site].luggage() ||
           !m.read(s.bags.opener) || s.bags.opener>=actors || (s.bags.opener>=clients && s.bags.opener<firstScav) ||
           !m.read(s.bags.began) || s.bags.began<0 || s.bags.began>s.tick ||
           !m.read(s.bags.dx) || !m.read(s.bags.dz) || s.bags.dx*s.bags.dx+s.bags.dz*s.bags.dz>BagWake::extent*BagWake::extent)) ||
        !m.read(sliding) || (sliding>>1)>(mapSize::full?44:0) ||
        ((sliding&1) && (!m.read(s.bits.rails) || !s.bits.moving() ||
            ((s.bits.rails[0]|s.bits.rails[1])&0xc0000000u) || (s.bits.rails[2]&~0x1ffffffu))) ||
        !m.read(r.watch) || r.watch>=6 || !m.read(r.breakers) || r.breakers>3 ||
        !m.read(r.onCall) || r.onCall>8 || (r.onCall&(r.onCall-1)) || (r.onCall&(1<<serviceExit(s.bits))) ||
        !m.read(r.surge) || (r.surge!=1 && r.surge!=3) ||
        !m.read(r.serviceUntil) || r.serviceUntil<0 || r.serviceUntil>limit+5400 ||
        (bool(r.serviceUntil)!=(r.breakers==3)) || !m.read(r.first) || r.first>1 ||
        (r.breakers && !(r.breakers&(1<<r.first))) || !m.read(r.sounded) || r.sounded<0 || r.sounded>s.tick ||
        !m.read(s.player) || s.player.entryKeys>7 || !s.player.portal.valid() || s.player.hitTick<0 || s.player.hitTick>s.tick+1 ||
        s.player.searchUntil<0 || s.player.carryUntil<0 || s.player.exits>15 || s.player.calling>8 ||
        (s.player.calling&(s.player.calling-1)) || (s.player.calling&s.player.exits) ||
        !(s.player.reload>=0 && s.player.reload<=8) || s.player.changeLoad>1 ||
        !(s.player.reloadSpan>=0 && s.player.reloadSpan<=8) || s.player.reloadCount>54 ||
        !(s.player.shoulder>=0 && s.player.shoulder<=1) ||
        !(s.player.bloom>=0 && s.player.bloom<=24 && s.player.unsettled>=0 && s.player.unsettled<=1) ||
        !(s.player.shotAge>=0 && s.player.shotAge<=2) || s.player.triggerHeld>1 || !s.player.kick.valid() ||
        (s.player.changeLoad && !s.player.reload) || s.player.holstered>1 ||
        !s.player.gear.valid(boostedLoad) || !s.player.diet.valid() || (s.player.holstered && (!isFrame(s.player.kit().frame) || s.player.reload)) ||
        !s.player.health.valid() || s.player.poisonLoss>=600 || s.player.depletionLoss>=600 || s.player.opened < -1 ||
        std::abs(s.player.velX) > 12000 || std::abs(s.player.velZ) > 12000 ||
        !std::isfinite(s.player.xp[3]) || s.player.xp[3]<0 || s.player.xp[3]>searchMastery ||
        (s.player.searching() && (s.player.opened<0 || s.player.searchUntil>s.tick+132)) ||
        s.player.searchPaused>1 || (s.player.searchPaused && s.player.searchUntil) ||
        (!s.player.searching() && s.player.searchPocket) ||
        bool(s.player.carryUntil)!=bool(s.player.searchTag) || s.player.carryUntil>s.tick+132 ||
        s.player.opened>=lootLimit || s.round<=0 || s.player.venom>3300 || s.player.slick>231 || s.player.torch > 1 || s.player.vision > 1 ||
        (s.player.torch && !s.player.gear.lamp()) || (s.player.vision && s.player.gear.helmetMod != NightGlass))
        return false;
    if (s.player.result<-1 || s.player.result>1 || s.player.hitTick>limit+1 ||
        s.player.leadFoot>1 || !(s.player.walk>=0 && s.player.walk<1000) ||
        s.player.impact>48 || s.player.lastZone>Zone::RightLeg ||
        (s.player.result && (!getReport(m,s.report,s.player.result) || s.report.huntTotal()>s.player.kills))) return false;
    uint8_t fields=0;
    constexpr unsigned validFields=((1u<<clients)-1u)|64u|(mapSize::full?128u:0u);
    if(!m.read(fields) || (fields&~validFields))return false;
    uint8_t dressed=0,equipped=0;
    if(fields&64) {
        if(!m.read(dressed) || !dressed)return false;
        if((dressed&128) && (!m.read(equipped) || !equipped))return false;
        dressed&=127;
        if(unsigned(dressed|equipped)>=(1u<<clients))return false;
    }
    s.particle={};
    if(fields&128){
        int16_t x,z;
        uint8_t age;
        if(!m.read(x) || !m.read(z) || !m.read(age) || !m.read(s.particle.bearing))return false;
        s.particle.site={x*unit,z*unit};
        s.particle.began=s.tick-age;
        if(!s.particle.active(s.tick) || !ParticleFall::onMap(s.particle.site,s.bits))return false;
    }
    s.fields={};
    for(int i=0;i<clients;++i)if(fields&(1<<i)){
        uint8_t state=0,age=0;
        if(!m.read(state)||!m.read(age))return false;
        auto &v=s.fields[i];
        v.station=int8_t(state&127);
        if(state&128)v.collapse=age;
        else v.ticks=age;
        if(!v.valid())return false;
    }
    uint8_t night, count;
    if (!m.read(night) || (split && (night&6)))return false;
#ifdef DC_FULL_DISTRICTS
    s.bits.liftTravel=sliding>>1;
    for(int k=0;k<WorldState::locks;++k){
        const int i=WorldState::gates+2*k;
        if(s.bits.remaining(i) && !open(s.bits,i))return false;
    }
#endif
    if ((night&16) && (!m.read(s.choir) || !s.choir.valid(s.tick,s.haunt.choirAt,s.bits.district)))return false;
    if ((night&32) && (!m.read(s.switchboard) || !s.switchboard.valid(s.tick,s.bits)))return false;
    if (night&64) {
        auto &rite=s.rite;
        if (!m.read(rite.started) || !m.read(rite.owner) || !m.read(rite.station) || !m.read(rite.seals) ||
            rite.started<0 || rite.started>s.tick || rite.owner<-1 || rite.owner>=clients || rite.station<-1 || rite.station>2 ||
            (rite.owner<0)!=(rite.station<0) || (rite.seals>3 && rite.seals!=7) ||
            (rite.station>=0 && ((rite.seals&(1<<rite.station)) || (rite.station==2 && rite.seals!=3))))return false;
    }
    if (!m.read(count) || count>s.beacons.size())return false;
    s.night = (night & 1) != 0;
    s.beacons = {};
    s.occupied = {};
    for (int i = 0; i < count; i++) {
        int16_t x, z;
        uint16_t left;
        Item k;
        if (!m.read(x) || !m.read(z) || !m.read(left) || !m.read(k))return false;
        int16_t up=0;
        if ((left&0x8000) && (!m.read(up) || up<0 || up*unit>64))return false;
        left&=0x7fff;
        if (!left || left > 7200 ||
            (k != Flare && k != Glowstick && !(k>=FogCapsule && k<=TanglePad))) return false;
        s.beacons[i] = {{x * unit, z * unit}, s.tick + left, k, up*unit};
    }
    ActorMask mask,motion;
    if(!m.read(mask) || !mask.valid() || ((dressed|equipped)&~mask.words[0]) || !m.read(motion))return false;
    for(size_t j=0;j<mask.words.size();++j)if(motion.words[j]&~mask.words[j])return false;
    array<Packed,actors> packed{};
    if(split)for(int j=clients;j<actors;++j)if(mask.has(j)){
        uint8_t hp;
        if(!m.read(hp))return false;
        packed[j].hp=hp;
    }
    for (int i=0;i<actors;++i) if (mask.has(i)) {
        auto &a=packed[i];
        if(split && i>=clients && !a.hp)continue;
        if(!m.read(a.x) || !m.read(a.z))return false;
        if(fineBearing(packed,mask,i,split)){
            if(!m.read(a.yaw))return false;
        } else {
            int8_t bearing;
            if(!m.read(bearing))return false;
            a.yaw=int16_t(std::lround(bearing*(pi*10000/128)));
        }
    }
    if(!actorColumns<false>(packed,mask,motion,split,[&](auto &value){return m.read(value);}))return false;
    VaultBatch vaults;
    for (auto &q : s.a) {
        const int index=int(&q-s.a.data());
        if(!mask.has(index)) {q={};continue;}
        auto &a=packed[index];
        int16_t deck=0;
        uint8_t heave=0;
        if (&q-s.a.data()<clients) {
            if (!m.read(a.hp))return false;
            if ((a.hp&0x8000) && (!m.read(deck) || deck<0 || deck*unit>64))return false;
            if((a.hp&0x4000) && (!m.read(heave) || !heave || heave>heaveFrames))return false;
            a.hp&=0x3fff;
            if(a.hp>maxHealth)return false;
        } else if(!split) {
            uint8_t hp;
            if (!m.read(hp)) return false;
            a.hp=hp;
        }
        const bool moving=motion.has(index);
        if (((a.faction>>2)&3)>unsigned(Bleed::Heavy))
            return false;
        q = {{a.x * unit, a.z * unit}, float(a.hp), a.yaw * .0001f, a.jump * .01f, a.lean * .01f,
             a.speed * .05f, uint8_t(a.pose&3), uint8_t(a.faction&3), a.look, a.pitch / 80.f, uint8_t(a.pose>>2)};
        q.heave=heave;
        if(index<clients && (equipped || dressed)) {
            const auto bit=1u<<index;
            if((equipped&bit) && (!m.read(q.fit) || !q.fit.bits))return false;
            if((dressed&bit) && !m.read(q.outfit))return false;
            if(((dressed|equipped)&bit) && (q.faction || !q.hp || !q.validDress()))return false;
        }
        if(q.pose==3 && q.faction==2) {
            if(!readLeap(m,q))return false;
            q.pose=0;
        } else if(q.pose==3) {
            uint8_t state;
            if(!m.read(state) || state>4)return false;
            q.pose=0;
            if(state>=1 && state<=3) {
                q.pose=state-1;
                if(&q-s.a.data()>=clients && !m.read(deck))return false;
                if(deck<=0 || deck*unit>64 || q.jump)return false;
                q.onCover=true;
            } else {
                if(!moving) {
                    if(!m.read(a.jump))return false;
                    q.jump=a.jump*.01f;
                }
                const float height=elevation(q.pos,s.bits)+deck*unit+q.jump;
                if(state==4) {
                    if(!vaults.read(m,q,height,s.bits.district))return false;
                } else if(!m.read(q.vault) || !q.vault.valid(s.bits.district))return false;
                float feet;
                const Vec at=q.vault.at(q.vault.frame,feet);
                if(dist(q.pos,at)>.025f || std::abs(height-feet)>.07f)return false;
                if(!moving)q.speed=dist(at,q.vault.at(q.vault.frame-1,feet))/tick;
            }
        }
        q.deck=deck*unit;
        if(!q.faction) {
            static_assert(raiderCount<=8); // Top bit of a live player's costume carries a laser sight.
            q.laser=q.look&128;
            q.look&=127;
            if((q.look>>4)>=raiderCount)return false;
        }
        q.wound=Bleed((a.faction>>2)&3);
        q.limp=a.faction>>4;
        if (q.limp) q.limpPhase=q.stride/64.f;
        if (q.faction==2) {
            q.lean=q.pitch=0;
            q.rhythm=uint8_t(&q-s.a.data());
            q.glance=a.lean;
            q.focusHeight=a.pitch;
            if ((!q.leap && !m.read(q.gesture)) || ((q.look&8) && !q.named()))return false;
            if (q.limp || (q.leap && q.emerging()))return false;
            if(q.emerging() && (&q!=&s.a[BagWake::slot] || !s.bags.claimed(q.glance) ||
               q.action()!=Gesture::Forage || -q.focusHeight>BagWake::duration))return false;
        } else if (readLook(q)) {
            if(q.vault.active())return false;
            q.duck=a.jump/255.f;
            q.jump=0;
            q.pitch=((uint8_t(a.pitch)&31)-16)/24.f;
            int angle=uint8_t(a.pitch)>>5;
            q.bearing=int8_t(std::round((angle>4?angle-8:angle)*(127.f/4)));
        } else if (q.stride && !q.creeping() && !q.limp) return false;
        if (&q-s.a.data()<clients) {
            uint8_t phase;
            if(!m.read(phase))return false;
            q.swing={Grip(phase>>6),uint8_t(phase&63)};
            if((q.swing.frame && (q.vault.active() || !m.read(q.swing.contact))) || !q.swing.valid())return false;
            if(q.hp>0 && !q.faction && q.swing.grip!=Grip::Fists && !readWeapon(m,q))return false;
        } else if(!split && q.hp>0 && q.faction==1) {
            if(!readWeapon(m,q))return false;
        } else if(q.hp>0 && q.faction==scavFaction) {
            q.weapon={Kite};
            q.swing.grip=Grip::Short;
        }
    }
    if(vaults.next!=vaults.count)return false;
    if (s.choir.captive>=0) {
        const auto &caught=s.a[s.choir.captive];
        if (caught.hp<=0 || caught.faction==2 || s.haunt.holds(s.choir.captive))return false;
    }
    for (const auto &line:s.switchboard.lines)
        if(line.connected() && s.a[line.listener].hp<=0)return false;
    if (s.rite.owner>=0 && s.a[s.rite.owner].hp<=0)return false;
    if (s.haunt.captive>=0) {
        const auto &caught=s.a[s.haunt.captive];
        const int held=s.haunt.heldTicks(s.tick);
        if (held<0 || held>=Haunting::spit+Haunting::flight || caught.hp<=0 || caught.faction==2) return false;
    }
    if(night&128) {
        uint8_t count;
        if(!m.read(count) || count==0 || count>2)return false;
        for(int k=0;k<count;k++) {
            uint8_t j;
            if(!m.read(j) || j>=actors)return false;
            auto &v=s.a[j];
            if(v.fall.active() || v.hp<=0 || v.faction==2 || v.braced || v.swing.frame || v.vault.active() || v.onCover ||
               !m.read(v.fall) || !v.fall.valid())return false;
        }
    }
    if (!split && !readContents(m,s)) return false;
    if (night&8) {
        uint8_t active;
        if (!m.read(active) || !active || active>boltCount) return false;
        for (int i=0;i<active;i++) if(!readBolt(m,s.bolts[i],s.tick,split))return false;
    }
#ifdef DC_FULL_DISTRICTS
    uint8_t dirty;
    if(!m.read(dirty) || (dirty>>s.glazing.words.size()))return false;
    s.glazing={};
    const auto panes=trial::layout(s.bits.district).panes.size();
    for(unsigned i=0;i<s.glazing.words.size();++i)if(dirty&(1u<<i)) {
        auto &word=s.glazing.words[i];
        if(!m.read(word) || !word || i*64>=panes)return false;
        const unsigned available=unsigned(panes)-i*64;
        if(available<64 && (word>>available))return false;
    }
#endif
    if (split) return !m.left();
    if ((night & 2) && !m.read(s.carried)) return false;
    if ((night & 4) && (s.player.opened < 0 || !m.read(s.inspectedPacks))) return false;
    return !m.left() && s.carried.valid(s.player.gear) && s.inspectedPacks.valid(s.inspected);
}
bool decodeSnapshot(Packet m,Snapshot &s) {
    uint32_t sequence=0,revision=0;
    return readMotion(m,s,false,sequence,revision);
}
static void applyMotion(const Snapshot &s, Game &g,int id) {
    if (g.round != s.round || g.bits.district != s.bits.district) g.effects.clear();
    g.glazing = s.glazing;
    g.haunt = s.haunt;
    g.choir = s.choir;
    g.rite = s.rite;
    g.switchboard = s.switchboard;
    g.bags = s.bags;
    g.particle = s.particle;
    g.conditions = s.conditions;
    g.night = s.night;
    g.beacons = s.beacons;
    g.bolts = s.bolts;
    g.time = s.tick;
    g.round = s.round;
    g.bits = s.bits;
    for(int i=0;i<clients;++i)if(i!=id)g.p[i].portal=s.fields[i];
    g.p[id] = s.player;
    g.reports[id]=s.report;
    g.a = s.a;
}
static void applyContents(const Snapshot &s, Game &g,int id) {
    g.carried[id]=s.carried;
    g.views[id]={};
    g.loot.resize(s.count);
    for (int i = 0; i < s.count; i++) {
        auto &c = g.loot[i];
        c = {s.pos[i], s.kind[i]};
        c.outfit = s.outfit[i];
        c.deck = s.deck[i];
        c.pouch = s.pouch[i];
        c.searched = (s.searched[i/8] & (1 << (i%8))) != 0;
        c.shown = s.shown[i];
        if (i == s.player.opened) {
            c.bag = s.inspected;
            c.packs = s.inspectedPacks;
        }
        c.unopenedStock = (s.occupied[i / 8] & (1 << (i % 8))) != 0;
    }
    for(auto &[index,look]:s.appearances)g.loot[index].appearance=look;
}

void applySnapshot(const Snapshot &s,Game &g,int id) {
    applyMotion(s,g,id);
    applyContents(s,g,id);
}
static Packet marketPacket(const Game &g, int id) {
    Packet m(Type::Market);
    const auto &u=g.user[id];
    m.put(u.runs);m.put(u.done);m.put(u.accepted);m.put(u.secured);m.put(u.wardrobe.voice);
    m.put(u.stash);m.put(u.gear);m.put(u.xp);
    m.put(u.wardrobe.owned);m.put(u.wardrobe.latest);m.put(u.wardrobe.look);
    m.put(u.stored);m.put(u.packed);
    m.put(u.table);m.put(u.staged);m.put(u.builds);m.put(u.horrorKills);m.put(u.shelves);m.put(u.tolerance);
    m.put(u.facilities);
    m.put(g.prices);
    m.put(uint8_t(g.orders.size()));
    for (const auto &o:g.orders) {
        m.put(o.id); m.put(uint8_t(o.seller)); m.put(o.price);
        m.put(o.item); m.put(o.loss); m.put(o.quantity);
        if (isFrame(o.item)) m.put(o.kit);
    }
    return m;
}
bool receiveMarket(Packet m,Game &g,int id) {
    if (id<0 || id>=clients) return false;
    m.offset=0;
    Type type;
    Profile u;
    array<float,Count> prices;
    uint8_t n;
    if (!m.read(type) || type!=Type::Market || !m.read(u.runs) ||
        !m.read(u.done) || !m.read(u.accepted) || !m.read(u.secured) || !m.read(u.wardrobe.voice) || !m.read(u.stash) ||
        !m.read(u.gear) || !m.read(u.xp) || !m.read(u.wardrobe.owned) ||
        !m.read(u.wardrobe.latest) || !m.read(u.wardrobe.look) || !m.read(u.stored) || !m.read(u.packed) ||
        !m.read(u.table) || !m.read(u.staged) || !m.read(u.builds) || !m.read(u.horrorKills) ||
        !m.read(u.shelves) || !m.read(u.tolerance) || !m.read(u.facilities) || u.shelves>paidShelves)return false;
    u.syncStash();
    if (!u.valid() || !m.read(prices) || !m.read(n) || n>28) return false;
    for(float p:prices) if (!(p>=.55f && p<=2.f)) return false;
    vector<Order> orders;
    orders.reserve(n);
    for (int i=0;i<n;i++) {
        Order o;
        uint8_t seller;
        if (!m.read(o.id) || !m.read(seller) || !m.read(o.price) ||
            !m.read(o.item) || !m.read(o.loss) || !m.read(o.quantity) ||
            !isItem(o.item) || !items[o.item].value ||
            o.id<=0 || (i && o.id<=orders.back().id) || seller>=clients ||
            o.price<=0 || o.price>99999 || !o.quantity || o.quantity>maxStack(o.item) ||
            o.loss>(isArmour(o.item)?100:0)) return false;
        if (isFrame(o.item) && (!m.read(o.kit) || !o.kit.valid() ||
            (o.kit.frame!=None && o.kit.frame!=o.item))) return false;
        o.seller=seller;
        orders.push_back(o);
    }
    if (m.left()) return false;
    g.user[id]=std::move(u);
    g.prices=prices;
    g.orders=std::move(orders);
    return true;
}

bool Replication::refreshMarket(const Game &g,int id) {
    auto next=marketPacket(g,id);
    if(next.data==market.data) return false;
    market=std::move(next);
    return true;
}
namespace {
// A guard keeps the same visible weapon for the whole shift. Send it
// with storage revisions once the guard arrives. This also keeps reserves
// out of the client's view until the server has actually placed them.
void writeIssue(Packet &m,const Game &g) {
    ActorMask issued;
    for(int i=clients;i<firstScav;++i)
        if(g.a[i].faction==1 && g.a[i].hp>0 && isFrame(g.a[i].weapon.frame))issued.set(i);
    m.put(issued.words);
    for(int i=clients;i<firstScav;++i)if(issued.has(i))writeWeapon(m,g.a[i].weapon);
}
bool readIssue(Packet &m,Snapshot &s) {
    ActorMask issued;
    if(!m.read(issued.words) || !issued.valid())return false;
    for(int i=0;i<actors;++i)if(issued.has(i)) {
        if(i<clients || i>=firstScav)return false;
        auto &v=s.a[i];
        v.faction=1;
        if(!readWeapon(m,v) || !isFrame(v.weapon.frame))return false;
    }
    return true;
}
void showIssue(const Snapshot &s,Game &g) {
    for(int i=clients;i<firstScav;++i) {
        auto &v=g.a[i];
        if(v.faction==1 && v.hp>0 && s.a[i].faction==1) {
            v.weapon=s.a[i].weapon;
            v.swing.grip=s.a[i].swing.grip;
        }
    }
}
}
bool Replication::refresh(const Game &g,int id) {
    Packet next(Type::Contents);
    // Serialize only the private view. Other runners' open grids and
    // nested gear are never part of this subscriber's inventory stream.
    next.put(g.round);
    next.put(g.bits.district);
    const int opened=g.p[id].opened;
    next.put(int16_t(opened));
    writeContents(next,g,id);
    next.put(g.carried[id]);
    if (opened>=0) next.put(g.visiblePacks(id));
    writeIssue(next,g);
    next.put(revision);
    if(next.data==contents.data) return false;
    ++revision;
    std::memcpy(next.data.data()+next.size-sizeof(revision),&revision,sizeof(revision));
    contents=std::move(next);
    return true;
}
// A normal playtest frame goes straight to ENet. When the six runners,
// both live throws, bolts and encounter state coincide, pack this update
// on its own. No dictionary depends on an earlier (possibly lost) packet.
// Decompression always has a fixed bound, even for a corrupt length.
namespace {
constexpr size_t softLimit=mapSize::full ? 720 : 1100, motionLimit=3072;
constexpr size_t singlePacketLimit=1350;
using wire::motionDictionary;
// Store the high-entropy coordinates verbatim. Compress the two remaining
// regions together. Prepending their offset, size and bytes to the preset includes them
// in zlib's dictionary checksum, even though they bypass Deflate.
constexpr size_t crowdHeader=1+sizeof(PositionSpan);
static_assert(crowdHeader==5);
static auto crowdPreset(const uint8_t *at,PositionSpan span) {
    std::array<uint8_t,sizeof(span)+actors*6+motionDictionary.size()> result{};
    std::memcpy(result.data(),&span,sizeof(span));
    std::memcpy(result.data()+sizeof(span),at,span.size);
    std::copy(motionDictionary.begin(),motionDictionary.end(),result.begin()+sizeof(span)+span.size);
    return result;
}

static size_t compressCrowd(Packet &m,PositionSpan span,uint8_t *out,size_t capacity) {
    if(!span.valid(m.size) || capacity<=crowdHeader+span.size)return 0;
    auto *xyz=m.data.data()+span.offset;
    const auto dictionary=crowdPreset(xyz,span);
    z_stream z{};
    if(deflateInit(&z,Z_BEST_COMPRESSION)!=Z_OK)return 0;
    size_t size=0;
    z.avail_out=uInt(capacity-crowdHeader-span.size);
    z.next_out=out+crowdHeader+span.size;
    z.next_in=m.data.data();
    z.avail_in=span.offset;
    if(deflateSetDictionary(&z,dictionary.data(),uInt(sizeof(span)+span.size+motionDictionary.size()))==Z_OK &&
       deflate(&z,Z_NO_FLUSH)==Z_OK && z.avail_in==0){
        z.next_in=xyz+span.size;
        z.avail_in=uInt(m.size-span.offset-span.size);
        if(deflate(&z,Z_FINISH)==Z_STREAM_END){
            out[0]=uint8_t(Type::CrowdMotion);
            std::memcpy(out+1,&span,sizeof(span));
            std::memcpy(out+crowdHeader,xyz,span.size);
            size=crowdHeader+span.size+z.total_out;
        }
    }
    deflateEnd(&z);
    return size;
}
static bool unpackCrowd(Packet &m,uint8_t *out) {
    if(m.size<=crowdHeader)return false;
    PositionSpan span;
    std::memcpy(&span,m.data.data()+1,sizeof(span));
    if(!span.valid(motionLimit) || m.size<=crowdHeader+span.size)return false;
    auto *xyz=m.data.data()+crowdHeader;
    const auto dictionary=crowdPreset(xyz,span);
    z_stream z{};
    if(inflateInit(&z)!=Z_OK)return false;
    z.next_in=xyz+span.size;
    z.avail_in=uInt(m.size-crowdHeader-span.size);
    z.next_out=out;
    z.avail_out=uInt(motionLimit-span.size);
    const bool valid=inflate(&z,Z_FINISH)==Z_NEED_DICT &&
        inflateSetDictionary(&z,dictionary.data(),uInt(sizeof(span)+span.size+motionDictionary.size()))==Z_OK &&
        inflate(&z,Z_FINISH)==Z_STREAM_END && !z.avail_in;
    const size_t n=z.total_out;
    inflateEnd(&z);
    if(!valid || n<span.offset || n+span.size<softLimit || out[0]!=uint8_t(Type::Motion))return false;
    std::memmove(out+span.offset+span.size,out+span.offset,n-span.offset);
    std::memcpy(out+span.offset,xyz,span.size);
    m=Packet(out,n+span.size);
    return true;
}
Packet packBusyFrame(Packet m,PositionSpan span) {
    if(m.size<softLimit || m.size>motionLimit)return m;
    std::array<uint8_t,motionLimit> bytes;
    uLongf count=m.size-1;
    if(compress2(bytes.data()+1,&count,m.data.data(),m.size,Z_BEST_SPEED)!=Z_OK || count+1>=m.size)
        return m;
    // Reserve space for the transport envelope and a few extra
    // moving actors. Only retry the busiest frames.
    if(count+1>=singlePacketLimit-70) {
        std::array<uint8_t,motionLimit> dense;
        if(const auto n=compressCrowd(m,span,dense.data(),count))
            return Packet(dense.data(),n);
    }
    bytes[0]=uint8_t(Type::PackedMotion);
    return Packet(bytes.data(),count+1);
}
bool unpackBusyFrame(Packet &m) {
    if(!m.size || m.size>m.data.size() || m.size>motionLimit)return false;
    if(m.data[0]!=uint8_t(Type::PackedMotion) && m.data[0]!=uint8_t(Type::CrowdMotion))return true;
    std::array<uint8_t,motionLimit> bytes;
    if(m.data[0]==uint8_t(Type::CrowdMotion))return unpackCrowd(m,bytes.data());
    uLongf count=bytes.size();
    uLong used=m.size-1;
    if(uncompress2(bytes.data(),&count,m.data.data()+1,&used)!=Z_OK || used+1!=m.size ||
       count<softLimit || bytes[0]!=uint8_t(Type::Motion))return false;
    m=Packet(bytes.data(),count);
    return true;
}
}
Packet Replication::motion(const Game &g,int id) {
    PositionSpan span;
    auto packet=writeMotion(g,id,++sequence,revision,&span);
    return packBusyFrame(std::move(packet),span);
}

bool StorageSync::accept(Game &g,int id) {
    if (wanted!=revision || !wanted || cache.round!=g.round || cache.bits.district!=g.bits.district ||
        cache.player.opened!=opened || !cache.carried.valid(g.p[id].gear)) return false;
    if (wanted!=applied) {
        applyContents(cache,g,id);
        showIssue(cache,g);
        applied=wanted;
    }
    g.p[id].opened=opened;
    return true;
}
bool StorageSync::receive(Packet m,Game &g,int id) {
    m.offset=0;
    Type type;
    Snapshot s;
    int16_t site;
    uint32_t number;
    if (id<0 || id>=clients || !m.read(type) || type!=Type::Contents ||
        !m.read(s.round) || s.round<=0 || !m.read(s.bits.district) || !mapSize::playable(s.bits.district) ||
        !m.read(site) || site<-1 || site>=lootLimit) return false;
    s.player.opened=site;
    if (!readContents(m,s) || !m.read(s.carried) ||
        (site>=0 && !m.read(s.inspectedPacks)) || !readIssue(m,s) || !m.read(number) || !number || m.left() ||
        number<=revision || number<wanted || !s.inspectedPacks.valid(s.inspected)) return false;
    if(number==wanted && (s.round!=g.round || s.bits.district!=g.bits.district ||
                          site!=opened || !s.carried.valid(g.p[id].gear))) return false;
    cache=std::move(s);
    revision=number;
    if (wanted==number) return accept(g,id);
    return true;
}
bool StorageSync::observe(Packet m,Snapshot &s,Game &g,int id) {
    uint32_t serial=0,number=0;
    if (id<0 || id>=clients || !unpackBusyFrame(m) || !readMotion(m,s,true,serial,number) ||
        serial<=sequence || number<wanted) return false;
    // Newer movement always advances, even while a large bag is in flight.
    // Only the matching round, district and inspected container may be used.
    if (number==revision && (cache.round!=s.round || cache.bits.district!=s.bits.district ||
        s.player.opened!=cache.player.opened || !cache.carried.valid(s.player.gear))) return false;
    if (!sequence || s.round!=g.round || s.bits.district!=g.bits.district) {
        g.loot.clear();
        for (auto &site:world(s.bits).sites) g.loot.push_back({site});
    }
    sequence=serial;
    wanted=number;
    opened=s.player.opened;
    // Keep showing the last confirmed loadout while a different reliable
    // revision is in flight. Never reuse another round's equipment.
    if(number!=revision && applied && s.round==g.round && s.bits.district==g.bits.district) {
        for(int i=clients;i<firstScav;++i)if(s.a[i].faction==1 && s.a[i].hp>0 && g.a[i].faction==1) {
            s.a[i].weapon=g.a[i].weapon;
            s.a[i].swing.grip=g.a[i].swing.grip;
        }
    }
    applyMotion(s,g,id);
    if(applied==wanted)showIssue(cache,g);
    if (applied!=wanted && !accept(g,id)) {
        g.p[id].opened=-1;
        g.carried[id]={};
    }
    return true;
}

void VoiceLevel::reset() {
    if (decoder) opus_decoder_destroy(decoder);
    decoder=nullptr;
    lastCue=lastFrame=-100;
    active=burst=0;
    priorRange=0;
}
bool VoiceLevel::accept(Game &g,int id,const uint8_t *data,size_t size) {
    if (id<0 || id>=clients || g.a[id].hp<=0 || !data || !size || size>400) return false;
    const int n=int(size);
    if (opus_packet_get_nb_samples(data,n,48000)!=960 || opus_packet_get_nb_channels(data)!=1) return false;
    if (g.round!=round || g.time<lastFrame || g.time-lastFrame>30) {
        reset();
        round=g.round;
    }
    // Allow ordinary packet jitter without processing an unbounded number
    // of frames between simulation steps.
    if (lastFrame!=g.time) burst=0;
    if (burst>=4) return false;
    lastFrame=g.time;
    ++burst;
    if (!decoder) {
        int error;
        decoder=opus_decoder_create(48000,1,&error);
        if (!decoder) return false;
    }
    float pcm[960];
    if (opus_decode_float(decoder,data,n,pcm,960,0)!=960) return false;
    float square=0;
    for (float s:pcm) square+=s*s;
    const float rms=std::sqrt(square/960);
    // Silence, codec comfort noise and isolated clicks should not give
    // someone away. A whisper carries less far than a shouted warning.
    if (rms<.005f) { active=0; return true; }
    active=std::min(2,active+1);
    const float reach=clamp(4.f+10.5f*std::log10(rms/.005f),4.f,20.f);
    if (active>=2 && (g.time-lastCue>=12 || reach>priorRange+3)) {
        g.hear(g.a[id].pos,reach,id,false,Game::Noise::Speech);
        lastCue=g.time;
        priorRange=reach;
    }
    return true;
}

static string guestRoot() {
    char *folder=SDL_GetPrefPath("Kestrel",mapSize::profile);
    string path=folder?folder:"";
    SDL_free(folder);
    return path;
}
void serve(uint16_t port, bool night, int area) {
    ENetAddress addr{ENET_HOST_ANY, port};
    auto *h = enet_host_create(&addr, clients, 4, 0, 0);
    if (!h)
        throw std::runtime_error("Cannot bind ENet server");
    Game g(std::random_device{}());
    const char *base=SDL_GetBasePath();
    if (!base) throw std::runtime_error(SDL_GetError());
    g.cast=dialogue::readLibrary(string(base)+"assets/cast.dcv",true);
    g.night = night;
    if(!g.selectDistrict(area))throw std::runtime_error("District unavailable");
    array<ControlStream,clients> controls{};
    array<bool, clients> joined{},pending{};
    const auto root=guestRoot();
    array<wear::GuestBook,clients> books{};
    auto saveGuest=[&](int id){
        if(!books[id].flush(g.user[id].wardrobe,g.user[id].horrorKills,g.user[id].tolerance))
            std::cerr<<"Could not save guest record for seat "<<id<<"\n";
    };
    array<Replication,clients> outgoing;
    array<VoiceLevel,clients> speech;
    array<bool,clients> numberedVoice{};
    array<std::bitset<clients>,clients> heardLast{};
    std::cout << world(g.bits).name << " / UDP " << port << " / 60 Hz / six slots" << std::endl;
    using Clock = std::chrono::steady_clock;
    auto next = Clock::now();
    int frame = 0;
    bool dirty = false;
    while (true) {
        ENetEvent ev{};
        while (enet_host_service(h, &ev, 0) > 0) {
            int id = int(ev.peer - h->peers);
            if (ev.type == ENET_EVENT_TYPE_CONNECT) {
                if (ev.data != protocol(g.cast.get())) {
                    enet_peer_disconnect(ev.peer, 1);
                    continue;
                }
                pending[id]=true;
                numberedVoice[id]=false;
                heardLast[id].reset();
                for (auto &audience:heardLast) audience.reset(id);
                outgoing[id]=Replication{};
                controls[id].reset(g.input[id]);
                g.acknowledged[id]=0;
            } else if (ev.type == ENET_EVENT_TYPE_DISCONNECT) {
                if (g.a[id].hp > 0)
                    g.settle(id, false);
                saveGuest(id);
                books[id]={};
                pending[id]=joined[id]=false;
                controls[id].reset(g.input[id]);
                speech[id].reset();
                g.orders.erase(std::remove_if(g.orders.begin(), g.orders.end(),
                                              [&](Order o) { return o.seller == id; }),
                               g.orders.end());
                g.user[id] = Profile{};
                g.p[id] = Player{};
                dirty = true;
            } else if (ev.type == ENET_EVENT_TYPE_RECEIVE) {
                // Clients send commands, input or a single voice frame. Only the
                // authority can send variable-size inventories.
                if (ev.packet->dataLength > 512) { enet_packet_destroy(ev.packet); continue; }
                Packet m(ev.packet->data, ev.packet->dataLength);
                enet_packet_destroy(ev.packet);
                Type type;
                if(!m.read(type))continue;
                if(pending[id] && type==Type::Hello && ev.channelID==0) {
                    wear::Guest key{};
                    if(!m.read(key) || m.left())continue;
                    auto path=wear::guestFile(root,key);
                    // The same guest may launch a second client. Give it
                    // a temporary wardrobe instead of two competing writers.
                    for(const auto &book:books)if(path==book.path)path.clear();
                    books[id].open(path,g.user[id].wardrobe,g.user[id].horrorKills,g.user[id].tolerance);
                    pending[id]=false;
                    joined[id]=true;
                    Packet hello(Type::Hello);
                    hello.put(id);
                    hello.put(uint8_t(!books[id].path.empty()));
                    hello.send(ev.peer,0,true);
                    dirty=true;
                    continue;
                }
                if(!joined[id])continue;
                if (type == Type::Control) {
                    controls[id].receive(m,g.input[id],frame+1);
                } else if (type == Type::Request) {
                    Command c{};
                    if (!m.read(c) || m.left() || c.op>Action::UnlockRoom)
                        continue;
                    if (!g.command(id, c)) {
                        Packet refused(Type::Refused);
                        refused.put(g.problem);
                        refused.send(ev.peer, 0, true);
                    }
                    dirty = true;
                } else if (type==Type::VoiceFrame && ev.channelID==0 && !m.left() && !numberedVoice[id]) {
                    numberedVoice[id]=true;
                    Packet(Type::VoiceFrame).send(ev.peer,0,true);
                } else if (type==Type::Voice || (type==Type::VoiceFrame && numberedVoice[id])) {
                    uint16_t serial=0;
                    if (type==Type::VoiceFrame && !m.read(serial)) continue;
                    if (!speech[id].accept(g,id,m.data.data()+m.offset,m.left())) continue;
                    const auto cover=dialogue::voiceCover(g.a[id],g.p[id].gear.wear(Head));
                    std::bitset<clients> audience;
                    for (int k=0;k<clients;++k) {
                        if (!joined[k] || k==id || g.a[k].hp<=0 || dist(g.a[k].pos,g.a[id].pos)>23) continue;
                        audience.set(k);
                        // A listener coming back into range must not repair a
                        // frame the host intentionally withheld.
                        const bool numbered=type==Type::VoiceFrame && numberedVoice[k] && heardLast[id][k];
                        Packet msg(numbered ? Type::VoiceFrame : Type::Voice);
                        if (numbered) msg.put(serial);
                        msg.put(id);
                        msg.put(g.a[id].pos);
                        msg.put(cover);
                        msg.data.insert(msg.data.end(),m.data.begin()+m.offset,m.data.end());
                        msg.size=msg.data.size();
                        msg.send(&h->peers[k],3);
                    }
                    heardLast[id]=audience;
                }
            }
        }
        auto now = Clock::now();
        if (now - next > std::chrono::milliseconds(200))
            next = now;
        while (now >= next) {
            next += std::chrono::nanoseconds(16666667);
            frame++;
            for (int j = 0; j < clients; j++)
                if (joined[j]) {
                    controls[j].expire(g.input[j],frame);
                    g.acknowledged[j] = controls[j].newest;
                    g.rewindTicks[j] =
                        std::min(9, 2 + int(std::min(250u, h->peers[j].roundTripTime) * .03f));
                }
            g.step();
            for (int j = 0; j < clients; j++)
                if (joined[j]) {
                    auto peer = &h->peers[j];
                    auto &tx=outgoing[j];
                    if (frame%2==0 && (g.a[j].hp>0 || dirty || frame%12==0)) {
                        if (tx.refresh(g,j)) tx.contents.send(peer,0,true);
                        tx.motion(g,j).send(peer,1);
                    }
                    if ((dirty || frame%60==0) && tx.refreshMarket(g,j)) {
                        saveGuest(j);
                        tx.market.send(peer,0,true);
                    }
                    if (g.a[j].hp > 0)
                        for (auto &e : g.events)
                            if (relaySound(e,g.a[j].pos)) {
                                Packet m(Type::Event);
                                m.put(e);
                                m.send(peer, 2, true);
                            }
                    if (g.a[j].hp > 0) {
                        for (const auto &s : g.effects) {
                            if (dist(g.a[j].pos, s.to) > 48 &&
                                (s.kind >= Fx::Blood || dist(g.a[j].pos, s.from) > 48)) continue;
                            encodeStrike(s).send(peer, 2, s.kind == Fx::Fall);
                        }
                    }
                }
            dirty = false;
            g.effects.clear();
            g.events.clear();
            enet_host_flush(h);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}
void Client::join(const string &name, uint16_t port,const dialogue::Library *cast) {
    host = enet_host_create(nullptr, 1, 4, 0, 0);
    if (!host)
        throw std::runtime_error("ENet client unavailable");
    ENetAddress a{};
    a.port = port;
    if (enet_address_set_host(&a, name.c_str()))
        throw std::runtime_error("Cannot resolve " + name);
    const auto root=guestRoot();
    bookmark=wear::bookmark(root.empty()?string{}:root+"guest-"+std::to_string(a.host)+"-"+std::to_string(port)+".bin");
    peer = enet_host_connect(host, &a, 4, protocol(cast));
    if (!peer)
        throw std::runtime_error("Cannot connect to host");
}
void Client::sendInput(Input i) {
    controlPacket(prediction.serial,i).send(peer,1);
}
void Client::command(Command c) {
    Packet m(Type::Request);
    m.put(c);
    m.send(peer, 0, true);
}
void Client::voice(Audio &audio) {
    int sent=0;
    for (; sent < 4; ++sent) {
        Packet m(numberedVoice ? Type::VoiceFrame : Type::Voice);
        if (numberedVoice) m.put(voiceSerial);
        m.data.resize(m.size+400);
        int n = audio.encode(m.data.data()+m.size);
        if (n <= 0)
            break;
        m.size += n;
        ++voiceSerial;
        m.send(peer, 3);
    }
    // The next service call can be a whole rendered frame away.
    if (sent) enet_host_flush(host);
}
void Client::poll(Game &g, Audio &audio) {
    const uint32_t now=enet_time_get();
    const uint32_t interval=lastPoll ? now-lastPoll : 0;
    lastPoll=now;
    ENetEvent ev{};
    while (enet_host_service(host, &ev, 0) > 0) {
        if(ev.type==ENET_EVENT_TYPE_CONNECT) {
            Packet hello(Type::Hello);
            hello.put(bookmark);
            hello.send(peer,0,true);
            continue;
        }
        if (ev.type == ENET_EVENT_TYPE_DISCONNECT) {
            disconnected = true;
            incompatible = id<0 && ev.data==1;
            if (incompatible) std::cerr<<"Client and host must use the same build and dialogue bank.\n";
            continue;
        }
        if (ev.type != ENET_EVENT_TYPE_RECEIVE)
            continue;
        Packet m(ev.packet->data, ev.packet->dataLength);
        enet_packet_destroy(ev.packet);
        Type type;
        if (!m.read(type))
            continue;
        if (type == Type::Hello) {
            int i;
            uint8_t durable=0;
            if (id<0 && m.read(i) && m.read(durable) && durable<=1 && !m.left() && i >= 0 && i < clients) {
                id = i;
                guestSave=durable;
                // Older hosts ignore this offer. Start with ordinary voice
                // and use frame numbers only after the host acknowledges.
                Packet(Type::VoiceFrame).send(peer,0,true);
            }
            continue;
        }
        if (id < 0)
            continue;
        switch (type) {
        case Type::Contents:
            storage.receive(std::move(m),g,id);
            break;
        case Type::CrowdMotion:
        case Type::PackedMotion:
        case Type::Motion: {
            Snapshot motion;
            const auto before=g.a;
            if (!storage.observe(std::move(m),motion,g,id)) break;
            previous=before;
            since=0;
            prediction.reconcile(motion,id);
            break;
        }
        case Type::Refused:
            if (!m.read(problem) || m.left() || problem>=Problem::Count) problem = Problem::Generic;
            prediction.winding=0;
            refused = true;
            break;
        case Type::VoiceFrame:
        case Type::Voice: {
            uint16_t serial=0;
            if (type==Type::VoiceFrame) {
                if (!m.left() && ev.channelID==0) { numberedVoice=true; break; }
                if (!numberedVoice || !m.read(serial)) break;
            }
            int who;
            Vec pos;
            Cover cover;
            if (m.read(who) && m.read(pos) && m.read(cover) && cover<=Cover::Pressure && m.left() && m.left() <= 400 && g.a[id].hp > 0 &&
                std::isfinite(pos.x) && std::isfinite(pos.z))
                audio.receive(who,pos,g.a[id],g.bits,m.data.data()+m.offset,int(m.left()),cover,interval,
                              type==Type::VoiceFrame ? int(serial) : -1);
            break;
        }
        case Type::Strike: {
            Strike s{};
            if (decodeStrike(m,s) && g.round == s.round && s.frame >= g.time - 120 &&
                s.frame <= g.time + 120) g.effect(s);
            break;
        }
        case Type::Event: {
            Event e;
            if (m.read(e) && !m.left() && e.kind <= Sound::LastSound && e.floor <= Timber && (e.timbre&3)!=3 &&
                (e.muzzle==None || e.muzzle==Hush || e.muzzle==Veil || e.muzzle==Surge || e.muzzle==Choke) &&
                (e.kind!=Sound::Retch || retch::valid(e)) &&
                (e.kind!=Sound::Foliage || leafSound::valid(e)) &&
                (e.kind!=Sound::Visitor || (e.take<unsigned(Call::Count) && e.tone<visitorCount)) &&
                e.who>=-1 && e.who<actors && std::isfinite(e.pos.x) && std::isfinite(e.pos.z) &&
                std::isfinite(e.volume) && e.volume>=0 &&
                (e.kind==Sound::Dialogue ? (g.cast ? g.cast->accepts(e) :
                    !e.recording && dialogue::valid(e)) : !e.recording && !e.swallowed))
                g.events.push_back(e);
            break;
        }
        case Type::Market:
            receiveMarket(std::move(m),g,id);
            break;
        default:
            break;
        }
    }
}
Client::~Client() {
    if (peer)
        enet_peer_disconnect_now(peer, 0);
    if (host)
        enet_host_destroy(host);
}
} // namespace dc
