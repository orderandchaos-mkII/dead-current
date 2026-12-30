#include "game.hpp"

namespace dc {
bool Game::beginMelee(int id) {
    if(id<0 || id>=clients || a[id].hp<=0 || held(id))return false;
    auto &runner=p[id];
    auto &v=a[id];
    if(v.swing.frame || runner.reload || runner.cd>0 || runner.opened>=0 || rite.owner==id)
        return fail(Problem::Busy);
    for(auto &line:switchboard.lines)if(line.listener==id)return fail(Problem::Busy);
    Swing move{runner.grip(),1,0};
    const auto &rule=move.rule();
    if(runner.stam<rule.stamina || runner.tired)return fail(Problem::Winded);
    runner.stam-=rule.stamina;
    v.swing=move;
    return true;
}

namespace {
struct Contact {
    int target=-1;
    bool song=false;
    Vec pos{};
    float y=0;
    Zone zone=Zone::Auto;
};
// Test a small swept patch at the current pose. All probes start at the
// same eye so the outer edge cannot reach around an intervening corner.
// Sheets, trunks and moving leaves must stop even a very short swing.
bool surface(const Ray &r,WorldState bits,float radius,ContactSound &material,Vec &point);
Contact probe(const Game &g,int id,const Ray &ray) {
    Contact c;
    float closest=1;
    for(int j=0;j<actors;++j) {
        const auto &v=g.a[j];
        if(j==id || v.hp<=0 || dist(ray.a,v.pos)>3.7f)continue;
        Zone z=bodyHit(v,ray,g.bits,closest,g.time);
        if(z!=Zone::Auto) {c.target=j;c.zone=z;}
    }
    c.song=g.choir.alive() && g.choir.age(g.time)>=0 && g.choir.contact(ray,g.bits,closest,g.time);
    if(c.target<0 && !c.song)return {};
    c.pos=ray.a+(ray.b-ray.a)*closest;
    c.y=ray.y+(ray.h-ray.y)*closest;
    Vec wall;
    ContactSound material{};
    if(surface({ray.a,c.pos,ray.y,c.y},g.bits,g.a[id].swing.rule().spread*.6f,material,wall))return {};
    return c;
}
bool surface(const Ray &r,WorldState bits,float radius,ContactSound &material,Vec &point) {
    const auto &d=world(bits);
    float nearest=r.terrainHit(bits);
    if(nearest<1) {
        constexpr ContactSound byFloor[]={ContactSound::Hard,ContactSound::Metal,ContactSound::Water,
                                         ContactSound::Dirt,ContactSound::Wood};
        static_assert(std::size(byFloor)==int(Timber)+1);
        material=byFloor[ground(r.a+(r.b-r.a)*nearest,bits)];
    }
    auto test=[&](Block b,ContactSound kind) {
        float lo=0,hi=1;
        // Expand physical surfaces by the hand radius. A nearly shut
        // door may admit a centre ray but cannot admit the striking hand.
        b.w+=2*radius;b.d+=2*radius;
        b.y-=radius;b.h+=2*radius;
        if(r.intersectWorld(b,bits,lo,hi) && lo<nearest) {
            nearest=lo;material=kind;
        }
        return false; // visit both travelling leaves
    };
    for(const auto &b:d.blocks)test(b,b.penetrable()?ContactSound::Metal:ContactSound::Hard);
    for(const auto &b:d.trunks)test(b,ContactSound::Wood);
#ifdef DC_FULL_DISTRICTS
    if(bits.liftTravel<44)test(bits.shutter(),ContactSound::Metal);
#endif
    for(int k=0;k<int(d.barriers().size());k++)
        gateContact(bits,k,d.barriers()[k],[&](Block b){return test(b,ContactSound::Metal);});
    point=r.a+(r.b-r.a)*nearest;
    return nearest<1;
}
}

void Game::advanceMelee(int id) {
    auto &v=a[id];
    auto &s=v.swing;
    if(!s.frame)return;
    const auto &r=s.rule();
    if(v.hp<=0 || held(id) || p[id].grip()!=s.grip || ++s.frame>=r.finish) {
        s={p[id].grip()};
        return;
    }
    if(s.frame==r.strike-r.air) {
        emit(Sound::Swipe,id,v.view(),.82f);
        events.back().tone=uint8_t(s.grip);
        hear(v.pos,3.7f,id,false,Noise::Gear);
    }
    if(s.contact || s.frame<r.strike || s.frame>r.strike+2)return;
    const float reach=r.reach, pitch=v.pitch;
    const Vec ahead=front(v.yaw), across=right(v.yaw);
    const float cp=std::cos(pitch),sp=std::sin(pitch);
    const auto origin=v.view();
    const float y=v.eye(bits);
    auto ray=[&](float x,float lift) {
        const float length=reach/std::sqrt(reach*reach+x*x+lift*lift);
        return Ray{origin,origin+(ahead*(reach*cp-lift*sp)+across*x)*length,
                   y,y+(reach*sp+lift*cp)*length};
    };
    Contact c;
    // Preserve direct aim first. The fringe crosses the reticle over three
    // authority ticks, including on a low frame rate client. No magnetic lunge.
    const float arc=(1.f-float(s.frame-r.strike))*(s.grip==Grip::Fists?.19f:.54f);
    constexpr Vec offsets[]={{0,0},{.76f,0},{-.76f,0},{0,-.8f},{0,.7f},
                             {.57f,-.52f},{-.57f,-.52f},{.51f,.49f},{-.51f,.49f}};
    for(Vec d:offsets) {
        c=probe(*this,id,ray((d.x+arc)*r.spread,d.z*r.spread));
        if(c.target>=0 || c.song)break;
    }
    const bool hit=c.target>=0 || c.song;
#ifdef DC_FULL_DISTRICTS
    // A swing either hits the glass or reaches the person behind a broken
    // window. Terminate at the first solid obstruction (including the sill).
    auto impact=sweep(id,hit?Ray{origin,c.pos,y,c.y}:ray(0,0),{},bits,NoTarget);
    if(shatter(impact.trail,true)) {
        s.contact=s.frame;
        return;
    }
#endif
    ContactSound contact=ContactSound(s.grip);
    if(!hit) {
        if(!surface(ray(0,0),bits,r.spread*.6f,contact,c.pos))return;
    } else if(c.song || a[c.target].faction==2) contact=ContactSound::Horror;
    s.contact=s.frame;
    emit(Sound::Contact,id,c.pos,1.f,c.song?0:c.target+1,hit);
    events.back().tone=uint8_t(contact);
    hear(c.pos,contact==ContactSound::Metal?14.f:9.f,id,false,Noise::Gear);
    if(!hit)return;
    const float power=r.power*std::max(.55f,1-.23f*p[id].health.armLoad());
    if(c.song) {hurtChoir(id,power);return;}
    auto &other=a[c.target];
    const HeadPart part=c.zone==Zone::Head ? headContact(other,c.pos,c.y,bits) : HeadPart::Crown;
    auto impulse=FallImpulse::contact(ahead,0,.41f+.016f*power,c.zone,
                                       c.pos-other.pos,c.y-other.floor(bits));
    damage(c.target,power,id,c.zone,Impact::Standard,r.cause,part,impulse);
}
} // namespace dc
