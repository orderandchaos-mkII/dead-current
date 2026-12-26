// These two large encounters have their own host state. The spectator
// has no health or input and cannot be targeted in a faction skirmish.
inline void incident(Camera &c,const CallSheet &shot,Vec mark){
    auto &app=c.app;auto &g=app.game;auto &me=g.a[0];auto &s=shot.s;
    bool witness=shot.kind>=15;
    auto &observer=g.a[1];
    int monster=-1;
    if(witness){
        me.pos=*std::max_element(world(g.bits).spawns.begin(),world(g.bits).spawns.end(),
            [&](Vec a,Vec b){return dist(a,s.at)<dist(b,s.at);});
        observer.pos=s.at;observer.yaw=s.pan;observer.pose=s.pose;
        Vec nearSide=front(s.pan+pi*.5f);
        Vec guard=mark-nearSide*(2*shot.offset);
        monster=antagonist(g,shot.kind-15,mark,guard);
        for(int j=0;j<shot.weapon;++j){
            auto &a=g.a[clients+j*2];auto &b=g.bots[clients+j*2];
            a.pos=guard+front(s.pan)*(j*2.6f);
            if(!standingRoom(a.pos,0,g.bits) || !clear(a.pos,mark,g.bits))
                throw std::runtime_error("Guard placement "+s.tag);
            a.yaw=angle(mark-a.pos);a.faction=1;a.look=j<<4;a.hp=65;
            b.home=b.station=b.goal=a.pos;b.patrol=mark;b.watchYaw=a.yaw;
            b.sentry=true;b.post=j;b.cd=.19f;
        }
    }else if(shot.kind==13){
        if(!nav::fits(mark,g.bits,nav::choirBody))throw std::runtime_error("Bad Choir mark");
        auto &choir=g.choir;auto &hunt=g.pursuit;
        choir.stage=Choir::Hunt;choir.since=g.time;choir.health=Choir::strength;
        choir.origin=choir.pos=mark;
        auto d=me.pos-mark;
        choir.bearing=int16_t(std::atan2(d.x,d.z)*10000);
        g.haunt.choirAt=1;
        hunt.quarry=0;hunt.seen=g.time;hunt.goal=me.pos;hunt.visible=true;
        hunt.swingAt=hunt.rushAt=g.time+45;hunt.singAt=g.time+6;
    }else{
        if(!nav::fits(mark,g.bits,nav::tideBody))throw std::runtime_error("Bad Undertide mark");
        g.haunt.breach=mark;g.haunt.breachAt=g.time;
        g.tideHunt.quarry=0;g.emit(Sound::Undertide,-1,mark,1.18f);
        g.events.back().take=uint8_t((g.time/31+g.raidSeed)%4);
    }
    int exchanges=0;
    float viewPitch=s.tilt,zoom=shot.focus;
    for(int i=0;i<2*s.length && c.running();i++){
        float t=Haunting::curve(i/float(std::max(1,2*s.length-2)));
        if(witness){
            const Actor &foe=g.a[monster];
            const Actor &guard=g.a[(g.a[clients].hp>0 || shot.weapon==1)?clients:clients+2];
            const auto look=foe.pos*.54f+guard.pos*.46f;
            // Keep the last contact in frame when a patrol backs away.
            const float bearing=angle(look-s.at);
            const float lift=std::atan2(elevation(look,g.bits)+1.35f-observer.eye(g.bits),
                                         std::max(1.f,dist(look,s.at)));
            const float coverage=1.47f*std::abs(diff(angle(guard.pos-s.at),angle(foe.pos-s.at)));
            const float focal=std::max(.94f,std::min(1.79f/std::max(coverage,.01f),shot.focus+.79f*t));
            observer.yaw+=clamp(diff(bearing,observer.yaw)*.107f,-.039f,.039f);
            viewPitch+=(lift-viewPitch)*.044f;
            zoom+=(focal-zoom)*.087f;
            if(g.bots[monster].target==clients || g.bots[clients].target==monster)++exchanges;
        }
        drive(app,{s.pan,s.tilt},witness?1:-1);
        if(c.expose()){
            if(witness){
                View v{};v.menu=false;v.yaw=observer.yaw;v.pitch=viewPitch;v.time=app.v.time;
                v.ads=1;v.zoom=zoom;
                ultraStill(v,true);app.scene.render(g,1,v,c.width,c.height);c.write();
            }else if(!s.body){
                app.v.ads=1;app.v.zoom=shot.focus;
                c.picture(false,true);
                app.v.ads=0;
            }else c.picture(s.body==2);
        }
        c.tickSound();
    }
    if(witness){
        std::cerr<<"Crossfire "<<s.tag<<" "<<exchanges<<" ticks, remaining "<<g.a[monster].hp
            <<" vs "<<g.a[clients].hp<<std::endl;
        if(!exchanges)throw std::runtime_error("No contact "+s.tag);
    }
}
