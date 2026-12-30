// Included in dc::nav. Only this manoeuvre can clear a grounded obstacle.
// Ordinary walking, charges, spawn clearance and attacks still require an
// unobstructed ground path for the whole anatomical footprint.
namespace {
bool lowObstacle(const Block &b) {
    return !b.bank() && !b.bridgeEdge() && !b.stair() && !b.deck() && b.h<=1.66f;
}
float projected(Vec a,Vec b) {return a.x*b.x+a.z*b.z;}

// Horizontal contact interval of a round moving body with a box. Test
// the two straight strips and the four rounded corners of the expansion.
// The interval remains accurate on diagonal fences and at the end post.
bool interval(const BodySweep &lane,const Block &solid,float &first,float &last) {
    if(!lane.touches(solid) || lane.gap2(solid)>=lane.radius*lane.radius)return false;
    const float length=lane.delta.len();
    if(length<.001f)return false;
    const Vec axis=lane.delta*(1/length);
    const Ray line{lane.a,lane.b,0,0};
    const float r=lane.radius;
    first=length;last=0;
    auto slab=[&](float x,float z) {
        Block b=solid;
        b.w+=x;b.d+=z;b.y=0;
        float a,c;
        if(line.intersect(b,a,c)) {
            first=std::min(first,a*length);last=std::max(last,c*length);
        }
    };
    slab(2*r,0);slab(0,2*r);
    for(float x:{-.5f,.5f})for(float z:{-.5f,.5f}) {
        const Vec offset=solid+Vec{x*solid.w,z*solid.d}-lane.a;
        const float d=projected(offset,axis);
        const float h2=r*r-square(offset-axis*d);
        if(h2<=0)continue;
        const float h=std::sqrt(h2);
        if(d+h<=0 || d-h>=length)continue;
        first=std::min(first,std::max(0.f,d-h));
        last=std::max(last,std::min(length,d+h));
    }
    return first<last;
}

} // namespace

bool leapClear(Vec from,Vec to,float feet0,float feet1,WorldState bits,Hull hull) {
    if(!onMap(from,bits) || !onMap(to,bits))return false;
    const BodySweep leg(from,to,hull.radius);
    const float bottom=std::min(feet0,feet1),top=std::max(feet0,feet1)+hull.height;
    // A door which is open now can still close before touchdown.
    auto strikes=[&](const Block &b){return leg.touches(b) && leg.gap2(b)<hull.radius*hull.radius;};
    for(const auto &d:world(bits).barriers())if(strikes(d.shape()))return false;
#ifdef DC_FULL_DISTRICTS
    if(strikes(bits.shutter()))return false;
#endif
    bool clear=true;
    const Vec pad=leg.extent+Vec{hull.radius,hull.radius};
    spatial(bits).visitSolids(leg.mid-pad,leg.mid+pad,[&](const Block &b){
        if(!clear || !strikes(b))return;
        const float base=elevation(b,bits)+b.y;
        if(b.bank() || b.bridgeEdge() || b.stair()) {clear=false;return;}
        if(base>=top+.025f)return;
        if(!lowObstacle(b) || base+b.h>bottom-.025f)clear=false;
    });
    return clear;
}

