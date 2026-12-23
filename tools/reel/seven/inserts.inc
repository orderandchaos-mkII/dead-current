// Two openings on the same game clock, followed by a clean moving
// skyline for the end titles. Frame numbers here are native 30 fps.
inline void parcel(Camera &cam,bool overhead,int siteNo,float approach){
    auto &g=cam.app.game;
    g=Game(1986);
    if(!g.selectDistrict(0) || !g.command(0,{Action::Deploy}))
        throw std::runtime_error("Cannot stage the bag opening");
    for(int i=clients;i<actors;i++){g.a[i]={};g.bots[i]={};}
    g.encounter={};g.events.clear();g.effects.clear();g.haunt={};g.choir={};g.pursuit={};
    g.invocation={};g.beacons={};g.bolts={};
    g.nextRival=g.relief.checkAt=g.relief.horrorAt=g.relief.waveAt=g.relief.musterAt=limit;
    g.time=1249;g.round=568;g.night=false;
    auto &scene=cam.app.scene;
    scene.fxRound=-1;
    const auto &site=world(g.bits).sites.at(siteNo);
    if(!site.luggage())throw std::runtime_error("The opening luggage moved");
    auto &p=g.a[0], &v=g.a[BagWake::slot];
    const Vec bag=site.display();
    const float yaw=approach*pi/12;
    p.pos=bag-front(yaw)*1.68f;
    p.look=uint8_t(2<<4)|8;
    g.p[0].vision=0;g.p[0].torch=1;
    g.raidSeed=0;
    while(!BagWake::triggers(g.raidSeed,g.bits.district,siteNo))++g.raidSeed;
    auto &input=g.input[0];
    constexpr int press=50;
    for(int n=0;n<160;n++){
        const int age=n-press;
        if(n==press && (!g.command(0,{Action::Inspect,siteNo}) || !v.emerging()))
            throw std::runtime_error("The Porter did not wake on the opening beat");
        const float lift=Haunting::curve((age-12)/40.f);
        const float shake=age<=14?0:std::exp(-(age-14)*.087f)*std::sin(.879f*(age-14));
        const float at=.16f+1.53f*lift+.083f*shake;
        const Vec mark=age<0?bag:g.bags.center(site);
        const Vec aim=mark*(1-lift)+v.pos*lift;
        input.yaw=p.yaw=std::atan2(aim.x-p.pos.x,p.pos.z-aim.z);
        input.pitch=p.pitch=std::atan2(site.sy+at-p.eye(g.bits),dist(p.pos,aim));
        input.z=age>18 && age<94?-1:0;
        if(n>0 && n!=press)g.step();
        scene.updateEffects(g,tick,overhead?1:0);
        g.events.clear();g.effects.clear();
        if(n%2)continue;
        const int f=n/2;
        if(cam.proof && f!=0 && f!=10 && f!=24 && f!=25 && f!=29 && f!=34 && f!=36
           && f!=37 && f!=41 && f!=46 && f!=51 && f!=59 && f!=71 && f!=79)continue;
        if(overhead){
            const float t=Haunting::curve(f/79.f);
            const Vec centre=mark*.72f+p.pos*.28f;
            const Vec from=centre-front(yaw+1.21f+.54f*t)*(.92f+.62f*t);
            cam.shoot(900+f,centre,from,2.68f-.11f*t,.24f+1.12f*lift,1.16f+.05f*t);
        }else{
            // Stay in the raider's gaze. Ride the recoil as they back up.
            View view{};
            view.quality=View::Ultra;view.cleanPlate=true;view.menu=false;
            view.time=g.time*tick;view.yaw=p.yaw;view.pitch=p.pitch;view.ads=1;
            view.zoom=1.37f+.49f*Haunting::curve(f/25.f)-.81f*Haunting::curve((f-24)/16.f);
            cam.draw(900+f,view,0);
        }
    }
}
inline void skyline(Camera &cam){
    auto &g=cam.app.game;
    Lane place=crew[6];
    stage(g,place,1300);
    g.a[0].hp=0;
    g.choir={};g.haunt={};
    cam.app.scene.fxRound=-1;
    for(int f=0;f<80;f++){
        if(cam.proof && f!=0 && f!=24 && f!=48 && f!=79)continue;
        g.time=1300+2*f;
        const float t=f/79.f,s=Haunting::curve(t);
        const Vec from={-7.6f+3.24f*t,-17.3f-2.97f*t};
        auto &eye=g.a[1];
        eye.pos=from;eye.jump=2.61f+2.04f*s;
        View view{};
        view.quality=View::Ultra;view.cleanPlate=true;view.menu=false;
        view.time=g.time*tick;
        view.yaw=eye.yaw=.392f-.064f*t;
        view.pitch=.013f-.056f*s;
        view.zoom=1.19f+.084f*t;view.ads=1;
        cam.draw(900+f,view,1);
    }
}
inline void inserts(App &app,const string &path,int w,bool proof,const string &rolls){
    for(char roll:rolls){
        Camera cam{app,path+roll+"-",w,w*9/16,proof};
        if(roll=='8')skyline(cam);
        else if(roll=='0'||roll=='2')parcel(cam,roll=='2',15,4);
        else throw std::runtime_error("Unknown insert camera");
    }
}
