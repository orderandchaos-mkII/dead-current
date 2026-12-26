// The fittings sequence and these matching views share the Relay mantle
// and the actual starter kit. The observer is never a second live client.
struct FittingShot {
    Shot s;
    int layers=0,steps=0,shoot=-1,weapon=0;
    float facing=0,depth=0,from=0,to=0,height=0,centre=0,lens=1;
    bool read(std::istringstream &r) {
        return bool(r>>s.tag>>s.area>>s.length>>s.sky>>s.at.x>>s.at.z>>s.pan>>facing>>depth
                     >>from>>to>>height>>centre>>lens>>layers>>steps>>shoot>>s.body>>weapon) &&
          s.area>=0 && s.area<districtCount && s.length>0 && s.sky<6 &&
          layers>=0 && layers<=4 && lens>=1 && lens<=6 && weapon>=0 && weapon<7;
    }
};

inline void kitTake(Camera &camera,FittingShot sheet) {
    auto &app=camera.app;auto &g=app.game;auto &s=sheet.s;
    const Vec start=s.at;
    s.at=start+front(s.pan)*sheet.depth;
    company(app,s,sheet.weapon,sheet.layers,20);
    auto &me=g.a[0];auto &cam=g.a[1];auto &kit=g.p[0].kit();
    const float yaw=sheet.facing+s.pan;
    me.yaw=yaw;app.v.yaw=yaw;
    const auto walk=sheet.steps;
    for(int i=0;i<2*s.length && camera.running();i++){
        float progress=clamp(i/float(std::max(1,2*s.length-2)),0.f,1.f);
        float u=.42f*progress+.58f*Haunting::curve(progress);
        float shift=sheet.from+(sheet.to-sheet.from)*u;
        auto point=start+front(s.pan+pi*.5f)*shift;
        if(!s.body){
            if(!standingRoom(point,0,g.bits))throw std::runtime_error("Camera blocked in "+s.tag);
            cam.pos=point;cam.jump=sheet.height-1.62f;cam.yaw=angle(me.pos-point);
        }
        const bool firing=sheet.shoot>=0 && i>=2*sheet.shoot && i<2*sheet.shoot+22;
        const bool moving=i<2*std::abs(walk);
        if(sheet.shoot>=0 && i==2*sheet.shoot+30)g.command(0,{Action::Reload});
        float pitch=s.body?shift:0.f;
        drive(app,{yaw,pitch,0,int8_t(moving),0,uint8_t(walk<0),0,uint8_t(firing)},s.body?-1:1);
        if(camera.expose()){
            if(s.body)camera.picture(s.body==2);
            else{
                View outer{};
                outer.menu=false;outer.time=app.v.time;outer.ads=1;outer.zoom=sheet.lens;
                outer.yaw=cam.yaw=angle(me.pos-point);
                outer.pitch=cam.pitch=std::atan2(me.floor(g.bits)+sheet.centre-cam.eye(g.bits),dist(point,me.pos));
                ultraStill(outer,true);
                auto &p=g.p[0];
                app.scene.handling[0]={kit.frame,p.shotAge,p.reload,p.reloadSpan,p.reloadCount};
                app.scene.render(g,1,outer,camera.width,camera.height);
                camera.write();
            }
        }
        camera.tickSound();
    }
    std::cerr<<"Travel "<<dist(me.pos,s.at)<<" charge "<<int(kit.charge)<<" at "<<me.pos.x<<" "<<me.pos.z<<std::endl;
}
