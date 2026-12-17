// Plate 9 belongs to the Choir. This is NOT a Visitor index. For the
// cutaway to the victim retain the game's own forced gaze and shudder.
inline void choirRoll(App &app,const string &dir,int w,int h,const string &mode,bool action) {
    using C=Choir;
    auto &g=app.game;
    g=Game(1986);
    if(!g.command(0,{Action::Deploy}))throw std::runtime_error("Choir rehearsal could not deploy");
    for(int j=clients;j<actors;j++)g.a[j]={};
    g.round=510;g.night=false;
    app.scene.fxRound=-1;
    g.nextRival=g.relief.checkAt=limit;
    g.events.clear();g.effects.clear();g.haunt={};g.invocation={};
    auto &p=g.a[0];auto &eye=g.a[1];
    auto &c=g.choir;
    g.p[1].gear=g.p[0].gear;
    p.look=1<<4;
    g.p[0].torch=0;
    c.health=C::strength;
    auto expose=[&](int id,View cam,int n,bool matte=false){
        cam.time=g.time*tick;
        cam.quality=3;cam.menu=false;
        app.scene.render(g,id,cam,w,h);
        Sheet print(w,h);
        print.take(0,0,w,h);
        string path=dir+(action?"action-9-":"9-")+std::to_string(100+n);
        if(matte)silhouette(app.scene,cam,w,h,path,[&]{app.scene.horrors(g,p.pos);});
        print.save(path);
    };
    if(!action) {
        // The station. Let the seven masks wake and sing into the lens.
        c.pos={0,46.42f};
        c.since=g.haunt.choirAt=456;
        for(int f=0;f<20;++f) {
            if(mode=="keys" && f!=0 && f!=6 && f!=12 && f!=16 && f!=19)continue;
            g.time=527+int(std::round(f*2.5f));
            float u=f/19.f,s=Haunting::curve(u);
            c.stage=f<13 ? C::Rising : C::Hunt;
            if(f>=13){c.since=560;c.callAt=561;}
            c.bearing=int16_t((1-s)*-2650.f);
            g.haunt.voices={int16_t(1440*(1-s)),-11,uint8_t(s*255)};
            p.pos={.077f+.63f*(1-s),49.987f-.52f*u};
            p.jump=1.09f+.45f*s;
            float level=3.168f+.54f*s;
            Vec d=c.pos-p.pos;
            View cam{};
            cam.yaw=p.yaw=std::atan2(d.x,-d.z);
            cam.pitch=std::atan2(elevation(c.pos,g.bits)+level-p.eye(g.bits),d.len());
            cam.ads=1;cam.zoom=1.078f+.298f*s;
            expose(0,cam,f);
            if(f==19) {
                // Reframe the held pose without moving time. A wider plate
                // keeps all seven masks and the coat in the title safe area.
                cam.pitch-=.152f;
                cam.zoom=1.122f;
                expose(0,cam,20,true);
            }
        }
        return;
    }
    // The tramway. Time the rush from the first physics tick that
    // captures the raider, never from a hand-posed contact.
    auto &hunting=g.pursuit;
    g.time=800;g.haunt.choirAt=1;
    p.pos={0,5};c.pos={0,-5};c.stage=C::Hunt;c.since=g.time;
    hunting.quarry=0;hunting.seen=g.time;hunting.goal=p.pos;hunting.visible=true;
    hunting.swingAt=hunting.rushAt=g.time+34;
    hunting.singAt=g.time+4;
    int grab=-1,toss=-1;
    auto initial=std::make_unique<Game>(g);
    for(int f=0;f<320;++f) {
        g.step();
        if(grab<0 && c.stage==C::Hold) {
            grab=f;
            std::cout<<"Choir caught raider on tick "<<f<<std::endl;
        }
        if(toss<0 && c.stage==C::Toss) {
            toss=f;
            std::cout<<"Choir released raider on tick "<<f<<std::endl;
        }
        g.events.clear();g.effects.clear();
        if(mode=="test" && toss>=0)return;
        if(toss>=0)break;
    }
    if(grab<50 || toss<grab)throw std::runtime_error("Missed the Choir grab");
    g=std::move(*initial);
    int tickNumber=-1;
    for(int n=0;n<58;n++) {
        if(mode=="contact" && n!=0 && n!=7 && n!=15 && n!=20 && n!=25 && n!=29 && n!=32 &&
           n!=39 && n!=42 && n!=46 && n!=50 && n!=57)continue;
        bool captive=n>=29 && n<42;
        bool throwing=n>=42;
        int frame=(throwing?toss:grab)+int(std::round((n-(throwing?45:20))*2.5f));
        while(tickNumber<frame) {
            g.step();
            ++tickNumber;
            if((tickNumber==grab && c.stage!=C::Hold) || (tickNumber==toss && c.stage!=C::Toss))
                throw std::runtime_error("Choir take did not repeat");
            app.scene.updateEffects(g,tick,1);
            g.events.clear();g.effects.clear();
        }
        View cam{};
        if(captive) {
            cam.yaw=p.yaw;
            expose(0,cam,n);
        }else{
            float u=Haunting::curve(n/28.f);
            float release=Haunting::curve((n-43)/14.f);
            float side=throwing?1.51f:1.09f+.22f*u;
            float radius=throwing?5.91f+1.34f*release:6.33f-2.07f*u;
            Vec centre=c.pos*(throwing?.54f:.57f)+p.pos*(throwing?.46f:.43f);
            eye.pos=centre+Vec{std::sin(side),std::cos(side)}*radius;
            eye.jump=(throwing?1.13f:1.68f-1.06f*u)-1.62f;
            cam.zoom=throwing?1.21f:1.14f+.127f*u;
            cam.ads=1;
            Vec d=centre-eye.pos;
            cam.yaw=eye.yaw=std::atan2(d.x,-d.z);
            cam.pitch=std::atan2(elevation(centre,g.bits)+(throwing?2.14f:1.723f+.32f*u)-eye.eye(g.bits),d.len());
            expose(1,cam,n);
        }
    }
}