namespace {
// Reserve projected landings across factions. A crossing route never
// uses a creature's future quarry or attack destination as a reservation.
bool reserved(const Game &g,int id,Vec end,Hull hull={.36f,1.88f}) {
    auto overlap=[&](Vec p,float r){return square(end-p)<r*r;};
    auto spacing=[&](float radius){return std::max(.78f,.58f*(hull.radius+radius));};
    for(int j=0;j<actors;++j) {
        const auto &a=g.a[j];
        if(j==id || a.hp<=0 || a.deck>hull.height)continue;
        const auto &bot=g.bots[j];
        const float r=spacing(a.faction==2?body(a).radius:.36f);
        if(overlap(a.pos,r) || (a.leap && overlap(bot.bound.landing(),r)))return true;
        if(j>=clients && bot.crossing.moving && overlap(bot.crossing.exit,std::max(.94f,r)))return true;
        if(a.vault.active() && overlap(a.vault.origin+a.vault.dir*a.vault.distance,std::max(.94f,r)))return true;
    }
    if(id!=choirSource && g.choir.alive()) {
        const float r=spacing(choirBody.radius);
        if(overlap(g.choir.pos,r) || (g.choir.crossing.phase && overlap(g.pursuit.bound.landing(),r)))return true;
    }
    const int age=g.time-g.haunt.breachAt;
    if(id!=tideSource && g.haunt.present(age)) {
        const float r=spacing(tideBody.radius);
        if(overlap(g.haunt.shell(age),r) || (g.haunt.crossing.phase && overlap(g.tideHunt.bound.landing(),r)))return true;
    }
    return false;
}

// Sweep one proposed jump without changing it. The standing and moving
// cases share the trajectory, floor rules and ceiling check. Only the
// grounded AI decides whether to run a few more steps first.
bool flight(const Game &g,int id,Vec origin,Vec dir,float speed,float lift,
            Hull hull,leap::Profile base,bool rail,Bot::Bound &v) {
    const auto bits=g.bits;
    const auto p=leap::profile(base,rail,speed>0);
    v={};
    v.origin=origin;
    v.dir=dir;
    v.speed=speed;
    v.hover=lift;
    v.rail=rail;
    v.distance=speed*tick*p.duration();
    const Vec end=v.landing();
    if(!onMap(end,bits) || !fits(end,bits,hull.lifted(lift)))return false;
    const Vec contact=origin+dir*(speed*tick*p.touchdown());
    if(speed && (reserved(g,id,contact,hull) || reserved(g,id,end,hull)))return false;
    const float floor=elevation(origin,bits);
    const float top=elevation(end,bits);
    if(std::abs(top-floor)>.48f)return false;
    v.start=elevation(origin+dir*(speed*tick*p.load),bits)+lift;
    v.end=elevation(contact,bits)+lift;
    v.rise=std::min(2.42f-lift,p.limit+p.clearance+p.arc+.42f);
    if(v.rise<=0)return false;
    Vec last=origin;
    float previous=floor+lift;
    for(int n=1;n<=p.duration();++n) {
        float y;
        const auto at=leap::sample(v,p,n,y);
        const float ground=elevation(at,bits);
        if(n<=p.load || n>=p.touchdown())y=ground+lift;
        if(y<ground-.01f || y-ground>2.5f || !leapClear(last,at,previous,y,bits,hull))return false;
        last=at;
        previous=y;
    }
    return true;
}
bool findLeap(const Game &g,int id,Vec here,Vec dir,Vec goal,Hull hull,leap::Profile form,
              Bot::Bound &plan,float lift,bool flying,float entry,bool backing) {
    const auto offset=goal-here;
    const float gap=projected(dir,offset);
    // Do not turn toward a target, leap sideways or take a shortcut
    // through a corner. Normal grounded steering handles reorientation.
    if((!flying && lift>.002f) || gap<2*hull.radius+.85f || gap>24.f ||
       gap<.78f*offset.len())return false;
    const BodySweep lane(here,here+dir*std::min(gap,10.5f+2*hull.radius),hull.radius);
    const auto bits=g.bits;
    const float base=elevation(here,bits);
    const Vec pad=lane.extent+Vec{hull.radius,hull.radius};
    float near=1000,far=0,cap=-1000;
    auto solids=[&](auto visit){
        spatial(bits).visitSolids(lane.mid-pad,lane.mid+pad,[&](const Block &w){
            if(!w.stopsWalk() || !lowObstacle(w))return;
            const float h=elevation(w,bits)+w.y+w.h;
            if(h<base+.09f || h>base+form.limit+.25f)return;
            float first,last;
            if(interval(lane,w,first,last))visit(first,last,h,w);
        });
    };
    solids([&](float first,float,float,const Block &){near=std::min(first,near);});
    if(near>8.5f)return false;
    bool rail=false,across=false;
    solids([&](float first,float last,float h,const Block &w) {
        if(first>near+2*hull.radius+1.25f)return;
        far=std::max(far,last);
        cap=std::max(cap,h);
        rail|=w.railing();
        across|=Sweep(lane.a,lane.b,.27f*hull.radius).touches(w);
    });
    if(!across || far-near>2*hull.radius+1.44f || far+.77f>gap)return false;
    if(cap-base>form.limit)return false;
    // Aim to be over the obstacle at the top of a normal stride jump.
    // The obstacle sets a take-off window only. Never stretch a jump or
    // accelerate a creature in flight to hit a landing point.
    const auto run=leap::profile(form,rail,true);
    const float air=run.touchdown()-run.load;
    auto approach=[&](float pace) {
        const float step=pace*tick;
        const float walk=.5f*(near+far)-step*(run.load+.5f*air);
        const Vec launchAt=here+dir*walk;
        // From close up, step back on the ground only if there is space
        // for a planted foot and a short run-up. Never back up in flight.
        const float runway=step*2.93f;
        const bool retreat=(backing && walk<runway) || walk<-.5f*step ||
                           (walk<=.5f*step && entry<.01f);
        const bool moving=retreat || walk>.5f*step;
        const auto from=retreat?launchAt-dir*(runway+3.5f*tick):here;
        if(retreat && (!horrorWalk(here,from,bits,hull.lifted(lift)) || reserved(g,id,from,hull)))return false;
        if(moving && !horrorWalk(from,launchAt,bits,hull.lifted(lift)))return false;
        if(!flight(g,id,moving?launchAt:here,dir,moving?pace:entry,lift,hull,form,rail,plan))return false;
        plan.backing=retreat;
        const float total=(moving?walk:0)+plan.distance;
        return total>far+.38f && total+std::max(.77f,hull.radius*.41f)<gap &&
               cap-elevation(plan.landing(),bits)<=form.limit+.20f;
    };
    // A chase stride needs more space on the ground. Try a shorter run
    // in a cramped yard. Both use the same unaltered jump physics.
    const float length=(2*hull.radius+.38f)/(air*tick);
    return approach(std::max(entry,length*1.93f)) ||
           (entry<length*1.93f && approach(std::max(entry,length*1.42f)));
}
bool canLeap(const Game &g,int id) {
    if(id<clients || id>=actors)return false;
    const auto &a=g.a[id];
    const auto &b=g.bots[id];
    return a.faction==2 && a.hp>0 && !a.leap && !a.deck && !a.fall.active() && !a.emerging() &&
           g.time>=b.bound.ready && b.dazed<=g.time && b.trapped<=g.time && b.door<0 &&
           b.release<=g.time && b.rushing<=g.time && a.action()!=Gesture::Strike &&
           a.action()!=Gesture::Coil && !g.held(id) && (a.jump<=.002f || a.visitor()==Visitor::Moth);
}
void launch(Game &g,int id,const Bot::Bound &plan) {
    auto &a=g.a[id];
    a.look=uint8_t((a.look&0xf8)|(plan.speed?Actor::runningBound:0));
    a.gesture=0;
    a.overRail=plan.rail;
    g.bots[id].bound=plan;
    advanceLeap(g,id);
}
} // namespace

