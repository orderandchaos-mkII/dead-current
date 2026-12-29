#include "render.hpp"
#include "impact-surface.hpp"

namespace dc {
bool Renderer::hasBody(int index) const {
    return index >= 0 && std::any_of(fallen.begin(),fallen.end(),[&](const Fallen &f){return f.index == index;});
}

// A later pulse can nudge a fallen limb. This is local presentation only.
// The trace ends at the original surface or actor, and the corpse does
// not intercept the shot, produce hit confirmations or move the loot.
void Renderer::touchFallen(const Strike &s,WorldState bits) {
    if(!s.strength) return;
    float nearest=1.001f;
    int joint=-1;
    Fallen *hit=nullptr;
    const Vec d=s.to-s.from;
    const float length=std::max(1.e-6f,d.x*d.x+d.z*d.z);
    for(auto &f:fallen) {
        if(f.index==-2 || s.frame<=f.frame || s.frame<=f.lastImpact) continue;
        const Vec offset=f.origin-s.from;
        const float t=clamp((offset.x*d.x+offset.z*d.z)/length,0.f,1.f);
        if(dist(s.from+d*t,f.origin)>4.3f) continue;
        const int i=f.visitor?f.visitor->touched(s,nearest):f.beast?f.beast->touched(s,nearest):f.pose.touched(s,nearest);
        if(i>=0) { joint=i;hit=&f; }
    }
    if(!hit) return;
    auto &f=*hit;
    f.lastImpact=s.frame;
    f.rest.clear();
    const float rise=s.h-s.y+4*s.lift*(1-2*nearest);
    const Vec pos=s.from+d*nearest;
    const float scale=s.strength*(.71f/32)/std::max(.001f,std::hypot(d.len(),rise));
    Ragdoll::Point v{d.x*scale,std::min(0.f,rise*scale),d.z*scale};
    // Fade outward impulses with the distance of the torso from its
    // searchable bag. Inward contacts can still fold a limb back.
    const auto center=f.visitor?f.visitor->center():f.beast?f.beast->frame().center:f.pose.center();
    const Vec drift=Vec{center.x,center.z}-f.origin;
    if(drift.x*v.x+drift.z*v.z>0) v=v*clamp((1.69f-drift.len())*1.8f,0.f,1.f);
    if(std::abs(v.x)+std::abs(v.y)+std::abs(v.z)>.025f) {
        if(f.visitor) f.visitor->jolt(joint,v);
        else if(f.beast) f.beast->jolt(joint,v);
        else f.pose.jolt(joint,v);
    }
    marks.blood({pos.x,s.height(nearest)-elevation(pos,bits),pos.z},d,false,bits,s.seed,
                f.beast?1+f.beast->variant():f.visitor?1+int(dc::hollow(f.visitor->animal)):0);
}
void Renderer::updateEffects(const Game &g, float dt, int id) {
    if (fxRound != g.round || fxArea != g.bits.district || g.time < fxTick) {
        fallen = {};
        marks.reset();
        flinches={};
        rigs={};
        handling={};
        casings={};
        wakes={};
        fxRound=g.round;
        fxArea=g.bits.district;
    }
    fxTick=g.time;
    if (id < 0 || id >= clients || !std::isfinite(dt) || dt < 0) return;
    // The contact event gives the same visual beat to a witness and the
    // attacker. The cosmetic bend cannot displace the actor or its hit test.
    airFx.elapsed=std::min(.10f,airFx.elapsed+dt);
    weaponEffects(g,dt,id);
    for(int j=0;j<actors;++j) rigs[j].update(g.a[j],g.bits,dt);
    for(auto &f:flinches)f.elapsed+=dt;
    for(auto &w:wakes)w.elapsed+=dt;
    for(const auto &e:g.events) {
        if(e.kind==Sound::Step && !e.hit && e.floor==Waterway && dist(e.pos,g.a[id].pos)<15) {
            auto &w=*std::max_element(wakes.begin(),wakes.end(),[](auto &a,auto &b){return a.elapsed<b.elapsed;});
            w={e.pos,0,clamp(e.volume,.16f,1.55f),ground(e.pos,g.bits)==Waterway};
        }
        if(e.kind!=Sound::Contact || !e.hit || !e.mass || e.mass>actors ||
           e.who<0 || e.who>=clients || e.tone>uint8_t(ContactSound::Stock))continue;
        const int target=e.mass-1;
        const auto &victim=g.a[target];
        Vec toward=victim.pos-g.a[e.who].pos;
        const float scale=(.061f+.028f*e.tone)/std::max(toward.len(),.07f);
        auto relative=[&](Vec v){return scale*(v.x*toward.x+v.z*toward.z);};
        flinches[target]={{relative(right(victim.yaw)),relative(front(victim.yaw))},.018f};
    }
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
        if (f.visitor) {
            f.visitor->advance(dt,g.bits);
            // A closing door can wake a body and let it settle again
            // while it is outside the view frustum.
            if(!f.visitor->asleep())f.rest.clear();
        }
        else if (f.beast) f.beast->advance(dt,g.bits);
        else f.pose.advance(dt,g.bits);
    }
    auto start = [&](int index,const Actor &a,Vec direction,unsigned seed,int when,bool old,int actor,FallImpulse impulse) {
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
        if(a.named()) {
            f.visitor=std::make_shared<VisitorFall>();f.bits=g.bits;
            f.visitor->start(*this,a,direction,seed,g.bits,std::max(0,when)*tick,impulse);
            simulate(*f.visitor);
        } else if (a.faction == 2) {
            f.beast=std::make_shared<HollowRagdoll>();
            f.beast->start(a,direction,seed,g.bits,old ? float(seed % 360)*tick : when*tick,impulse);
            simulate(*f.beast);
        } else {
            f.pose.start(a,direction,seed,g.bits,std::max(0,when),actor,&motions,impulse);
            simulate(f.pose);
        }
    };
    for (const Strike &s : g.effects) {
        if (s.round != g.round || !s.valid()) continue;
        if(s.kind==Fx::Glass) {
            marks.shatter(s);
            continue;
        }
        if (s.kind == Fx::Fall || s.kind == Fx::Blood) {
            Vec force=s.impulse.active()?s.impulse.velocity():s.to-s.from;
            if (force.len() > .001f) force = force * (1/force.len());
            const Actor &subject=s.kind==Fx::Fall?s.body:g.a[s.owner];
            const Vec impact=s.to+s.impulse.offset();
            marks.blood({impact.x,s.h+subject.deck,impact.z},force,s.kind==Fx::Fall,g.bits,s.seed,
                        subject.faction==2 ? 1+int(dc::hollow(subject)) : 0);
            if (s.kind==Fx::Fall) start(s.index,s.body,force,s.seed,s.frame,false,s.owner,s.impulse);
        } else {
            touchFallen(s,g.bits);
            const auto &cue=handling[s.owner];
            StrikePaint ink;
            if(isFrame(cue.frame) && cue.age<.24f) {
                ink.pulse={cue.frame,cue.timbre,cue.muzzle};
                // Beyond the weapon pose cutoff, retain the incoming world trace.
                if(s.owner==id || dist(listener,s.from)<45)ink.owner=s.owner;
                ink.pellet=isShotgun(cue.frame) && scatterTrace(g.effects,s);
            }
            if(s.strength)ink.force=clamp(std::sqrt(s.strength/64.f),.44f,1.4f);
            if(s.kind==Fx::Surface) {
                ink.kind=impacts::Kind(impactSurface(s.to,s.h,s.ny,g.bits,s.frame));
                if(ink.kind==impacts::Kind::Water && dist(listener,s.to)<26) {
                    auto w=std::max_element(wakes.begin(),wakes.end(),[](auto &a,auto &b){return a.elapsed<b.elapsed;});
                    *w={s.to,0,ink.force,ground(s.to,g.bits)==Waterway};
                }
            } else if(s.kind==Fx::Contact) {
                const auto *plate=plateContact(g,s);
                ink.kind=!plate ? impacts::Kind::Contact : plate->kind==Sound::PlateBreak ?
                         impacts::Kind::Break : impacts::Kind::Plate;
                // The wound or plate already identifies the victim. Use a
                // short cosmetic body response, never a second hit test.
                int target=plate?plate->who:-1;
                if(!plate)for(const auto &cut:g.effects) {
                    if(cut.kind==Fx::Blood && cut.frame==s.frame && cut.round==s.round &&
                       dist(cut.from,s.from)<.67f && dist(cut.to,s.to)<.75f) {
                        target=cut.owner;
                        break;
                    }
                }
                if(target>=0 && target<actors && g.a[target].hp>0 && g.a[target].faction!=2) {
                    const auto yaw=g.a[target].yaw;
                    Vec f=s.to-s.from;
                    f=f*((plate?.089f:.122f)*ink.force/std::max(.05f,f.len()));
                    const auto local=[&](Vec axis){return f.x*axis.x+f.z*axis.z;};
                    flinches[target]={{local(right(yaw)),local(front(yaw))},.014f};
                }
            }
            marks.trace({s.from.x,s.y,s.from.z},{s.to.x,s.h,s.to.z},
                        {s.normal.x,s.ny,s.normal.z},s.kind==Fx::Surface,s.kind==Fx::Contact,s.seed,s.lift,g.bits,ink);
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
    a.deck=c.deck;
    a.yaw=std::remainder(nearest*2.396f,2*pi);
    a.pose=2;
    a.faction=kind>=9 ? 2 : kind<=4 ? scavFaction : kind==5 ? 0 : 1;
    a.look=uint8_t((kind>=9 ? kind-9 : kind<=4 ? kind-1 : kind>=6 ? kind-6 : 0)<<4);
    if(kind>=13 && kind<13+visitorCount)a.look=uint8_t(8|((kind-13)<<4));
    c.appearance.restore(a,kind-1);
    start(nearest,a,{},unsigned(nearest+345),-1,true,-1,{});
}

void Renderer::waterSteps(WorldState bits) {
    // Share the shadow batch. Fade by event age, independent of host ticks.
    for(const auto &w:wakes) {
        const float t=w.elapsed/.68f;
        if(t>=1)continue;
        const float r=.38f+w.volume*.38f, opacity=(.26f+.51f*w.volume)*(1-t);
        for(auto uv:{Vec{-1,-1},Vec{1,-1},Vec{1,1},Vec{1,1},Vec{-1,1},Vec{-1,-1}}) {
            Vec p=w.at+uv*r;
            data.push_back({{p.x,elevation(p,bits)+.023f,p.z},{.57f,.83f,1.f},
                            {uv.x,uv.z,opacity},17,{.12f+.77f*(1-(1-t)*(1-t)),float(w.flood),0}});
        }
    }
}

void Renderer::drawFallen(Vec q) {
    for (auto &f : fallen) {
        if (f.index == -2 || dist(f.origin,q)>43) continue;
        const size_t start=data.size();
        if(f.visitor) {
            // Once the articulated cage has settled, its terrain-conforming
            // mesh is immutable until a projectile moves it or LOD changes.
            bool near=dist(f.origin,q)<15;
            if(!f.rest.empty() && near==f.detailed && f.visitor->asleep())
                data.insert(data.end(),f.rest.begin(),f.rest.end());
            else {
                visitor(f.visitor->animal,f.visitor->seconds,q,f.visitor.get(),f.bits,&f.bags);
                if(f.visitor->asleep()) {
                    f.detailed=near;
                    f.rest.assign(data.begin()+start,data.end());
                } else f.rest.clear();
            }
        }
        else if (f.beast) f.beast->draw(*this,q);
        else f.pose.draw(*this,q);
        if(dist(f.origin,q)<6.f && lootFocus.depth>0)lootFocus.test(f.index,data,start,&f.bags);
    }
}
} // namespace dc
