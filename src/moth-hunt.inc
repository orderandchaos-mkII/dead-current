// Included by visitors.cpp. Only the host needs the fixture index. The
// ordinary jump, stride and gesture bytes carry the flight to every viewer.
template<class Visit> void roadLights(WorldState bits,Visit visit) {
    const auto &bank=world(bits).lamps;
#ifdef DC_FULL_DISTRICTS
    for(auto i:trial::layout(bits.district).streetlights)visit(int(i),bank[i]);
#else
    // The original small encounter maps predate Studio. Their exterior
    // pole lamps are the tall rose fittings.
    for(int i=0;i<int(bank.size());++i) {
        const auto &l=bank[i];
        if(l.tint==1 && l.y-elevation(l,bits)>4.4f && room(l,bits)<0)visit(i,l);
    }
#endif
}
float mothClearance(const Actor &v,WorldState bits) {
    return std::max(0.f,mothCeiling(v.pos,bits)-2.774f);
}
float approachLight(const Game &g,int id) {
    const auto &e=g.encounter[id-firstVisitor];
    if(e.streetlight<0 || e.attention>g.time)return 0;
    return Haunting::curve((dist(g.a[id].pos,g.bots[id].home)-3.7f)/5);
}
bool seesLamp(const Game &g,const Actor &v,const Light &light) {
    Vec d=light-v.pos;
    float u=1.f-std::min(.35f,.32f/std::max(.01f,d.len()));
    float eye=v.eye(g.bits);
    Ray ray{v.pos,v.pos+d*u,eye,eye+(light.y-eye)*u};
    return !g.outage(light) && !ray.loss(g.bits,true) && !g.smoke(ray);
}
// Prefer the nearest lit road to the assigned territory. The ordinary
// visitor placement checks still protect entry points and occupied posts.
int perch(const Game &g,Vec point,const Actor *v=nullptr) {
    int chosen=-1;
    float best=v?42.f:68.f;
    roadLights(g.bits,[&](int i,const Light &light){
        float d=dist(point,light);
        if(d>=best || g.guarded(light,5.6f) || g.outage(light) ||
           blocked(light,g.bits,profile(V::Moth).radius))return;
        if(v && (!seesLamp(g,*v,light) || !nav::walkable(point,light,g.bits,profile(V::Moth).radius)))return;
        best=d;chosen=i;
    });
    return chosen;
}
void settleMoth(Game &g,int id,int index) {
    auto &b=g.bots[id];auto &e=g.encounter[id-firstVisitor];
    const auto &lamp=world(g.bits).lamps[index];
    e.streetlight=index;e.baskUntil=g.time+threat::moth::bask;
    b.target=b.suspect=e.quarry=-1;b.alert=false;b.track={};
    e.attention=b.pursuitUntil=b.searchUntil=b.answerAt=b.distracted=0;
    b.release=b.rushing=b.pauseUntil=b.until=0;
    e.close=e.cooled=e.obstructed=false;
    b.home=b.goal=lamp;b.route={};
    begin(g,id,Gesture::Rest,1);
    g.visitorSound(id,Call::Search,.86f);
    e.nextCall=g.time+154;
}
// Choose short, connected arcs around one bowl. If a building, post or
// parked car blocks an arc, try a different angle before settling in place.
void mothPatrol(Game &g,int id) {
    auto &b=g.bots[id];auto &e=g.encounter[id-firstVisitor];
    const Vec at=g.a[id].pos;
    const float radius=profile(V::Moth).radius;
    b.pauseUntil=0;
    b.until=g.time+137;
    float bearing=angle(at-b.home);
    ++e.turns;
    for(int i=0;i<10;i++) {
        float theta=bearing+(visitorPhase(id)%2?1:-1)*(.85f+i*.57f);
        float reach=2.34f+.38f*((e.turns+i)%4);
        Vec p=b.home+front(theta)*reach;
        if(g.guarded(p,5.6f) || room(p,g.bits)!=room(b.home,g.bits) ||
           !nav::walkable(b.home,p,g.bits,radius))continue;
        if(dist(at,b.home)<6.f && !nav::walkable(at,p,g.bits,radius))continue;
        b.goal=p;
        return;
    }
    b.goal=b.home;
}
void mothFlight(Game &g,int id) {
    auto &v=g.a[id];auto &b=g.bots[id];auto &e=g.encounter[id-firstVisitor];
    const auto phase=v.action();
    const bool stunned=b.trapped>g.time || b.dazed>g.time;
    const bool committed=phase==Gesture::Strike || phase==Gesture::Land;
    if(!committed && !stunned && g.time>=e.checkLight) {
        e.checkLight=g.time+4;
        const auto &lamps=world(g.bits).lamps;
        if(unsigned(e.streetlight)>=lamps.size() || g.outage(lamps[e.streetlight])) {
            e.streetlight=perch(g,v.pos,&v);
            if(e.streetlight>=0) {
                b.home=lamps[e.streetlight];
                if(e.attention<=g.time)b.until=0;
            } else e.checkLight=g.time+65;
        }
        if(e.attention>g.time && e.quarry>=0 && e.streetlight>=0) {
            // A chase can be broken by passing the next light or by
            // leading the hunter under it. No tracking through smoke or
            // walls, and no cancelling a dive after it has been launched.
            const int who=e.quarry;
            roadLights(g.bits,[&](int i,const Light &light){
                if(i==e.streetlight || e.baskUntil>g.time)return;
                float d=dist(v.pos,light);
                if(d>profile(V::Moth).range+1.f)return;
                if(d>threat::moth::pool && (!person(g,who) ||
                   dist(g.a[who].pos,light)>threat::moth::pool ||
                   !exposed(g,v,g.a[who]) || !visitorPath(g.a[who].pos,light,g.bits)))return;
                if(!seesLamp(g,v,light) || !nav::walkable(v.pos,light,g.bits,profile(V::Moth).radius))return;
                settleMoth(g,id,i);
            });
        }
    }
    bool flying=!stunned && phase!=Gesture::Land;
    // Keep beating the wings while turning and winding up. Sink beneath
    // doorways on approach. Strike and stun control their own descent.
    const float approach=e.attention>g.time?1.f:approachLight(g,id);
    int stride=flying?32+int(31*approach):0;
    v.stride=uint8_t(v.stride+clamp(stride-int(v.stride),-4,5));
    if(!committed && flying) {
        const float target=.32f+approach*(threat::moth::altitude-.32f);
        v.jump=std::min(mothClearance(v,g.bits),v.jump+clamp(target-v.jump,-.05f,.062f));
    }
}