bool tryLeap(Game &g,int id,float entry) {
    if(!canLeap(g,id))return false;
    auto &a=g.a[id];
    auto &b=g.bots[id];
    const bool backing=b.bound.backing && g.time==b.bound.ready;
    b.bound.ready=g.time+5+id%4;
    Bot::Bound plan;
    if(entry<0)entry=a.speed;
    if(backing)entry=0;
    b.bound.backing=false;
    if(!findLeap(g,id,a.pos,front(a.yaw),b.goal,body(a),leap::profile(a,false),plan,
                 a.jump,a.visitor()==Visitor::Moth,entry,backing))return false;
    if(plan.backing || dist(plan.origin,a.pos)>.001f) {
        a.speed=plan.backing?3.5f:std::min(plan.speed,entry+plan.speed*.25f);
        a.pos=a.pos+plan.dir*((plan.backing?-1:1)*tick*a.speed);
        b.bound.backing=plan.backing;
        b.bound.ready=g.time+1;
    } else launch(g,id,plan);
    return true;
}

void advanceLeap(Game &g,int id) {
    auto &a=g.a[id];
    auto &b=g.bots[id];
    const int n=int(a.leap)+1;
    a.leap=uint8_t(n);
    const auto form=leap::profile(a);
    a.gesture=0;
    float feet;
    const Vec at=leap::sample(b.bound,form,n,feet);
    a.speed=b.bound.speed;
    a.pos=at;
    if(n>form.load && n<form.touchdown())a.jump=std::max(0.f,feet-elevation(at,g.bits));
    else a.jump=b.bound.hover;
    if(form.running && (n<=form.load || n>form.touchdown())) {
        const float stride=a.named()?profile(a.visitor()).stride:gaitTable[hollow(a)].stride;
        b.gait+=a.speed*tick/stride;
        b.gait-=std::floor(b.gait);
        if(a.visitor()!=Visitor::Moth)a.stride=uint8_t(int(64*b.gait)&63);
    }
    if(n==form.load || n==form.touchdown()) {
        const bool landed=n==form.touchdown();
        if(a.named()) {
            if(a.visitor()!=Visitor::Moth)g.visitorSound(id,landed?Call::Land:Call::Foot,landed?.82f:.53f);
        } else g.creatureCue(id,landed && hollow(a)==Rasp?16:0,landed?1.02f:.66f);
    }
    if(n>=form.duration()) {
        a.leap=0;
        a.look&=~Actor::runningBound;
        a.overRail=false;
        b.bound.ready=g.time+72+form.recover;
        b.route.corners.clear();
        b.route.retry=0;
        b.cd=std::max(b.cd,.21f);
    }
}

