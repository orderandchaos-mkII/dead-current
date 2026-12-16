#include "render.hpp"

namespace dc {
bool Renderer::hasBody(int index) const {
    return index >= 0 && std::any_of(fallen.begin(),fallen.end(),[&](const Fallen &f){return f.index == index;});
}

void Renderer::updateEffects(const Game &g, float dt, int id) {
    if (fxRound != g.round || fxArea != g.bits.district || g.time < fxTick) {
        fallen = {};
        marks.reset();
        fxRound=g.round;
        fxArea=g.bits.district;
    }
    fxTick=g.time;
    if (id < 0 || id >= clients || !std::isfinite(dt) || dt < 0) return;
    marks.advance(dt);
    marks.follow(g);
    const Vec listener = g.a[id].pos;
    for (auto &f : fallen) {
        if (f.index == -2) continue;
        // A reliable death can beat the world update carrying its bag. Give
        // the snapshot one second to arrive without throwing away the pose.
        // A different origin means the slot has been reused, so clear it now.
        const bool missing = f.index >= int(g.loot.size());
        const bool stale = missing ? f.frame < 0 || g.time - f.frame >= 60 :
                           f.index >= 0 && dist(g.loot[f.index].pos, f.origin) > .2f;
        if (stale || (f.index < 0 && g.time - f.frame > 600)) {
            f={};
            continue;
        }
        if (f.beast) f.beast->advance(dt,g.bits);
        else f.pose.advance(dt,g.bits);
    }
    auto start = [&](int index,const Actor &a,Vec direction,unsigned seed,int when,bool old,int actor) {
        Fallen *slot=nullptr;
        float far = old ? dist(a.pos,listener)+2 : -1;
        for (auto &f : fallen) {
            if (index >= 0 && f.index == index) {
                if (when <= f.frame || old) return;
                slot=&f;
                break;
            }
            if (f.index == -2) slot=&f;
            else if ((!slot || slot->index != -2) && dist(f.origin,listener)>far) {
                far=dist(f.origin,listener);
                slot=&f;
            }
        }
        if (!slot) return;
        auto &f=*slot;
        f={};
        f.index=index;
        f.frame=when;
        f.origin=a.pos;
        auto simulate = [&](auto &body) {
            if (old) {
                // At most one local catch-up per frame for late joins.
                for (int i=0; i<56 && !body.asleep(); ++i) body.advance(.1f,g.bits);
            } else body.advance(std::max(tick,dt),g.bits);
        };
        if (a.faction == 2) {
            f.beast=std::make_shared<HollowRagdoll>();
            f.beast->start(a,direction,seed,g.bits,old ? float(seed % 360)*tick : when*tick);
            simulate(*f.beast);
        } else {
            f.pose.start(a,direction,seed,g.bits,std::max(0,when),actor,&motions);
            simulate(f.pose);
        }
    };
    for (const Strike &s : g.effects) {
        if (s.round != g.round || !s.valid()) continue;
        if (s.kind == Fx::Fall || s.kind == Fx::Blood) {
            Vec force = s.to-s.from;
            if (force.len() > .001f) force = force * (1/force.len());
            const Actor &subject=s.kind==Fx::Fall?s.body:g.a[s.owner];
            marks.blood({s.to.x,s.h,s.to.z},force,s.kind==Fx::Fall,g.bits,s.seed,
                        subject.faction==2 ? 1+int(dc::hollow(subject)) : 0);
            if (s.kind==Fx::Fall) start(s.index,s.body,force,s.seed,s.frame,false,s.owner);
        } else {
            Vec origin = s.from;
            float height=s.y;
            if (s.owner==id) {
                // Start just below the view near plane so the ribbon reads
                // as outgoing motion without drawing over the entire scene.
                float n=std::min(.16f,dist(s.to,origin)*.2f);
                origin=origin+right(g.a[id].yaw)*n;
                height-=n*.74f;
            }
            marks.trace({origin.x,height,origin.z},{s.to.x,s.h,s.to.z},
                        {s.normal.x,s.ny,s.normal.z},s.kind==Fx::Surface,s.kind==Fx::Contact,s.seed);
        }
    }
    if (g.a[id].hp <= 0) return;
    int nearest=-1;
    float near=43.f;
    for (int i=0; i<int(g.loot.size()); ++i) {
        const auto &c=g.loot[i];
        const float d=dist(c.pos,listener);
        if ((c.outfit || i==29) && d < near && !hasBody(i)) {
            near=d;
            nearest=i;
        }
    }
    if (nearest<0) return;
    const auto &c=g.loot[nearest];
    const int kind=c.outfit ? c.outfit : 3;
    Actor a{};
    a.pos=c.pos;
    a.yaw=std::remainder(nearest*2.396f,2*pi);
    a.pose=2;
    a.faction=kind>=9 ? 2 : kind<=4 ? scavFaction : kind==5 ? 0 : 1;
    a.look=uint8_t((kind>=9 ? kind-9 : kind<=4 ? kind-1 : kind>=6 ? kind-6 : 0)<<4);
    start(nearest,a,{},unsigned(nearest+345),-1,true,-1);
}

void Renderer::drawFallen(Vec q) {
    for (const auto &f : fallen) {
        if (f.index == -2 || dist(f.origin,q)>43) continue;
        if (f.beast) f.beast->draw(*this,q);
        else f.pose.draw(*this,q);
    }
}
} // namespace dc
