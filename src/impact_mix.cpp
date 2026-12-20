#include "audio.hpp"
#include "impacts_audio.hpp"

namespace dc {
namespace {
using impacts::Kind;
static_assert(int(Kind::Stone)==Road && int(Kind::Sheet)==Metal && int(Kind::Wood)==Timber);

Kind material(const Strike &s, WorldState bits) {
    const auto &d=world(bits);
    if (s.ny>.95f && s.h<=elevation(s.to,bits)+.09f)
        return Kind(ground(s.to,bits));
    for (auto &door:d.doors)
        if (inside(s.to,door.shape(),.023f)) return Kind::Sheet;
    for (const auto &trunk:d.trunks)
        if (inside(s.to,trunk,.023f)) return Kind::Wood;
    for (const auto &wall:d.blocks)
        if (wall.penetrable() && inside(s.to,wall,.023f)) return Kind::Sheet;
    return Kind::Stone;
}
}
void Mixer::impactsFor(const Game &g,const Actor &ear,int id) {
    const WorldState bits=g.bits;
    const float height=ear.eye(bits);
    auto playAt=[&](Kind kind,unsigned seed,Vec at,float gain,float delay=0,float pitch=1) {
        auto paths=acoustics(ear.pos,ear.yaw,at,bits);
        const float speed=1.f+(int((seed>>9)%19)-9)*.0031f;
        for (int i=0;i<paths.count;i++) {
            Path path=paths.route[i];
            path.delay+=delay;
            play(impacts::clip(kind,seed),path,gain,speed*pitch,-1,-1,at);
        }
    };
    for (auto &s:g.effects) {
        if (s.round!=g.round || s.frame+15<g.time) continue;
        const float distance=dist(ear.pos,s.to);
        if (s.kind==Fx::Blood || s.kind==Fx::Fall) {
            const bool fall=s.kind==Fx::Fall;
            const bool beast=fall ? s.body.faction==2 :
                             (s.owner>=0 && s.owner<actors && g.a[s.owner].faction==2);
            if(distance<16)playAt(Kind::Spurt,s.seed,s.to,(fall?.669f:.48f)*(1-distance*.036f),
                                  .023f,beast?.848f:1.f);
            if(!fall)continue;
        }
        if (s.kind==Fx::Fall) {
            if (distance>32) continue;
            const bool beast=s.body.faction==2;
            const float delay=s.body.pose==2 ? .037f : s.body.pose==1 ? .157f : .249f;
            playAt(beast?Kind::Collapse:Kind::Fall,s.seed,s.to,beast?1.11f:.86f,delay);
            auto floor=ground(s.to,bits);
            if (floor==Waterway || floor==Metal || floor==Timber)
                playAt(Kind(floor),s.seed+1,s.to,floor==Waterway?.48f:.23f,delay+.055f);
            continue;
        }

        const Vec line=s.to-s.from, offset=ear.view()-s.from;
        const float rise=s.h-s.y;
        const float lengthSq=line.x*line.x+line.z*line.z+rise*rise;
        // Only the segment that actually passed the listener is audible.
        // A short trace that ended against a wall has no wake beyond it.
        if (id!=s.owner && lengthSq>4.f) {
            float t=(line.x*offset.x+line.z*offset.z+rise*(height-s.y))/lengthSq;
            if (s.lift>0) {
                const float slope=rise+4*s.lift*(1-2*t);
                t+=(line.x*(offset.x-line.x*t)+line.z*(offset.z-line.z*t)+slope*(height-s.height(t)))/
                   std::max(.001f,lengthSq-rise*rise+slope*slope);
            }
            if (t>.012f && t<.998f) {
                const Vec closest=s.from+line*t;
                const float miss=std::hypot(dist(ear.view(),closest),s.height(t)-height);
                if (miss<2.6f && clear(ear.pos,closest,bits))
                    playAt(Kind::Flyby,s.seed,closest,.88f*(1-miss/2.6f),.018f);
            }
        }
        if (distance>26) continue;
        if (s.kind==Fx::Surface) {
            // Displace the source just clear of the material. Starting a
            // sound inside the struck wall would filter it on both sides.
            playAt(material(s,bits),s.seed,s.to+s.normal*.035f,.70f,.033f);
        } else if (s.kind==Fx::Contact) {
            const bool plate=std::any_of(g.events.begin(),g.events.end(),[&](const Event &e) {
                return (e.kind==Sound::PlateHit || e.kind==Sound::PlateBreak) && dist(e.pos,s.to)<.85f;
            });
            if (!plate) playAt(Kind::Contact,s.seed,s.to,.53f,.021f);
        }
    }

    // Snapshot decoding compacts the live bolt array. Use the source and
    // release tick instead of the array index for a single cue per flight.
    if (flybyRound!=g.round) {
        flybyRound=g.round;
        lastPass.fill(-1);
    }
    for (auto &bolt:g.bolts) {
        if (!bolt.live(g.time) || bolt.impact || bolt.owner>=actors || bolt.kind==Rasp ||
            bolt.fired<=lastPass[bolt.owner]) continue;
        const Vec point=bolt.pos(float(g.time));
        const float d=std::hypot(dist(ear.view(),point),bolt.height(float(g.time))-height);
        if (d>3.9f || !clear(ear.pos,point,bits)) continue;
        lastPass[bolt.owner]=bolt.fired;
        Kind kind=bolt.kind==Halo ? Kind::Halo : bolt.kind==Canker ? Kind::Canker : Kind::Venin;
        playAt(kind,unsigned(bolt.fired+bolt.owner),point,.95f);
    }
}
} // namespace dc