// Choir and Undertide have independent encounter state, positive-Z
// bearing and attack budgets. The same swept lane governs their pursuit.
namespace {
bool encounterLeap(Game &g,int source,bool direct) {
    if(source!=choirSource && source!=tideSource)return false;
    const bool choir=source==choirSource;
    auto &c=g.choir;
    auto &t=g.haunt;
    auto &pose=choir?c.crossing:t.crossing;
    auto &pos=choir?c.pos:t.breach;
    auto &yaw=choir?c.bearing:t.stance;
    auto &pace=choir?c.pace:t.pace;
    auto &plan=choir?g.pursuit.bound:g.tideHunt.bound;
    auto form=choir?leap::choir:leap::tide;
    if(direct && pose.phase)return false;
    if(!pose.phase) {
        if(g.time<plan.ready)return false;
        const float angle=yaw*.0001f;
        const Vec dir{std::sin(angle),std::cos(angle)};
        const auto hull=choir?choirBody:tideBody;
        const float incoming=plan.incoming(g.time);
        Bot::Bound next;
        if(direct) {
            if(choir ? !c.alive() || (c.stage!=Choir::Hunt && c.stage!=Choir::Roam) :
               t.breachAt<0 || g.time-t.breachAt<Haunting::commit || t.retreatAt || t.leapAt)return false;
            if(!flight(g,source,pos,dir,incoming,0,hull,form,false,next))return false;
        } else {
            const auto goal=choir?g.pursuit.goal:g.tideHunt.last;
            const bool backing=plan.backing && plan.ready==g.time;
            plan.backing=false;
            plan.ready=g.time+7;
            if(!findLeap(g,source,pos,dir,goal,hull,form,next,0,false,incoming,backing))return false;
            if(next.backing || dist(pos,next.origin)>.001f) {
                const float speed=std::min(next.speed,std::max(4.6f,incoming+next.speed*.25f));
                const float d=(next.backing?3.5f:speed)*tick;
                pos=pos+next.dir*(next.backing?-d:d);
                plan.backing=next.backing;
                plan.step(g.time,next.backing?0.f:d);
                auto &gait=choir?c.gait:t.gait;
                gait=uint16_t(gait+int((next.backing?-d:d)*(choir?24966:18300)));
                pace=uint8_t(std::min(255.f,pace*.75f+d*720));
                plan.ready=g.time+1;
                return true;
            }
        }
        plan=next;
    }
    form=leap::profile(form,plan.rail,plan.speed>0);
    const int frame=pose.frame()+1;
    float feet;
    const auto before=pos;
    pos=leap::sample(plan,form,frame,feet);
    if(frame<=form.load || frame>=form.touchdown())feet=elevation(pos,g.bits);
    pose.running=form.running;
    if(form.running) {
        const float d=dist(before,pos);
        auto &gait=choir?c.gait:t.gait;
        gait=uint16_t(gait+int(d*(choir?24966:18300)));
        pace=uint8_t(197.f*leap::pose(form,frame,plan.rail).stride);
        if(frame>=form.duration())pace=197;
    } else pace=uint8_t(pace*.78f);
    pose.phase=uint8_t(frame|(plan.rail?128:0));
    pose.lift=uint8_t(clamp(std::round(100*(feet-elevation(pos,g.bits))),0.f,250.f));
    if(frame>=form.duration()) {
        pose={};
        plan.ready=g.time+112;
        if(choir) {
            auto &h=g.pursuit;
            h.path.clear();h.pathAt=h.scanAt=0;
            h.swingAt=std::max(h.swingAt,g.time+16);
            h.rushAt=std::max(h.rushAt,g.time+27);
        } else {
            auto &h=g.tideHunt;
            h.path.clear();h.pathAt=h.scanAt=h.stranded=0;
            h.nextJump=std::max(h.nextJump,g.time+Haunting::rearm);
        }
    }
    return true;
}
} // namespace

bool crossBarrier(Game &g,int source) {
    return encounterLeap(g,source,false);
}

bool jump(Game &g,int id) {
    if(id==choirSource || id==tideSource)return encounterLeap(g,id,true);
    if(!canLeap(g,id))return false;
    const auto &a=g.a[id];
    Bot::Bound plan;
    if(!flight(g,id,a.pos,front(a.yaw),a.speed,a.jump,body(a),leap::profile(a,false),false,plan))
        return false;
    launch(g,id,plan);
    return true;
}
