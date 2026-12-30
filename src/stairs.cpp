#include "game.hpp"

namespace dc {
#ifdef DC_FULL_DISTRICTS
namespace {
// In the local frame of tools/studio-rs/src/stairs.rs. The foot centre
// follows the pitch line, avoiding a camera kick at every riser. The
// rendered treads and handrails are still individual ballistic solids.
constexpr float start=trial::Stair::start, turn=trial::Stair::turn,
                back=trial::Stair::back, width=trial::Stair::width;
constexpr float stepLimit=.29f;

bool support(Vec at,float previous,WorldState state,float &next,float radius) {
    if (!inDistrict(at,0,state.district)) return false;
    const auto &cell=spatial(state).get(at);
    const float ground=elevation(at,state);
    bool found=false;
    float pad=radius;
    for (const auto *s:cell.stairs) {
        const Vec p=s->local(at);
        if(!s->runs.empty()) {
            // The closed side of a stair changes at the ends of its stack.
            // A half landing is the only way to cross between adjacent runs.
            for(const auto &guard:s->guards) {
                if(guard.gate==1 && previous>s->height(0)+stepLimit)continue;
                if(guard.gate==2 && previous<s->height(s->levels-1)-stepLimit)continue;
                if(guard.contact(p,radius+.065f))return false;
            }
            const auto *r=s->surface(p,.0001f);
            if(!r)continue;
            const float f=r->fraction(p);
            for(int i=1;i<s->levels;++i) {
                const float h=s->height(i-1)*(1-f)+s->height(i)*f;
                if(std::abs(h-previous)<=stepLimit) {found=true;next=h;break;}
            }
            if(!found)return false;
            pad=radius/(std::abs(s->axis.x)+std::abs(s->axis.z));
            break;
        }
        if (std::abs(p.x)>width+radius+.06f || p.z>back+radius+.05f || p.z<start-radius-.02f) continue;
        if (p.z<start) {
            // A stair is entered via the lobby. Never step through its
            // outer cheek, or the guard at the end of the unused flight.
            if (std::abs(p.x)<=width+.06f && p.z>start-radius) {
                if (std::abs(p.x)>width-radius) return false;
                if (previous<s->height(0)+stepLimit && p.x<radius) return false;
                if (previous>s->height(s->levels-1)-stepLimit && p.x>-radius) return false;
            }
            continue;
        }
        if (p.z>back-radius || std::abs(p.x)>width-radius) return false;
        // Only change lanes on the flat landing past the end of the rail.
        if (std::abs(p.x)<radius+.065f && p.z<turn+radius-.04f) return false;
        float f=clamp((p.z-start)/(turn-start),0.f,1.f);
        f=p.x>=0 ? f*.5f : 1.f-f*.5f;
        for (int i=1;i<s->levels;++i) {
            const float y=s->height(i-1)*(1-f)+s->height(i)*f;
            if (std::abs(y-previous)<=stepLimit) {
                next=y;
                found=true;
                break;
            }
        }
        if (!found) return false;
        // The rail and cheeks already enforce a full radius in the local
        // frame. Project that clearance onto the world-axis wall slices.
        pad=radius/(std::abs(s->axis.x)+std::abs(s->axis.z));
        break;
    }
    if (!found) {
        if (std::abs(previous-ground)<stepLimit) next=ground;
        else {
            // Stay on this floor even above an open shop or a stepped roof.
            // Never snap a player back to terrain across a missing slab.
            for (const auto *b:cell.solid) if (b->deck() && inside(at,*b,.002f)) {
                const float h=elevation(*b,state)+b->y+b->h;
                if (std::abs(h-previous)<stepLimit) {next=h;found=true;break;}
            }
            if (!found) return false;
        }
    }
    // Collision slices conserve volume on a diagonal, but the player's
    // squared footprint would snag a corner before reaching the first step.
    // Use the frame above for the entire well, including its cheeks.
    for (auto *b:cell.solid) {
        if (!b->stair() && !b->deck()) {
            if (!inside(at,*b,pad)) continue;
            const float bottom=elevation(*b,state)+b->y;
            if (bottom+ b->h>next+.02f && bottom<next+1.88f) return false;
        }
    }
    if (next-ground<1.88f) {
        if (state.liftTravel<44 && state.shutter().y<1.88f && inside(at,state.shutter(),radius)) return false;
        const auto &doors=world(state).barriers();
        for(int i=0;i<int(doors.size());++i)
            if(gateContact(state,i,doors[i],[&](const Block &b){return inside(at,b,radius);})) return false;
    }
    return true;
}
}

bool standingRoom(Vec at,float deck,WorldState bits) {
    if(!deck)return !blocked(at,bits);
    float height=elevation(at,bits)+deck,next;
    return support(at,height,bits,next,.36f) && std::abs(height-next)<.04f;
}

void walkPlayer(Actor &a,Vec &step,WorldState bits) {
    const auto &cell=spatial(bits).get(a.pos);
    if(!a.deck && cell.stairs.empty()) {move(a.pos,step,bits);return;}
    // Match the normal grade response, including with impaired movement.
    // Project sliding onto the stair axes even in rotated buildings.
    Vec axis{0,1};
    for(const auto *s:cell.stairs) {
        const auto p=s->local(a.pos);
        if(!s->runs.empty()) {
            if(!s->surface(p,.46f))continue;
            axis=s->axis;
            if(const auto *run=s->surface(p);run && run->hi>run->lo && !a.jump) {
                const Vec n=run->direction();
                axis=s->side()*n.x+s->axis*n.z;
                const float along=step.x*axis.x+step.z*axis.z;
                const float grade=s->storey*(run->hi-run->lo)/dist(run->a,run->b);
                const float scale=1.f/(std::sqrt(1.f+grade*grade)+(along>0?.39f*grade:0));
                step=step+axis*(along*(scale-1));
            }
            break;
        }
        if (std::abs(p.x)>width+.36f || p.z<start-.41f || p.z>back+.36f)continue;
        axis=s->axis;
        if (p.z>=start && p.z<turn && a.jump==0) {
            const float along=step.x*axis.x+step.z*axis.z;
            const float grade=s->storey*.5f/(turn-start);
            const bool climbing=(p.x>=0)==(along>0);
            const float scale=1.f/(std::sqrt(1.f+grade*grade)+(climbing?.39f*grade:0));
            step=step+axis*(along*(scale-1));
        }
        break;
    }
    auto advance=[&](Vec delta) {
        if(delta.x==0 && delta.z==0)return true;
        const Vec to=a.pos+delta;
        float h=0;
        if(!support(to,a.floor(bits),bits,h,.36f))return false;
        a.pos=to;
        a.deck=std::max(0.f,h-elevation(to,bits));
        return true;
    };
    if(advance(step)) return;
    // Exported stair axes are rounded. Remove the entire forward component
    // so the lateral slide cannot clip the rail at the landing.
    const float axis2=axis.x*axis.x+axis.z*axis.z;
    const Vec forward=axis*((axis.x*step.x+axis.z*step.z)/std::max(axis2,.0001f));
    advance(step-forward);
    advance(forward);
}

bool leanClear(const Actor &a,Vec to,WorldState bits) {
    if(!a.deck && spatial(bits).get(to).stairs.empty())return !blocked(to,bits,.12f);
    float height;
    if(!support(to,a.floor(bits),bits,height,.12f))return false;
    return Ray{a.pos,to,a.eye(bits),a.eye(bits)}.loss(bits)==0;
}
#endif

// Lights, lures and traps use the same landings as people. Retain the
// supporting floor over a shop, including when the end of a throw meets
// an outside wall. There is no straight drop into a room below.
Beacon Game::placeBeacon(int id,Item kind,int steps,int life) const {
    const auto &actor=a[id];
    Beacon s{actor.pos,time+life,kind,actor.deck};
    const Vec direction=front(actor.yaw);
    for (int j=1;j<=steps;++j) {
        const Vec at=actor.pos+direction*(j*.2f);
#ifdef DC_FULL_DISTRICTS
        if (s.deck || !spatial(bits).get(s.pos).stairs.empty()) {
            float next;
            if (!support(at,s.floor(bits),bits,next,.12f))break;
            s.deck=std::max(0.f,next-elevation(at,bits));
        } else
#endif
        if (blocked(at,bits,.08f))break;
        s.pos=at;
    }
#ifdef DC_FULL_DISTRICTS
    // The camera follows a smooth pitch. A small object needs the actual
    // top of the tread underneath it, including at a half landing.
    if (s.deck) {
        const float base=s.floor(bits);
        float top=base;
        for (auto *b:spatial(bits).get(s.pos).solid) {
            if(!b->stair() || !inside(s.pos,*b,.001f))continue;
            float h=elevation(*b,bits)+b->y+b->h;
            if(h<=base+stepLimit)top=std::max(top,h);
        }
        s.deck+=top-base;
    }
#endif
    return s;
}
} // namespace dc
