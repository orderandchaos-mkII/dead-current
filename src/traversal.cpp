#include "navigation.hpp"

namespace dc {
namespace {
constexpr float radius=.36f, height=1.88f, gravity=13.f;
constexpr float reachHeight=1.58f, sample=.05f, skin=.025f;
float ease(float u) {
    u=clamp(u,0.f,1.f);
    return u*u*(3-2*u);
}
float dot(Vec a,Vec b) {return a.x*b.x+a.z*b.z;}
float top(const Block &b,WorldState bits) {return elevation(b,bits)+b.y+b.h;}

// The datum underneath a prop is the same storey the runner came from.
// Keep the stair solver in charge of flights, cheeks and half landings.
struct Level {
    float y;
    bool upstairs;
};
Level levelOf(const Actor &a,WorldState bits) {
    const float feet=a.floor(bits);
    if(!a.onCover)return {feet,a.deck>.02f};
    for(auto *b:spatial(bits).get(a.pos).solid)if(b->deck() && inside(a.pos,*b,.01f)) {
        const float y=top(*b,bits);
        if(y<feet && feet-y<1.85f)return {y,true};
    }
    return {elevation(a.pos,bits),false};
}
bool stairwell(Vec at,WorldState bits) {
#ifdef DC_FULL_DISTRICTS
    for(const auto *s:spatial(bits).get(at).stairs) {
        const auto q=s->local(at);
        if(std::abs(q.x)<s->width+radius+.06f && q.z>s->start-radius-.04f &&
           q.z<s->back+radius+.06f)return true;
    }
#endif
    return false;
}
struct Column {
    float floor=0,surface=0,ceiling=10000;
};
// Query the whole player footprint at one height. A single ray could pass
// through a window, miss an overhang or place a shoulder inside a post.
bool column(Vec at,Level level,float maxFeet,WorldState bits,Column &c) {
    if(!inDistrict(at,0,bits.district) || stairwell(at,bits))return false;
    const auto &cell=spatial(bits).get(at);
    c={};
    c.floor=elevation(at,bits);
    if(level.upstairs) {
        bool supported=false;
        for(auto *b:cell.solid)if(b->deck() && inside(at,*b,.002f)) {
            const float y=top(*b,bits);
            if(std::abs(y-level.y)<.18f) {c.floor=y;supported=true;break;}
        }
        if(!supported)return false;
    }
    c.surface=c.floor;
    for(const auto *b:cell.solid) {
        if(!inside(at,*b,radius))continue;
        if(b->bank() || b->bridgeEdge())return false;
        const float bottom=elevation(*b,bits)+b->y,cap=bottom+b->h;
        if(cap<=c.floor+.02f)continue;
        if(!b->deck() && !b->stair() && cap<=maxFeet+.002f &&
           cap-c.floor<=reachHeight+.08f && b->h<=reachHeight+.02f)
            c.surface=std::max(c.surface,cap);
        else c.ceiling=std::min(c.ceiling,bottom);
    }
    if(!level.upstairs) {
        const auto &doors=world(bits).doors;
        for(int i=0;i<int(doors.size());++i)
            if(gateContact(bits,i,doors[i],[&](const Block &b){return inside(at,b,radius);}))return false;
#ifdef DC_FULL_DISTRICTS
        if(bits.liftTravel<44) {
            const Block shutter=bits.shutter();
            if(inside(at,shutter,radius))c.ceiling=std::min(c.ceiling,elevation(shutter,bits)+shutter.y);
        }
#endif
    }
    return c.surface+height<=c.ceiling+.002f;
}

bool solidTop(Vec p,float y,WorldState bits,float tolerance) {
    for(auto *b:spatial(bits).get(p).solid)
        if(!b->deck() && !b->stair() && !b->bridgeEdge() && !b->bank() &&
           inside(p,*b,.003f) && std::abs(top(*b,bits)-y)<tolerance)return true;
    return false;
}
bool foothold(Vec p,Vec dir,float y,WorldState bits) {
    const Vec side{-dir.z,dir.x};
    // A cap has to support both boots. A fence with a wall behind it
    // must not turn into a narrow, invisible platform.
    for(float u:{-.28f,.28f})for(float v:{-.23f,.23f})
        if(!solidTop(p+dir*u+side*v,y,bits,.066f))return false;
    return solidTop(p,y,bits,.066f);
}
bool handhold(Vault &v,WorldState bits) {
    const Vec side{-v.dir.z,v.dir.x};
    // The expanded body hits well before a palm touches the actual face.
    // Scan across the lip for the leading glove, including angled slices.
    for(float lateral:{-.18f,-.08f,.025f}) {
        for(float d=.16f;d<.86f;d+=.025f) {
            const Vec at=v.origin+v.dir*(v.near+d)+side*lateral;
            for(auto *b:spatial(bits).get(at).solid) {
                if(!inside(at,*b) || b->bank() || b->bridgeEdge() || b->deck() || b->stair())continue;
                const float y=top(*b,bits);
                if(y>v.lipY+.01f || y<v.lipY-.27f)continue;
                v.hand=at;
                v.handY=y;
                return true;
            }
        }
    }
    return false;
}
bool clearStep(const Vault &v,int frame,Level level,WorldState bits,Column &c) {
    float feet;
    const Vec at=v.at(frame,feet);
    if(!column(at,level,feet,bits,c) || c.surface>feet+.012f || feet+height>c.ceiling+.002f)
        return false;
    if(v.sideVault() && frame<1+v.rise+v.cross+v.drop*.5f) {
        // The outside boot travels well beyond the walking capsule.
        // A post, door jamb or adjacent wall must leave room for that arc.
        Vault sample=v;
        sample.frame=uint8_t(frame);
        const float swing=sample.bank();
        if(swing>.19f) {
            const Vec right{-v.dir.z,v.dir.x};
            Column swept;
            const Vec foot=at+right*(.25f+.61f*swing)+v.dir*(.19f*swing);
            if(!column(foot,level,v.lipY+.16f,bits,swept) || swept.ceiling<v.lipY+.86f)return false;
        }
    }
    return true;
}
} // namespace

bool nav::crossingClear(const Actor &a,WorldState bits) {
    const float feet=a.floor(bits)+a.jump;
    if(a.faction==2)
        return a.leap && leapClear(a.pos,a.pos,feet,feet,bits,body(a));
    if(!a.onCover && !a.vault.active() && !a.jump)return !blocked(a.pos,bits);
    Column c;
    if(!column(a.pos,levelOf(a,bits),feet,bits,c))return false;
    if(a.onCover && std::abs(c.surface-feet)>skin)return false;
    return c.surface<=feet+.012f && feet+height<=c.ceiling+.002f;
}

bool Vault::valid(int area) const {
    return entry>=0 && entry<=6.8f && rise>=6 && rise<=40 && cross>=6 && cross<=42 && drop>=6 && drop<=40 &&
        frame>0 && frame<duration() && inDistrict(origin,0,area) && inDistrict(origin+dir*distance,0,area) &&
        std::abs(dir.len()-1)<.001f && near>=0 && near<2.2f && far>near && far-near<=2.1f &&
        distance>=far && distance<=far+1.92f && std::abs(startY)<512 && lipY>startY &&
        lipY-startY<=reachHeight+.01f && endY<=lipY && endY>=lipY-1.85f &&
        std::abs(handY-lipY)<.28f && dist(hand,origin+dir*near)<.94f;
}
float Vault::tuck() const {
    if(!active() || sideVault())return 0;
    return ease(float(frame)/rise)*(1-ease(float(int(frame)-rise-cross)/drop))*
           clamp(.42f+.32f*(lipY-startY),.4f,.95f);
}
float Vault::bank() const {
    if(!sideVault())return 0;
    // Lead with the outside hip. Unwind after the hand has let go.
    return ease(frame/(rise+.16f*cross))*
           (1-ease((frame-rise-.47f*cross)/(.53f*cross+.74f*drop)));
}
float Vault::contactDistance() const {
    // The centre may still be travelling while the hand reaches the lip.
    // On a late press use some of the space between the body radius and
    // the actual face, rather than spending a whole stride stationary.
    if(!sideVault())return near;
    const float room=clamp(.38f-.24f*(lipY-startY-.85f),.16f,.34f);
    return near+clamp(entry*tick*rise-near,0.f,std::min(room,(far-near)*.37f));
}
float Vault::liftAt(float u) const {
    const float h=lipY+.055f-startY;
    const float initial=clamp(3.9f*rise*tick/h,1.12f,2.f);
    return startY+h*(ease(u)+initial*u*(1-u)*(1-u));
}
float Vault::eyeHeight() const {
    // The clearance plane follows both edges of the solid. The head
    // travels on a single arc while the legs swing up to clear it.
    float floor;
    at(frame,floor);
    const float peak=rise+.38f*cross;
    // Stay low over knee-high cover so the palm can actually reach it.
    const float crest=std::max({startY+.065f,endY+.065f,lipY-.63f});
    const bool rising=frame<peak;
    const float span=rising?peak:duration()-peak;
    const float t=std::abs(frame-peak)/span;
    const float height=crest-(rising?startY:endY);
    // Match contact at the crest with zero vertical speed on both sides.
    const float slope=clamp((rising?3.5f:4.3f)*span*tick/height,1.f,2.f);
    return 1.62f+crest-floor-height*t*t*((3-slope)+(slope-2)*t);
}
float Vault::plant() const {
    if(!hands())return 0;
    const float t=float(frame)/rise;
    const float contact=clamp(.72f+.16f*near,.72f,.98f);
    if(sideVault()) {
        const float span=std::min(1.12f,far-near)*cross/(far-near);
        return ease((t-.12f)/.88f)*(1-ease((frame-rise-.30f*span)/(.46f*span)));
    }
    return ease((t-.16f)/(contact-.16f))*(1-ease((frame-rise-.13f*cross)/(.43f*cross)));
}
float Vault::reach() const {
    if(!active())return 0;
    return ease(float(frame)/(.49f*rise))*(1-ease(float(int(frame)-rise-cross)/drop));
}
Vec Vault::at(int n,float &feet) const {
    const float apex=lipY+.055f;
    // Piecewise Hermite distances share velocity at each edge. Limit
    // tangents with the two neighbouring speeds, so a short approach
    // or a blocked runout can never reverse the body through the wall.
    const float first=contactDistance();
    const float into=first/rise,across=(far-first)/cross,out=(distance-far)/drop;
    auto joint=[](float a,float b){return 2*a*b/std::max(a+b,.0001f);};
    auto travel=[](float f,float length,float a,float b) {
        return f*length+f*(1-f)*((1-f)*(a-length)-f*(b-length));
    };
    const float push=joint(into,across),release=joint(across,out);
    float d;
    if(n<=rise) {
        const float u=float(n)/rise;
        d=travel(u,first,std::min(1.65f*into,entry*tick)*rise,push*rise);
        // The clearance plane must be above the solid as soon as the
        // leading edge reaches it. The rig still takes the full stride.
        const float clearance=first>near ? std::min(1.f,d/std::max(near,.001f)) : u;
        feet=liftAt(std::max(u,clearance));
    } else if(n<=rise+cross) {
        const float u=float(n-rise)/cross;
        d=first+travel(u,far-first,push*cross,release*cross);
        feet=apex+.085f*4*u*(1-u);
    } else {
        const float u=float(n-rise-cross)/drop;
        d=far+travel(u,distance-far,release*drop,std::min(1.45f*out,.94f*entry*tick)*drop);
        feet=apex+(endY-apex)*u*u;
    }
    return origin+dir*d;
}

Vault planVault(const Actor &a,const Player &p,Vec dir,float speed,WorldState bits) {
    if(a.pose || a.onCover || a.fall.active() || a.vault.active() || a.swing.frame ||
       p.reload || p.portal.open() || !inDistrict(a.pos,0,bits.district) || stairwell(a.pos,bits))return {};
    const auto level=levelOf(a,bits);
    const float limit=level.y+reachHeight*p.health.jumpScale()*(1-.22f*p.health.armLoad());
    Vault v{};
    v.entry=clamp(speed,0.f,6.8f);
    const float approach=a.jump?.23f:.54f+v.entry*.205f;
    v.origin=a.pos; v.dir=dir; v.startY=a.floor(bits)+a.jump;
    const auto scan=[&](float d,Column &c){
        return column(a.pos+dir*d,level,limit,bits,c);
    };
    // Measure the entire cross-section. Several adjacent slices can be
    // one angled wall, a stack of bags, or a low bumper beneath a bonnet.
    Column c;
    float d=sample;
    for(;d<=approach;d+=sample) {
        if(!scan(d,c))return {};
        if(c.surface>c.floor+skin)break;
    }
    if(d>approach)return {};
    v.near=std::max(0.f,d-sample-.012f);
    const float first=d;
    const float depth=v.running()?1.92f:1.69f; // includes both radii
    v.lipY=c.surface;
    for(;d-first<depth;d+=sample) {
        if(!scan(d,c))return {};
        if(c.surface<=c.floor+skin)break;
        v.lipY=std::max(v.lipY,c.surface);
    }
    if(v.lipY<=v.startY+.055f || v.lipY>limit+.002f)return {};
    const bool climb=c.surface>c.floor+skin;
    if(climb) {
        v.far=v.distance=first+1.09f;
        const Vec dest=v.origin+dir*v.distance;
        if(!scan(v.distance,c) || std::abs(c.surface-v.lipY)>.01f ||
           !foothold(dest,dir,v.lipY,bits))return {};
        v.endY=v.lipY;
    } else {
        v.far=d+.045f;
        v.distance=v.far;
        // Brake early if there is little room beyond the far face. Never
        // reserve a landing in a doorway, down a drop or on another wall.
        const float runout=clamp(.29f+speed*.24f,.40f,1.88f);
        for(float t=v.far;t<=v.far+runout;t+=sample) {
            if(!scan(t,c) || c.surface>c.floor+skin || std::abs(c.floor-level.y)>.42f)break;
            v.distance=t;
            v.endY=c.floor;
        }
        if(v.distance-v.far<.14f || v.lipY-v.endY>1.80f || v.lipY<=v.endY)return {};
    }
    // Keep an ordinary ballistic jump where the boots naturally clear
    // both edges. A late press against the same obstacle gets a push-off.
    if(!climb && speed>1 && p.vy>0) {
        const auto airborne=[&](float d){
            const float t=d/speed;
            return v.startY+t*(p.vy-.5f*gravity*(t+tick))>v.lipY+.03f;
        };
        if(airborne(v.near) && airborne(v.far))return {};
    }
    if(!handhold(v,bits))return {};
    const float h=v.lipY-v.startY;
    const float pace=clamp(speed,2.8f,6.7f);
    const float running=clamp((speed-4.f)*.48f,0.f,1.f);
    v.rise=uint8_t(std::ceil(std::max({6.f,7+10*h-3*running,60*v.near/pace})));
    v.cross=uint8_t(std::ceil(std::max(9.f,60*(v.far-v.near)/std::max(3.55f,pace))))+(climb?5:0);
    v.drop=climb?11:uint8_t(std::ceil(std::max(9.f,60*std::sqrt(2*(v.lipY+.055f-v.endY)/gravity))));
    if(v.sideVault()) {
        // Start the last stride sooner at speed. Spend the saved time
        // running out on the far side, where there is room to land.
        const float rate=clamp(v.entry,2.62f,6.4f);
        const float drive=clamp(.7f*(rate-3.4f),0.f,1.f);
        v.rise=uint8_t(std::ceil(std::max({6.f,6.f+2.75f*h-2.8f*drive,60*v.near/rate})));
        v.cross=uint8_t(std::ceil(std::max(8.f,60*(v.far-v.contactDistance())/rate)));
        v.drop=uint8_t(std::ceil(std::max(13.f+4*(v.lipY-v.endY)-3*drive,60*(v.distance-v.far)/rate)));
    }
    // Test each fixed step, including the rise under lintels and the
    // complete descent. The same query runs again as moving doors close.
    for(int n=1;n<=v.duration();++n)if(!clearStep(v,n,level,bits,c))return {};
    return v;
}

namespace {
void setFooting(Actor &a,Vec pos,const Column &c,float feet,WorldState bits) {
    a.pos=pos;
    const bool landed=feet<=c.surface+.001f;
    a.onCover=landed && c.surface>c.floor+skin;
    const float base=a.onCover?c.surface:c.floor;
    a.deck=std::max(0.f,base-elevation(pos,bits));
    a.jump=landed?0.f:feet-base;
}
bool advanceVault(Actor &a,Player &p,Vec &vel,const Input &i,Level level,WorldState bits) {
    auto &v=a.vault;
    Column c;
    const int n=int(v.frame)+1;
    if(!clearStep(v,n,level,bits,c)) {
        // A moving gate has taken the lane. Drop vertically on the last
        // clear side, never snap through the obstruction or back to takeoff.
        v={};
        vel={}; p.vy=0;
        return false;
    }
    float feet;
    const Vec to=v.at(n,feet);
    const float before=a.floor(bits)+a.jump;
    p.vy=(feet-before)/tick;
    vel=(to-a.pos)*(1/tick);
    v.frame=uint8_t(n);
    if(n==v.duration()) {
        feet=c.surface;
        p.vy=std::max(-5.8f,p.vy);
        // Carry only earned forward momentum. Release forward to stick
        // the landing. A mantle always finishes balanced on the platform.
        const float alignment=std::max(0.f,dot(v.dir,front(i.yaw)));
        const float runout=clamp((v.distance-v.far)/.65f,0.f,1.f);
        const float carry=i.z>0?std::min(v.entry,i.sprint?6.4f:3.85f)*(v.sideVault()?.94f:.83f)*runout*alignment:0;
        vel=v.dir*carry;
        v={};
    }
    setFooting(a,to,c,feet,bits);
    return true;
}
} // namespace

void traverse(Actor &a,Player &p,const Input &i,Vec &step,Vec &vel,WorldState bits) {
    const auto level=levelOf(a,bits);
    const Vec before=a.pos;
    const float feet=a.floor(bits)+a.jump;
    if(!a.vault.active() && i.z>0 && !i.ads && p.vy>0 && !a.onCover &&
       (!a.jump || blocked(a.pos+step,bits))) {
        const Vec direction=front(a.yaw)+right(a.yaw)*float(i.x);
        const Vec dir=direction*(1/direction.len());
        const float speed=dot(vel,dir);
        if(speed>-.25f)a.vault=planVault(a,p,dir,speed,bits);
    }
    if(a.vault.active()) {
        if(advanceVault(a,p,vel,i,level,bits))return;
        step={};
    }
    if(!a.onCover && (stairwell(a.pos,bits) || stairwell(a.pos+step,bits))) {
        walkPlayer(a,step,bits);
        p.vy-=gravity*tick;
        a.jump=std::max(0.f,feet+p.vy*tick-a.floor(bits));
        if(dist(before,a.pos)<.00001f)vel={};
        return;
    }
    // Ordinary jumps keep their ballistic arc, including momentum and
    // mid-air steering. A wide top remains support until the last boot
    // clears it, at which point the runner falls from the real height.
    Column under;
    if(!column(before,level,feet+.022f,bits,under)) {
        // A snapshot can be rounded onto the wrong side of a seam.
        // Let the normal floor solver slide clear without gaining height.
        walkPlayer(a,step,bits);
        p.vy-=gravity*tick;
        a.jump=std::max(0.f,feet+p.vy*tick-a.floor(bits));
        return;
    }
    const bool walking=a.onCover && p.vy<=0;
    p.vy=(walking?0.f:p.vy)-gravity*tick;
    float next=feet+p.vy*tick;
    if(next+height>under.ceiling) {
        next=under.ceiling-height;
        p.vy=std::min(0.f,p.vy);
    }
    auto advance=[&](Vec delta) {
        if(!delta.x && !delta.z)return true;
        Column there;
        if(!column(a.pos+delta,level,std::max(feet,next)+(walking?.085f:0.f),bits,there) ||
           next+height>there.ceiling+.002f || there.floor>feet+.28f)return false;
        a.pos=a.pos+delta;
        under=there;
        return true;
    };
    if(!advance(step)) {
        if(!advance({step.x,0}))vel.x=0;
        if(!advance({0,step.z}))vel.z=0;
    }
    if(walking && std::abs(under.surface-feet)<.09f)next=under.surface;
    setFooting(a,a.pos,under,next,bits);
    if(!a.jump && p.vy>0)p.vy=0;
}

void Game::crossCover(int id) {
    auto &a=this->a[id];
    auto &b=bots[id];
    auto &c=b.crossing;
    const Vec from=a.pos;
    const bool bracing=a.vault.active();
    const bool landing=a.jump>0;
    a.pose=0;a.lean=0;a.braced=false;
    a.look&=~(listeningWalk|scavSearch);
    Player motion{};
    motion.vy=c.vertical;
    Vec step{},velocity{};
    if(!bracing) {
        const Vec delta=c.exit-from;
        step=delta*std::min(1.f,c.pace*tick/std::max(.001f,delta.len()));
    }
    traverse(a,motion,{},step,velocity,bits);
    c.vertical=motion.vy;
    const float distance=dist(from,a.pos);
    a.speed=distance/tick;
    gaitPhase(a,distance);
    if(landing && !a.jump) {
        const float weight=a.faction==scavFaction?scavs[id-firstScav].gear.weight():14.f;
        const float volume=c.pace>4.3f?1.45f:1.02f;
        emit(Sound::Step,id,a.pos,volume,weight,false,true);
        hear(a.pos,volume*12.f,id,false,Noise::Step);
        b.walk=0;
    }
    if(!a.vault.active() && !a.jump && !a.onCover) {
        c.moving=false;
        c.probe=time+31;
        b.route.last=-2;
        // Reacquire a sight line after putting the rifle back up.
        b.cd=std::max(b.cd,.17f);
    }
}
} // namespace dc
