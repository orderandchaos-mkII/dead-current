#include "audio.hpp"
#include "impacts_audio.hpp"
#include "impact-surface.hpp"

namespace dc {
void Mixer::impactsFor(const Game &g,const Actor &ear,int id) {
    using impacts::Kind;
    static_assert(int(Kind::Stone)==Road && int(Kind::Sheet)==Metal && int(Kind::Water)==Waterway &&
                  int(Kind::Soil)==Earth && int(Kind::Wood)==Timber);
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
    // Eight pellets on one sheet make a single short clatter. Keep
    // distinct materials and simultaneous shots from other actors audible.
    struct Volley {
        int frame=-1;
        array<uint8_t,int(Kind::Flyby)+1> heard{};
    };
    array<Volley,actors> volleys;
    for (auto &s:g.effects) {
        if (s.round!=g.round || s.frame+15<g.time) continue;
        const float distance=dist(ear.pos,s.to);
        if(s.kind==Fx::Glass) {
            if(distance<39 && !windowBreak.empty()) {
                const float deck=std::max(0.f,s.h-1.48f-elevation(s.to,bits));
                const auto paths=acoustics(ear.pos,ear.yaw,s.to,bits,ear.deck,deck);
                for(int i=0;i<paths.count;++i)
                    play(windowBreak,paths.route[i],.89f,.965f+float(s.seed%13)*.006f,-1,-1,s.to);
            }
            continue;
        }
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

        if(s.owner<0 || s.owner>=actors)continue;
        auto &volley=volleys[s.owner];
        if(volley.frame!=s.frame)volley={s.frame};
        auto impact=[&](Kind k,Vec at,float volume,float delay) {
            const int index=volley.heard[int(k)]++;
            if(index>1 || (index && k==Kind::Flyby))return;
            const float energy=s.strength?clamp(.53f+.47f*std::sqrt(s.strength/64.f),.63f,1.19f):1.f;
            const float offset=index*(.011f+.0007f*(s.seed%13));
            playAt(k,s.seed,at,volume*energy*(index?.52f:1.f),delay+offset,index?1.08f:1.f);
        };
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
                    impact(Kind::Flyby,closest,.88f*(1-miss/2.6f),.018f);
            }
        }
        if (distance>26) continue;
        if (s.kind==Fx::Surface) {
            // Displace the source just clear of the material. Starting a
            // sound inside the struck wall would filter it on both sides.
            impact(Kind(impactSurface(s.to,s.h,s.ny,bits,s.frame)),s.to+s.normal*.035f,.79f,.022f);
        } else if (s.kind==Fx::Contact) {
            if (!plateContact(g,s)) impact(Kind::Contact,s.to,.58f,.021f);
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
