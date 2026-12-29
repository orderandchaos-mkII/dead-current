#include "navigation.hpp"
#include "visitor-pose.hpp"
#include "rooms.hpp"
#include "puddles.hpp"
#include "district-fog.hpp"

namespace dc {
namespace {
using V=Visitor;
// Generation and perception have always used the position on the original
// duty sheet. Inserting a particle slot must not shift the Moth's dive by a tick.
constexpr int visitorPhase(int id) {return patrolStart+(id-firstVisitor);}
struct Haunt {V kind;Vec at;};
// Each district has two independently shuffled beats. A creature has a
// territory and evidence that wakes it. Passing through isn't an aggro roll.
constexpr Haunt beats[2][2][4]{
    {{{V::Porter,{-5,-57}}, {V::Listener,{61,0}}, {V::Collector,{-5,32}}, {V::Hart,{-50,-25}}},
     {{V::Kiln,{2,3}}, {V::Negative,{-42,14}}, {V::Bell,{-47,-43}}, {V::Moth,{37,-25}}}},
    {{{V::Listener,{42,51}}, {V::Hart,{-51,-36}}, {V::Porter,{40,15}}, {V::Collector,{54,56}}},
     {{V::Bell,{-4,48}}, {V::Moth,{15,-12}}, {V::Negative,{-44,26}}, {V::Kiln,{21,-55}}}}
};
float angle(Vec d){return std::atan2(d.x,-d.z);}
float along(Vec a,Vec b){return a.x*b.x+a.z*b.z;}
float face(const Actor &v,Vec p) {return along(front(v.yaw),p-v.pos)/std::max(.001f,dist(v.pos,p));}
bool person(const Game &g,int n) {
    return n>=0 && n<actors && g.a[n].hp>0 && g.a[n].faction!=2 && !g.held(n);
}
bool exposed(const Game &g,const Actor &v,const Actor &q) {
    const float eye=v.visitor()==V::Moth?v.eye(g.bits):v.floor(g.bits)+1.53f;
    return fog::sight(g.bits,g.time,v.pos,q.view(),eye,q.eye(g.bits))>0 &&
           !g.smoke({v.view(),q.view(),v.eye(g.bits),q.eye(g.bits)}) && !Ray{v.pos,q.view(),eye,q.eye(g.bits)}.loss(g.bits);
}
float turn(Actor &v,Vec point,float rate) {
    if(dist(point,v.pos)<.02f)return 0;
    float diff=std::remainder(angle(point-v.pos)-v.yaw,2*pi);
    float arc=clamp(diff,-rate,rate);
    v.yaw=std::remainder(v.yaw+arc,2*pi);
    if(v.visitor()==V::Kiln) {
        // The blind skull leads with the nose, then rolls back over
        // the shoulders. Ease the load off when the bearing settles.
        float load=clamp(arc*1140,-110.f,110.f);
        v.glance+=int8_t(clamp(load-v.glance,-23.f,23.f));
    } else v.glance=int8_t(clamp(diff*84,-110.f,110.f));
    return arc;
}
void oxStride(Game &g,int id,float travel,float arc,bool seeking) {
    auto &v=g.a[id];
    auto &gait=g.bots[id].gait;
    const auto &f=profile(V::Kiln);
    if(travel!=0 && !v.focusHeight)v.focusHeight=1;
    // A step can be driven entirely by a change of heading. Take
    // the longer arc so a corner never counts the same foot twice.
    float span=std::max(std::abs(travel)/f.stride,std::abs(arc)/2.12f);
    if(span<.0001f)return;
    float prev=gait;
    gait+=travel<0?-span:span;
    v.stride=uint8_t(int(std::floor(64*gait))&63);
    VisitorPose p(f.folio,g.time*tick);
    p.sample(v);
    for(bool fore:{true,false}) {
        float off=p.kilnOffset(fore);
        int beat=int(std::floor(2*(gait+off)));
        const int prior=int(std::floor(2*(prev+off)));
        if(beat==prior)continue;
        if(travel<0)beat=prior;
        auto foot=p.kilnStep((beat&1)?-1.f:1.f,fore).sole;
        float gain=travel!=0?(seeking?.784f:.558f):.462f;
        g.visitorSound(id,Call::Foot,gain*(fore?1:.746f));
        auto &e=g.events.back();
        e.mass=fore?0:1;
        e.pos=v.pos+front(v.yaw)*foot.z-right(v.yaw)*foot.x;
    }
    gait-=std::floor(gait);
}
int mindSpan(V kind) {return kind==V::Operator?480:kind==V::Kiln?380:251;}
bool responds(V k,const Actor &q,Vec here,float d,bool night,bool bright) {
    const bool noisy=q.speed>3.73f;
    const bool striding=mapSize::full && !q.pose && q.speed>1.75f;
    if (d<1.24f && k!=V::Porter && k!=V::Collector)return true;
    switch(k) {
        case V::Operator:return face(q,here)>.57f || d<4.f;
        case V::Hart:return noisy || (d<(mapSize::full?12.f:4.5f) && !q.pose);
        case V::Listener:return false; // follows the arrival of real sounds
        case V::Porter:return (q.look&scavSearch && q.faction==scavFaction) || (striding && d<9.f);
        case V::Moth:return !night || bright || d<4.5f || (striding && d<8.5f);
        case V::Collector:return (noisy && d<(mapSize::full?16.f:10.f)) || (striding && d<9.f);
        case V::Bell:return d<(mapSize::full?11.f:5.3f) && (!q.pose || q.speed>1.9f);
        case V::Negative:return bright || (striding && d<9.5f);
        case V::Kiln:return q.wound!=Bleed::None || (noisy && d<(mapSize::full?12.f:4.f)) || (striding && d<8.f);
        default:return false;
    }
}
bool shortAttack(V kind,float d) {
    if(kind==V::Porter)return d<=threat::porter::reach;
    return d<2.76f && kind!=V::Bell && kind!=V::Kiln && kind!=V::Moth;
}
void begin(Game &g,int id,Gesture state,int duration) {
    auto &v=g.a[id];
    // A noise still updates the destination. Defer the gesture so it
    // cannot overwrite an airborne pose between two simulation steps.
    if(v.leap)return;
    auto &e=g.encounter[id-firstVisitor];
    e.phase=g.time;
    e.until=g.time+duration;
    v.animate(state,0);
    if(v.visitor()==V::Kiln) {
        if(state==Gesture::Strike || state==Gesture::Land)v.focusHeight=-1;
        else if(v.focusHeight<0)v.focusHeight=0;
    }
    v.look&=0xf8;
    if(e.close)v.look|=1;
    if(e.cooled)v.look|=2;
    if(e.obstructed)v.look|=4;
    v.speed=0;
}
#include "moth-hunt.inc"
void alert(Game &g,int id,int who,Vec point) {
    auto &v=g.a[id];
    auto &e=g.encounter[id-firstVisitor];
    auto &b=g.bots[id];
    const V k=v.visitor();
    bool fresh=e.attention<=g.time;
    b.goal=point;
    b.suspect=e.quarry=who;
    if (k==V::Listener) b.heard=g.time;
    b.alert=true;
    e.attention=g.time+mindSpan(k);
    if(who>=0 && (who<clients || g.a[who].faction==scavFaction))
        b.pursuitUntil=e.attention;
    if(!fresh)return;
    if(k==V::Moth)e.baskUntil=0;
    e.close=e.cooled=e.obstructed=false;
    begin(g,id,Gesture::Challenge,k==V::Collector?70:k==V::Operator?45:22);
    g.visitorSound(id,Call::Alert);
    e.nextCall=g.time+158;
    if(k==V::Hart) {
        // The antlers repeat a location. Hollows investigate the cry.
        for(int j=clients;j<firstVisitor;++j)
            if(g.a[j].hp>0 && g.a[j].faction==2 && g.bots[j].target<0 &&
               dist(v.pos,g.a[j].pos)<32)g.respond(j,point,292);
    }
}
} // namespace

Vec Game::mothRoost(Vec territory,unsigned seed) const {
    const int lamp=perch(*this,territory);
    if(lamp<0)return territory;
    const auto &light=world(bits).lamps[lamp];
    Vec at;
    if(lampArc(*this,light,nullptr,at,float(seed%64)*pi/32))return at;
    return territory;
}
void Game::placeVisitors() {
    encounter={};
    unsigned usedMask=0;
    for(int i=0;i<residents;++i) {
        unsigned pick=raidSeed^(unsigned(i+1)*0x91cd2f3bu);
        pick^=pick>>15;pick*=0x7feb352du;pick^=pick>>16;
        V kind=V::None;
        Vec spot{};
#ifdef DC_FULL_DISTRICTS
        // One resident per belt. Keep the three species distinct even
        // when the preferred yard is occupied or too tight for this build.
        const auto &at=trial::layout(bits.district).visits;
        if (i<2) {
            kind=beats[bits.district==1?1:0][i][pick&3].kind;
        } else {
            static constexpr V pool[]={V::Listener,V::Hart,V::Porter,V::Bell,V::Moth,V::Collector,V::Negative,V::Kiln};
            for (int t=0;t<8;++t) {
                V cand=pool[(pick+unsigned(t))&7];
                if (!(usedMask&(1u<<int(cand)))) {kind=cand;break;}
            }
        }
        bool placed=false;
        const int yards=int(at.size())/residents;
        for(int alt=0;alt<yards && !placed;++alt) {
            const int territory=i*yards+(int(pick%yards)+alt)%yards;
            spot=at[territory];
            if(kind==V::Moth)spot=mothRoost(spot,pick+alt);
            placed=placeVisitor(firstVisitor+i,kind,spot);
            if(placed)encounter[i].territory=int8_t(territory);
        }
        if (placed) usedMask|=1u<<int(kind);
#else
        auto post=beats[bits.district][i][pick&3];
        kind=post.kind; spot=post.at;
        // Several starting routes end in the same building. If a rival
        // is already there, choose a second haunt on the same road.
        if(!placeVisitor(firstVisitor+i,kind,spot)) {
            Vec second=kind==V::Listener?Vec{34,28}:kind==V::Kiln?Vec{21,-27}:
                       kind==V::Collector?Vec{57,27}:Vec{0,0};
            placeVisitor(firstVisitor+i,kind,second);
        }
        (void)usedMask;
#endif
    }
}
bool Game::placeVisitor(int slot,V kind,Vec home,int caller,bool screened) {
    if(slot<firstVisitor || slot>=firstScav || unsigned(kind)>=visitorCount ||
       a[slot].hp>0 || (caller!=-1 && !person(*this,caller)))return false;
    const auto &f=profile(kind);
    const float initial=pi*float((raidSeed+visitorPhase(slot)*177u)%250)/125;
    for(int i=0;i<216;++i) {
        float radius=caller>=0 ? (i<141?5.5f+(i%13)*.5f:3.57f+(i%9)*.22f) : std::min(13.f,.063f*i);
        Vec point=home+front(initial+i*2.399963f)*radius;
        if(caller<0 && i<155 && acoustic::roomAt(home,bits)!=acoustic::roomAt(point,bits))continue;
        if(!nav::roamingStart(point,bits,nav::body(kind)))continue;
        bool hidden=true;
        for(auto start:world(bits).spawns)
            if(dist(start,point)<(caller<0?25.5f:10.f))hidden=false;
        for(int j=0;j<actors && hidden;++j) {
            if(a[j].hp<=0)continue;
            float d=dist(a[j].pos,point);
            if(d<(caller<0 && j>=firstScav?24.1f:j<clients?(i<141?4.5f:3.18f):2.73f))hidden=false;
            // A call can place it around a corner, never on another
            // raider's screen, and never in a sealed adjoining room.
            if(caller>=0 && j<clients && d<40 && face(a[j],point)>-.12f &&
               clear(a[j].pos,point,bits))hidden=false;
        }
        if(!hidden)continue;
        if (screened) {
            // Candidate offsets can move the final body around a corner.
            // Re-check the actual spawn, including the tall silhouette.
            for (int j=0;j<clients && hidden;++j) {
                if (a[j].hp<=0)continue;
                if (dist(point,a[j].pos)<55 ||
                    !Ray{a[j].view(),point,a[j].eye(bits),elevation(point,bits)+f.height}.loss(bits,true))
                    hidden=false;
            }
            if (!hidden || !unseenEntry(point)) continue;
        }
        if(caller>=0) {
            vector<Vec> path;
            if(!nav::approach(point,a[caller].pos,bits,nav::body(kind),path) ||
               path.empty() || dist(path.front(),a[caller].pos)>2.5f ||
               !clear(path.front(),a[caller].pos,bits))continue;
            float d=0;Vec p=point;
            for(auto it=path.rbegin();it!=path.rend();++it){d+=dist(p,*it);p=*it;}
            if(d>18)continue;
        }
        auto &v=a[slot]; v={};
        v.faction=2;
        v.look=uint8_t((int(kind)<<4)|8);
        v.pos=point;v.hp=255;v.yaw=initial;
        auto &b=bots[slot];b={};
        variations[slot]={};
        chatter[slot]={};
        b.home=b.goal=point;
        auto &e=encounter[slot-firstVisitor];e={};
        e.start=point;
        e.nextCall=time+36+visitorPhase(slot)%9*11;
        if(caller>=0) {
            v.yaw=angle(home-point);
            alert(*this,slot,caller,home);
        }
        return true;
    }
    return false;
}
bool Game::snareBag(int id,int k) {
    const auto &sites=world(bits).sites;
    if(bags.active() || !person(*this,id) || (id>=clients && a[id].faction!=scavFaction) ||
       unsigned(k)>=sites.size() || k>127 || !sites[k].luggage() || !reachable(id,k))return false;
    auto &box=loot[k];
    if(box.searched || box.type || box.deposited.any() || box.uncovered.any())return false;
    constexpr int slot=BagWake::slot;
    if(!BagWake::triggers(raidSeed,bits.district,k) || a[slot].hp>0)return false;
    for(auto &j:jobs)if(j.district==bits.district && j.site==k)return false;
    int living=0;
    for(auto &q:a) {
        if(q.visitor()==V::Porter)return false;
        living+=q.hp>0;
    }
    if(loot.size()+living+carriedBags>=lootCeiling())return false;
    // The parcel is the leading edge of the load. Keep the feet a step
    // behind it, turning away from shelving when the obvious spot is blocked.
    const auto &site=sites[k];
    const Vec at=site.display(),towards=a[id].pos-at;
    const int roomId=acoustic::roomAt(box.pos,bits);
    const float bearing=towards.len()>.01f?angle(towards):a[id].yaw+pi;
    constexpr float radius=nav::body(V::Porter).radius;
    constexpr float reach[]={.72f,1.02f,.36f,1.22f,1.68f,1.92f,2.15f,2.39f,2.60f,2.79f,2.96f,3.12f};
    for(int i=0;i<int(std::size(reach))*32;++i) {
        const int n=i%32;
        float off=((n+1)/2)*(n%2?1:-1)*(pi/16);
        Vec point=at-front(bearing+off)*reach[i/32];
        if(!nav::fits(point,bits,nav::body(V::Porter)) || acoustic::roomAt(point,bits)!=roomId ||
           std::abs(elevation(point,bits)-elevation(box.pos,bits))>.14f ||
           std::abs(elevation(point,bits)-site.sy)>1.35f ||
           !clear(point,at,bits) || !clear(point,a[id].pos,bits))continue;
        bool free=true;
        for(auto &q:a)if(q.hp>0 && dist(q.pos,point)<radius+.37f){free=false;break;}
        if(!free)continue;
        // Replace the container atomically, before any stock can be seen,
        // deposited or transferred. Its physical mesh stays in the scene.
        bait=std::move(box);
        box={site}; box.searched=true;
        bags={uint8_t(k),uint8_t(id),time,
              int8_t(std::round((point.x-at.x)/BagWake::unit)),int8_t(std::round((point.z-at.z)/BagWake::unit))};
        auto &v=a[slot];v={};
        v.faction=2;v.hp=255;v.pos=point;v.yaw=angle(a[id].pos-point);
        v.look=uint8_t((int(V::Porter)<<4)|8);
        v.focusHeight=-1;v.glance=int8_t(k);
        v.animate(Gesture::Forage,0);
        auto &b=bots[slot];b={};b.home=point;b.goal=a[id].pos;
        auto &e=encounter[slot-firstVisitor];e={};
        e.start=point;e.quarry=id;e.mark=b.goal;
        emit(Sound::BagBreak,slot,at,1);
        warnPatrol(slot,at,Sound::Visitor,1);
        hear(at,26,slot);
        return true;
    }
    return false;
}
int Game::luggageBody(int box) const {
    if(box<0 || box>=int(loot.size()))return -1;
    const auto &c=loot[box];
    int last=c.parcel()?box+carriedBags-c.pouch:box;
    if(last<carriedBags || last>=int(loot.size()) || loot[last].outfit!=porterRemains)return -1;
    for(int i=0;i<carriedBags;i++) {
        const auto &piece=loot[last-carriedBags+i];
        if(!piece.parcel() || piece.pouch!=i || dist(piece.pos,loot[last].pos)>.01f)return -1;
    }
    return last;
}
void Game::dropLuggage(int id) {
    const auto &sites=world(bits).sites;
    // Stable order shared with the parcel mounts and replicated drop group.
    // The surprising bag returns its original inventory, including fitted kits.
    constexpr Pool load[]{Pool::Duffel,Pool::Suitcase,Pool::Field,Pool::Field};
    const Pool original=id==BagWake::slot && bags.active()?sites[bags.site].pool:Pool::Search;
    for(int i=0;i<carriedBags;i++) {
        Loot box{};
        if(i<3 && load[i]==original) {
            box=std::move(bait);
            bait={};
        } else {
            const auto it=std::find_if(sites.begin(),sites.end(),[&](const Site &s){return s.pool==load[i];});
            if(it!=sites.end())stockContainer(box,raidSeed^((i+1)*0x98641b39u),bits,int(it-sites.begin()),conditions.surge);
            // One prize in each acquired bag. Both field packs have
            // distinct owners, a field medic and a watch marksman.
            if(i==0)++box.bag[NightGlass];
            if(i==1)++box.bag[Carapace];
            if(i==2){++box.bag[Antiserum];++box.bag[Trauma];}
            if(i==3) {
                box.bag={};
                ++box.bag[Vesper];
                Kit weapon{Vesper};
                weapon.parts[items[Prism].slot]=Prism;
                box.packs={};
                box.packs.setKit(Pockets::storeKey(Vesper),weapon);
                box.bag[rareAmmo(Vesper)]+=stockLot(rareAmmo(Vesper));
                ++box.bag[FogCapsule];
            }
        }
        if(!box.bag.slots())++box.bag[Amber];
        box.type=3;box.pouch=uint8_t(i);box.pos=a[id].pos;
        box.bag.arrange();
        loot.push_back(std::move(box));
    }
}
void Game::tuneIn(int id,int take,Vec phone) {
    // One visitor per raid on the test circuit. Hearing a few syllables
    // and replacing the receiver is still a way out.
    const int slot=operatorSlot;
    const auto living=std::count_if(a.begin(),a.end(),[](const Actor &v){return v.hp>0;});
    if(a[slot].named() || !person(*this,id) || loot.size()+living>=lootCeiling())return;
    switch(take) {
    case handset::Testtone:case handset::Test:case handset::Static:case handset::Future:
    case handset::Extension:case handset::Dead:case handset::Height:case handset::Crossed:
        placeVisitor(slot,V::Operator,phone,id);
        break;
    default:break;
    }
}
void Game::visitorSound(int id,Call what,float gain) {
    const auto &v=a[id];
    emit(Sound::Visitor,id,v.pos,gain);
    auto &s=events.back();
    s.tone=uint8_t(v.visitor());
    s.take=uint8_t(what);
    if(what==Call::Wind)s.mass=uint8_t(encounter[id-firstVisitor].until-time);
    // Outside a wind-up the Ox reuses the duration byte for the sound
    // variant. A vent must still sound like one to a remote listener.
    if(v.visitor()==V::Kiln && ((what==Call::Strike && v.action()==Gesture::Land) ||
        (what==Call::Land && (v.look&2))))s.mass=1;
    if(what==Call::Alert || what==Call::Wind || what==Call::Strike)
        warnPatrol(id,v.pos,Sound::Visitor,gain);
}
void Game::provoke(int id,int who,Vec point) {
    if(id<firstVisitor || id>=firstScav || !a[id].named() || a[id].emerging() || !person(*this,who))return;
    auto &b=bots[id];
    if(a[who].faction==1)b.clashUntil=time+280;
    b.attacker=who;
    b.hitAt=time;
    const auto action=a[id].action();
    if (action==Gesture::Coil || action==Gesture::Strike)return;
    // A hit can wake the creature. A current quarry remains eligible for
    // the same threat comparison as the attacker at its next visual scan.
    if (b.target<0 || !person(*this,b.target))alert(*this,id,who,point);
}
void Game::disturb(int id,int who,Vec point,float reach,bool lure,Noise type) {
    if(id<firstVisitor || id>=firstScav || a[id].emerging())return;
    auto &e=encounter[id-firstVisitor];
    auto &b=bots[id];auto &v=a[id];
    if(lure) {
        if(v.action()==Gesture::Strike || (person(*this,b.target) && dist(v.pos,a[b.target].pos)<2.6f))return;
        e.quarry=b.target=b.suspect=-1;
        e.attention=b.pursuitUntil=b.release=0;
        b.alert=false;b.distracted=time+170;
        b.goal=point;
        begin(*this,id,Gesture::Listen,15);
        visitorSound(id,Call::Search,.68f);
        return;
    }
    if(!person(*this,who) || b.distracted>time || (b.target>=0 && who!=b.target))return;
    const V kind=v.visitor();
    bool wake=false;
    switch(kind) {
    case V::Listener:
        wake=type==Noise::Speech || reach>=20 || (time-e.heard<=112 && e.noise==who && time-e.heard>=6);
        if(time-e.heard>=6){e.heard=time;e.noise=who;}
        if(!wake && time>=e.attention) {
            b.goal=point;b.searchUntil=time+148;
            if(time>=e.nextCall-85){visitorSound(id,Call::Search,.83f);e.nextCall=time+160;}
        }
        break;
    case V::Hart:wake=reach>=15;break;
    case V::Bell:wake=type==Noise::Step && ground(point,bits)==Timber && reach>=8;break;
    case V::Kiln:wake=reach>=19;break;
    case V::Collector:wake=reach>19;if(wake)e.gunshot=time;break;
    case V::Operator:wake=reach>8;break;
    default:break;
    }
    if(wake)alert(*this,id,who,point);
}
bool Game::outage(Vec point) const {
    for(int i=firstVisitor;i<firstScav;++i) {
        const auto &v=a[i];
        if(v.hp<=0 || v.visitor()!=V::Moth || dist(v.pos,point)>threat::blackout)continue;
        if(v.action()==Gesture::Strike || v.action()==Gesture::Land)return true;
    }
    return false;
}

namespace {
void push(Game &g,int who,Vec direction,float travel) {
    auto &q=g.a[who];
    if(q.vault.active() || q.leap || q.fall.active())return;
    // Sweep in small steps with the same feet and closed doors as walking.
    for(float left=travel;left>0;left-=.12f) {
        const Vec to=q.pos+direction*std::min(left,.12f);
        if(blocked(to,g.bits))break;
        q.pos=to;
    }
}
void contact(Game &g,int id,int victim,float points,Harm type,Zone zone=Zone::Chest) {
    auto &e=g.encounter[id-firstVisitor];
    const auto &v=g.a[id],&q=g.a[victim];
    if(e.struck.test(victim) || (q.deck && Ray{v.pos,q.view(),v.eye(g.bits),q.eye(g.bits)}.loss(g.bits,true)))return;
    e.struck.set(victim);
    const Vec force=front(g.a[id].yaw);
    auto impulse=FallImpulse::contact(force,.04f,1.2f,zone,force*-.13f,.97f);
    g.damage(victim,points,id,zone,Impact::Standard,type,HeadPart::Crown,impulse);
    if(person(g,victim) && victim<clients)
        g.p[victim].stam=std::max(0.f,g.p[victim].stam-points*.51f);
}
bool rayFree(const Game &g,Vec a,Vec b) {
    return visitorPath(a,b,g.bits);
}
// The same sampled forearm used for the drawing and shot volumes sweeps
// a capsule through two adjacent simulation ticks. Separate the contacts
// so the return stroke can hit a raider who stayed inside the arc.
void sweepArm(Game &g,int id,int beat,float sign,Vec previous) {
    auto &v=g.a[id]; auto &e=g.encounter[id-firstVisitor];
    Vec face=front(v.yaw),left=right(v.yaw)*-1;
    auto points=[&](int t,Vec root) {
        Actor a=v;
        a.focusHeight=int8_t(t);
        VisitorPose pose(profile(V::Porter).folio,(g.time+t-beat)*tick);
        pose.sample(a);
        auto chain=pose.porterArm(pose.porterJoints().load,sign);
        auto location=[&](V3 p){
            p=pose.posture(p);
            Vec at=root+left*p.x+face*p.z;
            return V3{at.x,elevation(root,g.bits)+p.y,at.z};
        };
        V3 fist=chain.end+V3::unit(chain.end-chain.bend)*.164f;
        return std::array<V3,2>{location(chain.bend),location(fist)};
    };
    const auto from=points(beat-1,previous),to=points(beat,v.pos);
    for(int j=0;j<actors;++j) {
        if(!person(g,j) || e.struck[j] || dist(g.a[j].pos,v.pos)>2.95f)continue;
        auto &q=g.a[j];
        const float low=q.floor(g.bits)+q.jump,high=low+q.eye()-q.jump+.162f;
        auto touches=[&](V3 a,V3 b) {
            float dx=b.x-a.x,dz=b.z-a.z;
            float at=clamp((dx*(q.pos.x-a.x)+dz*(q.pos.z-a.z))/std::max(.00001f,dx*dx+dz*dz),0.f,1.f);
            V3 c=a+(b-a)*at;
            return c.y>low-.132f && c.y<high+.132f && dist(q.pos,{c.x,c.z})<.426f;
        };
        if(!touches(to[0],to[1]) && !touches(from[1],to[1]) && !touches(from[0],to[1]))continue;
        if(!rayFree(g,v.pos,q.pos))continue;
        contact(g,id,j,sign>0?32:38,Harm::Lash,sign>0?Zone::RightArm:Zone::Chest);
        if(person(g,j))push(g,j,left*(-sign*.92f)+face*.39f,.283f);
    }
}
void porterAttack(Game &g,int id,int age) {
    using namespace threat::porter;
    auto &e=g.encounter[id-firstVisitor];
    auto &v=g.a[id];
    const int t=beat(age,e.close);
    v.focusHeight=int8_t(age);
    const Vec line=front(v.yaw),previous=v.pos;
    const float travel=dist(e.start,e.end);
    // Advance off the back foot with each turn. The jump has a fixed
    // destination, a flat horizontal speed and a parabolic vertical arc.
    const float drive=e.close?std::min(.893f,travel):0;
    const float steps=.51f*Haunting::curve((t-4)/14.f)+.49f*Haunting::curve((t-cross-4)/14.f);
    const Vec to=e.start+line*(drive*steps+(travel-drive)*flight(t));
    if(!e.obstructed && dist(to,v.pos)>.0001f) {
        if(!nav::horrorWalk(v.pos,to,g.bits,nav::body(v).lifted(std::max(rise(t),v.jump)))) {
            e.obstructed=true;
            v.look|=4;
        } else {
            v.speed=std::min(12.6f,dist(v.pos,to)/tick);
            v.pos=to;
        }
    }
    v.jump=nav::safeRise(v,rise(t),g.bits);
    if(e.close && t<launch) {
        if(t==cross) { e.struck.reset(); g.visitorSound(id,Call::Strike,1.06f); }
        if(t==4 || t==cross+4)g.emit(Sound::BagSweep,id,v.pos,.92f);
        if(t>=4 && t<=21)sweepArm(g,id,t,1.f,previous);
        if(t>=cross+4 && t<=cross+21)sweepArm(g,id,t,-1.f,previous);
    }
    if(t==launch)g.visitorSound(id,Call::Foot,1.04f);
    if(t==impact-12)g.emit(Sound::BagSweep,id,v.pos,.83f);
    if(t<impact || t>=impact+impactLength)return;
    const auto center=porterImpact(v,g.bits);
    if(t==impact) {
        e.struck.reset();
        g.emit(Sound::BagSlam,id,center,1.21f);
        g.warnPatrol(id,center,Sound::Visitor,1);
        g.hear(center,41,id);
    }
    float edge=wave(t-impact);
    for(int j=0;j<actors;j++) {
        if(e.struck[j] || !person(g,j))continue;
        auto &q=g.a[j];
        float d=dist(center,q.pos);
        if(d>edge+.19f || d<edge-.52f || !rayFree(g,center,q.pos))continue;
        if(d>1.052f && q.jump>.254f)continue;
        contact(g,id,j,d<1.14f?62:47-7*d,Harm::Blow,d<1.4f?Zone::Chest:Zone::LeftLeg);
        if(person(g,j))push(g,j,d<.06f?line:(q.pos-center)*(1.f/d),1.63f-.329f*d);
    }
}
// The Hart can cover more than a head's width during a single tick. Trace
// its actual skull, beams and tines against the same posed volumes as shots.
// Only the solid rack can land a hit. The trailing wires and arcs are visual.
bool hartContact(const Game &g,int id,int victim,Vec previous,float lift,int age) {
    const auto &hart=g.a[id],&target=g.a[victim];
    const auto &e=g.encounter[id-firstVisitor];
    const Vec ahead=front(hart.yaw),left=right(hart.yaw)*-1;
    auto sample=[&](Actor a,int frame) {
        VisitorPose pose(profile(V::Hart).folio,frame*tick);
        pose.sample(a);
        const auto face=pose.hartJoints().face;
        const float floor=a.floor(g.bits)+a.jump;
        auto world=[&](V3 vertex) {
            auto p=pose.posture(vertex);
            auto at=a.pos+left*p.x+ahead*p.z;
            return V3{at.x,floor+p.y,at.z};
        };
        struct Rack {
            V3 muzzle,brow,temple[2],beam[2][6],tine[2][3];
        } r;
        r.muzzle=world(face.at(0,-.416f,.135f));
        r.brow=world(face.at(0,.284f,.11f));
        for(int side=0;side<2;++side) {
            float sign=side?1.f:-1.f;
            r.temple[side]=world(face.at(sign*.189f,.126f,.088f));
            r.beam[side][0]=world(pose.hartRoot(face,sign));
            for(int i=1;i<=5;++i) {
                r.beam[side][i]=world(pose.hartBeam(face,sign,i));
                if(i%2)r.tine[side][i/2]=world(pose.hartTine(face,sign,i));
            }
        }
        return r;
    };
    Actor prior=hart;
    prior.pos=previous;
    prior.jump=lift;
    prior.animate(Gesture::Strike,float(age-1)/(e.until-e.phase));
    const auto from=sample(prior,g.time-1),to=sample(hart,g.time);
    auto touches=[&](V3 a,V3 b) {
        float end=1;
        return bodyHit(target,{{a.x,a.z},{b.x,b.z},a.y,b.y},g.bits,end,g.time)!=Zone::Auto;
    };
    auto sweep=[&](V3 a,V3 b,V3 c,V3 d) {
        return touches(c,d) || touches(a,c) || touches(b,d) || touches((a+b)*.5f,(c+d)*.5f);
    };
    if(sweep(from.muzzle,from.brow,to.muzzle,to.brow) ||
       sweep(from.temple[0],from.temple[1],to.temple[0],to.temple[1]))return true;
    for(int side=0;side<2;++side) {
        const auto &a=from.beam[side],&b=to.beam[side];
        for(int i=1;i<=5;++i) {
            if(sweep(a[i-1],a[i],b[i-1],b[i]))return true;
            if(i%2 && sweep(a[i],from.tine[side][i/2],b[i],to.tine[side][i/2]))return true;
        }
    }
    return false;
}
void attack(Game &g,int id,int age,float u) {
    auto &v=g.a[id];auto &e=g.encounter[id-firstVisitor];
    auto k=v.visitor();
    const auto &f=profile(k);
    const Vec line=front(v.yaw);
    if(k==V::Porter){porterAttack(g,id,age);return;}
    const float arc=visitorArc(k,e.close);
    // Keep the wind-up and recovery in the pose. Use whole flight
    // ticks so even the final step before contact has the same length.
    const int flight=std::max(1,int(std::round((e.until-e.phase)/1.15f)));
    const float h=clamp(float(age)/flight,0.f,1.f);
    const Vec previous=v.pos;
    const float lift=v.jump;
    if(!e.obstructed && dist(e.start,e.end)>.025f) {
        const auto destination=e.start+(e.end-e.start)*h;
        const float step=dist(v.pos,destination);
        // A closing door can stop a charge between any two contact tests.
        if(!nav::horrorWalk(v.pos,destination,g.bits,nav::body(k).lifted(std::max(lift,4*h*(1-h)*arc)))) {
            e.obstructed=true;v.look|=4;
            g.visitorSound(id,Call::Land,.99f);
        } else {
            v.speed=std::min(12.6f,step/tick);
            v.pos=destination;
        }
    }
    v.jump=e.obstructed?std::max(0.f,v.jump-.14f):nav::safeRise(v,4*h*(1-h)*arc,g.bits);
    if(k==V::Moth) {
        // Blend the airborne wind-up into the *descending* half of the
        // strike instead of resetting the body to ground height on launch.
        if(!e.obstructed && h<.5f)v.jump=std::max(lift,v.jump);
        v.jump=std::min(v.jump,mothClearance(v,g.bits));
    }
    if(k==V::Kiln && !e.cooled && rainfall::surface(v.pos,g.bits,g.time)==Waterway) {
        v.look|=2;e.cooled=true;
        g.emit(Sound::FogHiss,id,v.pos,.9f);
    }
    if(k==V::Bell && age==1+f.rush/2) {
        e.struck.reset();
        g.visitorSound(id,Call::Strike,.87f);
    }
    if(k==V::Collector && age==f.rush-5) {
        e.struck.reset();g.visitorSound(id,Call::Strike,.6f);
    }
    if(k==V::Moth && age==1) {
        for(int n=0;n<actors;n++)if(person(g,n) && g.outage(g.a[n].pos)) {
            if(n<clients)g.p[n].torch=g.p[n].vision=0;
            g.a[n].look&=~8;
        }
    }
    for(int j=0;j<actors;++j) {
        if(!person(g,j) || e.struck.test(j))continue;
        auto &q=g.a[j];
        Vec gap=q.pos-v.pos;
        const float d=gap.len(),depth=along(line,gap),side=std::abs(along(right(v.yaw),gap));
        // A projected exposure can be several metres past the lens's
        // initial acquisition range. Its visible disc is the hit test.
        if((d>f.range+2 && k!=V::Negative) || !rayFree(g,v.pos,q.pos))continue;
        const bool frontArc=depth>-.18f && side<1.36f;
        if(k==V::Hart) {
            const bool active=e.close ? u>.43f && u<.78f : h>.37f;
            if(!active || depth<=0 || d>=1.75f || side>=.94f ||
               !hartContact(g,id,j,previous,lift,age))continue;
            if(e.close)contact(g,id,j,42,Harm::Lash);
            else {
                contact(g,id,j,57,Harm::Blow);
                // Keep the victim at the impact point for this frame. The
                // existing wall-aware displacement integrates the 1.75 m shove.
                if(e.struck[j] && person(g,j))g.knock[j]=line*(1.75f*(1-Game::knockDecay)/tick);
            }
            continue;
        }
        if(e.close) {
            if(u>.43f && u<.78f && d<1.78f && frontArc)
                contact(g,id,j,42,Harm::Lash);
            continue;
        }
        switch(k) {
        case V::Operator:
            // The returned image needs a face to lock on. Its lead can
            // still catch somebody backing away along the original line.
            if(age==2 && depth>0 && d<12.6f && side<1.8f && !g.smoke({v.view(),q.view(),v.eye(g.bits),q.eye(g.bits)}) &&
               face(q,v.pos)>.55f) {
                contact(g,id,j,41,Harm::Energy);
                if(person(g,j))push(g,j,line*-1,std::min(2.5f,std::max(0.f,d-1.1f)));
            } else if(age==10 && depth>0 && depth<7.3f && side<.51f && q.jump<.64f) {
                contact(g,id,j,24,Harm::Lash,Zone::RightLeg);
                if(person(g,j))push(g,j,line*-1,std::min(1.4f,std::max(0.f,d-1.1f)));
            }
            break;
        case V::Listener:
            if(d<=u*threat::song && depth>=0 && side<threat::songWidth(depth) && d>=u*threat::song-1.6f)
                contact(g,id,j,38,Harm::Song);
            break;
        case V::Bell:{
            const float wave=threat::toll(age);
            if(q.jump<.31f && d<=wave && d>=wave-.54f)
                contact(g,id,j,26,Harm::Song,age<=f.rush/2?Zone::LeftLeg:Zone::RightLeg);
            break;}
        case V::Moth:
            if(u>.3f && d<1.63f && q.eye()>v.jump+.25f && depth>-.41f)
                contact(g,id,j,47,Harm::Energy);
            break;
        case V::Collector:
            if(u>.38f && d<1.54f && frontArc)contact(g,id,j,27,Harm::Blow,age<f.rush-5?Zone::LeftArm:Zone::Chest);
            break;
        case V::Negative:
            if(age==2 && dist(q.pos,v.exposureMark())<threat::negative && g.exposureClear(v) &&
               rayFree(g,v.exposureMark(),q.pos) && !g.smoke({v.view(),q.view(),v.eye(g.bits),q.eye(g.bits)}))
                contact(g,id,j,56,Harm::Energy);
            break;
        case V::Kiln:
            if((d<2.16f && depth>-.09f && side<1.24f) ||
               (u>threat::kilnContact && d<threat::kilnImpact && q.jump<.27f)) {
                contact(g,id,j,e.cooled?36:67,Harm::Blow);
                if(person(g,j) && d>.001f)push(g,j,gap*(1.f/d),2.19f);
            }
            break;
        default:break;
        }
    }
}
void commit(Game &g,int id,Vec target) {
    auto &v=g.a[id];auto &b=g.bots[id];auto &e=g.encounter[id-firstVisitor];
    const auto k=v.visitor();
    const auto &f=profile(k);
    // A noise, a flare or a remembered mark has no visible velocity.
    // Never infer it from the owner of a sound behind a wall.
    const bool seen=b.target>=0 && b.seen==g.time && k!=V::Listener;
    const float away=seen?b.track.retreat(target-v.pos):0;
    e.close=shortAttack(k,dist(target,v.pos));
    if (seen && !e.close && (k==V::Moth || k==V::Hart || k==V::Collector)) {
        // Fast hunters cut across a moving silhouette. The heavier Ox
        // commits straight and must rely on its landing shock instead.
        // Limit the side-step to the turn the wind-up can actually show.
        const Vec gap=target-v.pos;
        const float d=std::max(.05f,gap.len());
        const Vec line=gap*(1.f/d);
        const Vec side=b.track.pace-line*along(line,b.track.pace);
        Vec lead=side*((f.wind+.69f*f.rush)*tick);
        lead=lead*std::min(1.f,.46f*d/std::max(.01f,lead.len()));
        if (rayFree(g,v.pos,target+lead) && !g.smoke(v.pos,target+lead))
            target=target+lead;
    }
    if (k==V::Negative && !e.close && seen) {
        // The photographed patch is telegraphed before exposure. Use
        // the same quantised floor point on the client and in attack().
        const Vec mark=target+b.track.pace*((f.wind+2)*tick);
        if (inDistrict(mark,0,g.bits.district) && rayFree(g,v.pos,mark) && !g.smoke(v.pos,mark)) target=mark;
    }
    const Vec gap=target-v.pos;
    const float d=gap.len();
    e.cooled=e.obstructed=false;
    b.warned=g.time;
    e.start=v.pos;e.mark=target;
    if(d>.05f)v.yaw=angle(gap);
    if(k!=V::Kiln)v.focusHeight=int8_t(clamp(int(std::round(d*6)),1,126));
    float travel=0;
    if(k==V::Porter)travel=clamp(d-1.04f+away*.85f,0.f,8.3f);
    else if(e.close)travel=clamp(d-(k==V::Hart?1.29f:.98f)+away*.42f,0.f,2.94f);
    else switch(k) {
    case V::Hart:case V::Kiln:case V::Moth:case V::Collector:
        // Charge through a retreat, without steering or enlarging the
        // contact arc. Most of the travel is done by 80% of the strike.
        travel=std::max(0.f,d-.84f+away*(f.wind+.8f*f.rush)*tick);
        break;
    default:break;
    }
    e.end=e.start+front(v.yaw)*travel;
    begin(g,id,Gesture::Coil,e.close && k!=V::Porter?21:f.wind);
    b.release=e.until;
    g.visitorSound(id,Call::Wind,1.04f);
}
void recover(Game &g,int id) {
    auto &v=g.a[id];auto &b=g.bots[id];auto &e=g.encounter[id-firstVisitor];
    e.struck.reset();
    v.jump=0;
    b.release=b.rushing=0;
    begin(g,id,Gesture::Land,profile(v.visitor()).recovery+(e.cooled?63:0));
    g.visitorSound(id,Call::Land,.8f);
}
bool busy(Game &g,int id) {
    auto &v=g.a[id];auto &b=g.bots[id];auto &e=g.encounter[id-firstVisitor];
    const auto phase=v.action();
    const auto k=v.visitor();
    const int age=g.time-e.phase;
    const float u=clamp(float(age)/std::max(1,e.until-e.phase),0.f,1.f);
    if(b.trapped>g.time || b.dazed>g.time) {
        if(phase!=Gesture::Ram) {
            b.release=b.rushing=0;
            begin(g,id,Gesture::Ram,std::max(b.trapped,b.dazed)-g.time);
        }
        v.jump=std::max(0.f,v.jump-.16f);
        v.animate(Gesture::Ram,u);
        return true;
    }
    v.animate(phase,u);
    if(k==V::Kiln && (phase==Gesture::Strike || phase==Gesture::Land))
        v.focusHeight=int8_t(-1-int(126*u+.5f));
    if(phase==Gesture::Challenge) {
        float arc=turn(v,b.goal,.125f);
        if(k==V::Kiln)oxStride(g,id,0,arc,true);
        if(k==V::Collector && person(g,e.quarry) && age>24 && g.time-e.hurt>70 &&
           g.time-e.gunshot>70 && g.a[e.quarry].speed<.33f) {
            e.attention=b.pursuitUntil=0;b.distracted=g.time+181;
            e.quarry=b.target=-1;b.goal=b.home;
            begin(g,id,Gesture::Listen,18);g.visitorSound(id,Call::Search,.63f);
            return true;
        }
        return g.time<e.until;
    }
    if(phase==Gesture::Coil) {
        if(g.time>=e.until) {
            e.struck.reset();
            int duration=e.close?(k==V::Porter?threat::porter::finish:18):profile(k).rush;
            begin(g,id,Gesture::Strike,duration);
            if(k==V::Bell || k==V::Porter)v.focusHeight=0;
            b.release=0;b.rushing=e.until;
            g.visitorSound(id,Call::Strike,1.11f);
        }
        return true;
    }
    if(phase==Gesture::Strike) {
        // Both travelling waves fit in this byte. A 5-bit gesture on
        // its own can skip over an entire 54 cm front at the seam.
        if(k==V::Bell)v.focusHeight=int8_t(age);
        attack(g,id,age,u);
        if(g.time>=e.until)recover(g,id);
        return true;
    }
    if(phase==Gesture::Land) {
        if(k==V::Kiln && age==threat::ventAt && !e.cooled) {
            // After impact the coals are exposed. Circling behind the ox
            // avoids the vent. The wall that stopped it shields the far side.
            g.visitorSound(id,Call::Strike,.88f);
            for(int j=0;j<actors;++j)if(person(g,j) && dist(v.pos,g.a[j].pos)<threat::ventReach &&
                face(v,g.a[j].pos)>threat::ventCos && rayFree(g,v.pos,g.a[j].pos))
                    contact(g,id,j,29,Harm::Energy);
        }
        return g.time<e.until;
    }
    return false;
}
} // namespace

void Game::visitorTurn(int id) {
    if(id<firstVisitor || id>=firstScav || !a[id].named())return;
    auto &v=a[id];auto &b=bots[id];auto &e=encounter[id-firstVisitor];
    const auto k=v.visitor();
    const auto &f=profile(k);
    const int beat=visitorPhase(id);
    if(v.emerging()) {
        const int age=time-bags.began;
        if(age<BagWake::duration) {
            v.glance=int8_t(bags.site);v.focusHeight=int8_t(-age-1);
            v.animate(Gesture::Forage,age/float(BagWake::duration));
            return;
        }
        v.glance=v.focusHeight=0;
        // A quick escape breaks contact. Track only the last evidenced spot.
        int who=person(*this,e.quarry)?e.quarry:-1;
        alert(*this,id,who,e.mark);
        return;
    }
    if(v.leap) {nav::advanceLeap(*this,id);return;}
    if(k==V::Moth)mothFlight(*this,id);
    // Preserve the Ox's last planted stance as it stops to scent or
    // brace. Its free aim byte ramps between idle, walk and gallop.
    if(k==V::Kiln && v.focusHeight>=0) {
        int target=v.speed>3.2f?24:v.speed>.1f?12:0;
        v.focusHeight+=int8_t(clamp(target-int(v.focusHeight),v.focusHeight>12?-2:-1,2));
    }
    const float approachSpeed=v.speed;
    v.speed=0;
    v.glance=int8_t(v.glance*.89f);
    if(busy(*this,id))return;
    if((time+id*13)%60==0)followScent(id);
    if(k!=V::Moth)v.jump=0;
    v.look&=0xf8;
    b.release=b.rushing=0;
    if(b.answerAt && time>=b.answerAt) {
        b.answerAt=0;
        if(time>=e.attention && b.searchUntil>time) {
            visitorSound(id,Call::Search,.84f);
            e.nextCall=time+156;
        }
    }
    // The hunt persists only while there is fresh evidence. Neither a
    // client's hidden position nor their inventory becomes a steering goal.
    bool seeking=e.attention>time;
    bool measuring=false;
    if(!seeking) {
        if(k==V::Moth && b.alert)b.until=0;
        b.target=e.quarry=-1;b.alert=false;
    }
    if(b.distracted<=time && time>=e.baskUntil && (b.target>=0 || (time+beat)%5==0 || seeking)) {
        int chosen=-1;float best=100.f;
        const bool blind=k==V::Listener;
        if(k==V::Negative || k==V::Moth) {
            for(auto &s:beacons) {
                if(s.kind!=Flare || s.until<=time || dist(s.pos,v.pos)>19 || s.to(v,bits,.52f).loss(bits,true))continue;
                if(e.alarm<s.until) {
                    e.alarm=s.until;
                    e.attention=time+165;e.quarry=b.target=-1;b.goal=s.pos;seeking=true;
                    visitorSound(id,Call::Search,.89f);
                }
                break;
            }
        }
        const bool decoy=e.alarm>time && e.quarry<0 && seeking;
        for(int j=0;j<actors && !decoy;++j) {
            if(!person(*this,j))continue;
            const auto &q=a[j];
            const float d=dist(q.pos,v.pos);
            if(d>(seeking?28.f:19.f))continue;
            const bool remembered=seeking && j==e.quarry;
            const bool litTarget=(q.look&8) && !outage(q.pos);
            // A Listener can launch at a remembered noise without seeing
            // its source. A silent crouching witness never draws its gaze.
            if(blind && d>1.25f)continue;
            if(!remembered && !responds(k,q,v.pos,d,night,litTarget) &&
               !(k==V::Moth && lit(j)))continue;
            if(remembered && k==V::Negative && !litTarget && d>2.8f && time-e.hurt>95)continue;
            if(remembered && k==V::Kiln && q.wound==Bleed::None && time-e.hurt>125 && d>8.f)continue;
            if(d>4.5f && !litTarget && !remembered && face(v,q.pos)<.12f && q.speed<3.6f &&
               k!=V::Kiln && k!=V::Collector)continue;
            if(!exposed(*this,v,q))continue;
            float weight=threatCost(id,j,d);
            if(weight<best){best=weight;chosen=j;}
        }
        if(chosen>=0 && b.target!=chosen)b.committed=time;
        b.target=chosen;
        if(chosen>=0) {
            if(a[chosen].faction==1)b.clashUntil=time+218;
            if (!blind) measuring=!b.track.observe(time,chosen,a[chosen].pos);
            alert(*this,id,chosen,a[chosen].pos);
            if(v.action()==Gesture::Challenge && e.phase==time)return;
            b.seen=time;
        }
        seeking=e.attention>time;
    }
    // A stopped footstep is one piece of evidence. After the wave,
    // go to that spot and listen instead of casting into it on repeat.
    bool tracking=seeking && (b.target>=0 || (k==V::Listener && b.heard>b.warned) ||
        ((k==V::Negative || k==V::Moth) && e.quarry<0));
    float range=dist(v.pos,b.goal);
    float reach=f.range;
    // These attacks have a hard limit. Run closer before spending the
    // wind-up on a retreating target. The Listener only knows the source
    // of the last sound and allows a few metres for a moving footfall.
    if (k==V::Listener && b.target<0)
        reach=std::min(reach,threat::song-5.9f);
    if (b.target>=0) {
        const float retreat=b.track.retreat(b.goal-v.pos);
        if (k==V::Bell) reach=std::min(reach,threat::ring-retreat*(f.wind+threat::bellPeriod)*tick);
        if (k==V::Operator) reach=std::min(reach,12.45f-retreat*(f.wind+2)*tick);
    }
    // Keep the approach in the same gait as an ordinary pursuit. Once
    // the load begins, advanceLeap owns the stride and both contact cues.
    auto stepGait=[&](float step,float arc) {
        if(k==V::Kiln) {oxStride(*this,id,step,arc,seeking);return;}
        if(!step)return;
        const float prev=b.gait;
        b.gait+=step/f.stride;
        if(std::floor(2*prev)!=std::floor(2*b.gait))visitorSound(id,Call::Foot,seeking?.69f:.42f);
        b.gait-=std::floor(b.gait);
        if(k!=V::Moth)v.stride=uint8_t(int(64*b.gait)&63);
    };
    const float heading=v.yaw;
    if((seeking || b.distracted>time || b.searchUntil>time) && nav::tryLeap(*this,id,approachSpeed)) {
        if(!v.leap)stepGait((b.bound.backing?-v.speed:v.speed)*tick,std::remainder(v.yaw-heading,2*pi));
        return;
    }
    if(tracking && !measuring && range<=reach && (range<.025f || face(v,b.goal)>.88f) && rayFree(*this,v.pos,b.goal)) {
        commit(*this,id,b.goal);
        return;
    }
    const bool searching=seeking || b.distracted>time || b.searchUntil>time;
    if(!searching && k==V::Moth) {
        if(time>=b.until || (range<.46f && time>=b.pauseUntil))mothPatrol(*this,id);
        range=dist(v.pos,b.goal);
    } else if(!searching && (time>=b.until || range<.46f)) {
        if(time>=b.until) {
            b.until=time+175+(beat*53+time/11)%155;
            const float theta=(++e.turns*2.39996f+beat*1.81f);
            const float radius=mapSize::full ? (k==V::Porter?9.f:15.f) : (k==V::Porter?1.98f:5.28f);
            // Work down to the space actually available in this room
            // or street. A long stride outside a sealed room must not
            // keep an indoor visitor at the same point all raid.
            const int space=acoustic::roomAt(b.home,bits);
            b.goal=b.home;
            for(float span=radius;span>=1.45f;span*=.59f) {
                for(int turn=0;turn<12;++turn) {
                    const Vec goal=b.home+front(theta+turn*2.39996f)*span;
                    if(dist(goal,v.pos)<.9f || acoustic::roomAt(goal,bits)!=space ||
                       guarded(goal,5.6f) || !nav::horrorWalk(b.home,goal,bits,nav::body(k)))continue;
                    b.goal=goal;
                    break;
                }
                if(dist(b.goal,b.home)>.1f)break;
            }
            if(dist(b.goal,b.home)<.1f && dist(v.pos,b.home)<.9f) {
                const auto shortWalk=nav::firstStride(b.home,bits,nav::body(k),beat+e.turns);
                if(!guarded(shortWalk,5.6f))b.goal=shortWalk;
            }
            b.pauseUntil=time+42+(beat*3+e.turns*17)%52;
        }
        range=dist(v.pos,b.goal);
    }
    if(time>=e.nextCall) {
        visitorSound(id,searching?Call::Search:Call::Idle,searching?.79f:.72f);
        e.nextCall=time+(searching?136:246)+(31*beat+time/3)%118;
    }
    v.animate(searching?Gesture::Listen:Gesture::Rest,float((time+beat*7)%122)/121);
    if(k==V::Kiln && v.focusHeight<0)v.focusHeight=0;
    if(!searching && time<b.pauseUntil)return;
    if(range<.31f) {
        if(tracking) {
            float arc=turn(v,b.goal,.162f);
            if(k==V::Kiln)oxStride(*this,id,0,arc,true);
        } else if(k!=V::Kiln)v.yaw=std::remainder(v.yaw+.012f*std::sin(time*.034f),2*pi);
        return;
    }
    Vec waypoint=nav::stalk(*this,id);
    const float arc=turn(v,waypoint,seeking?.162f:.071f);
    float stride=seeking?f.charge:searching?f.pace*1.71f:f.pace;
    if(k==V::Moth && !searching)stride+=(f.charge-f.pace)*approachLight(*this,id);
    const Vec offset=waypoint-v.pos;
    float step=std::min(offset.len(),stride*tick);
    if(step>=.001f && face(v,waypoint)>=.53f) {
        Vec next=v.pos+offset*(step/offset.len());
        if(nav::horrorWalk(v.pos,next,bits,nav::body(k).lifted(v.jump))) {
            v.pos=next;v.speed=step/tick;
            if(k==V::Moth)v.jump=std::min(v.jump,mothClearance(v,bits));
        } else {b.route.corners.clear();b.route.retry=time+3;step=0;}
    } else step=0;
    stepGait(step,arc);
}
} // namespace dc
