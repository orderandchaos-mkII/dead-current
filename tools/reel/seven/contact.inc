// Stage a full-speed encounter on the same mark as the portrait.
// The observer is an unused client. Neither its movement nor the edit
// can make an attack land. A second run aligns the lens with first blood.
struct Pair {
    int coat;
    float gap,angle,swing,arm,level,lift,focus,zoom;
};
inline Pair angleFor(Visitor k) {
    switch(k) {
    case Visitor::Hart:     return {4,6.69f,.94f,-.06f,4.24f,.93f,.31f,1.37f,1.04f};
    case Visitor::Negative: return {3,4.6f,-1.36f,-.19f,4.09f,3.41f,.23f,1.13f,1.01f};
    case Visitor::Porter:   return {2,1.67f,.82f,.33f,4.05f,.87f,.43f,1.46f,1.25f};
    case Visitor::Moth:     return {4,6.3f,.96f,-.19f,6.58f,1.98f,-.95f,1.47f,1.04f};
    case Visitor::Listener: return {1,4.56f,-.49f,.08f,4.1f,1.68f,.45f,1.32f,1.07f};
    case Visitor::Bell:     return {3,6.1f,.42f,-.03f,5.47f,2.32f,-.55f,1.56f,1.19f};
    default: throw std::runtime_error("No stunt");
    }
}
inline void contact(App &app,int i,const string &dir,int w,int h,const string &mode) {
    auto &g=app.game;
    const Visitor kind=Visitor(i);
    const auto shot=angleFor(kind);
    int hit=-1;
    for(int pass=0;pass<2;++pass) {
        const float initial=plateSite(g,i);
        auto &v=g.a[firstVisitor];auto &p=g.a[0];auto &eye=g.a[1];
        g.round=501+i;
        g.encounter={};g.events.clear();g.effects.clear();g.haunt={};g.invocation={};
        g.nextRival=g.relief.checkAt=limit;
        g.loot.resize(world(g.bits).sites.size());
        for(auto &box:g.loot)box.pos={-98,-98};
        app.scene.fxRound=-1;
        int step=0;float angle=initial;
        for(;step<160;step++) {
            angle=initial+.134f*((step%32+1)/2)*(step%2?1:-1);
            auto pos=v.pos+front(angle)*(shot.gap-.47f*(step/32));
            if(blocked(pos,g.bits,.34f) || !clear(v.pos,pos,g.bits))continue;
            p.pos=pos;break;
        }
        if(step==160)throw std::runtime_error("No lane for "+std::to_string(i));
        p.yaw=g.input[0].yaw=angle+pi;
        p.look=uint8_t(shot.coat<<4);
        g.p[0].torch=0;
        if(kind==Visitor::Moth || kind==Visitor::Negative) {
            g.p[0].torch=1;p.look|=8;
        }
        g.p[1].gear=g.p[0].gear;
        auto &e=g.encounter[0];
        e.start=v.pos;e.nextCall=g.time+1;
        auto &b=g.bots[firstVisitor];b.home=b.goal=v.pos;b.until=g.time+420;
        v.yaw=angle;
        Vec initialPoint=v.pos;
        Vec victim=p.pos;
        Vec origin=(initialPoint+victim)*.5f;
        int start=-1,first=-1,idx=0;
        const bool rush=mode=="rush";
        if(!pass)std::cout<<"Lane "<<i<<" step "<<step<<" "<<v.pos.x<<","<<v.pos.z<<" => "
                         <<p.pos.x<<","<<p.pos.z<<" facing "<<angle<<std::endl;
        for(int f=0;f<250;f++) {
            if(f==4)g.provoke(firstVisitor,0,p.pos);
            g.step();
            if(f>4 && first<0 && v.action()==Gesture::Strike)first=f;
            if(start<0 && p.hp<100)start=f;
            if(pass)app.scene.updateEffects(g,tick,1);
            g.effects.clear();g.events.clear();
            if(!pass) {
                if(start>=0 && first>=0)break;
                continue;
            }
            // Index 20 is contact. Keep the second toll and the last lunge of the bag carrier.
            const int stop=(i==4 || i==3)?67:38;
            int frame=hit+int(std::round((idx-20)*2.5f));
            if(f<frame)continue;
            int j=idx++;
            if(j>stop)break;
            if(!rush && j!=0 && j!=12 && j!=19 && j!=23 && j!=35 && j!=49 && j!=60)continue;
            float t=Haunting::curve(j/float(stop));
            Vec centre=(v.pos+p.pos)*.5f;
            float travel=.16f+.68f*t;
            if(kind==Visitor::Hart)travel=.47f+.49f*t;
            Vec target=origin*(1-travel)+centre*travel;
            View cam{};
            cam.time=g.time*tick;cam.menu=false;cam.quality=3;cam.ads=1;
            float radius=shot.arm*(1-.113f*t);
            eye.pos=target+front(angle+shot.angle+shot.swing*(t-.5f))*radius;
            eye.jump=shot.level+shot.lift*t-1.62f;
            cam.zoom=shot.zoom+.138f*t;
            Vec d=target-eye.pos;
            eye.yaw=cam.yaw=std::atan2(d.x,-d.z);
            cam.pitch=std::atan2(elevation(target,g.bits)+shot.focus+.33f*v.jump-eye.eye(g.bits),d.len());
            app.scene.render(g,1,cam,w,h);
            Sheet s(w,h);s.take(0,0,w,h);
            s.save(dir+"action-"+std::to_string(i)+"-"+std::to_string(100+j));
        }
        if(!pass) {
            hit=start;
            std::cout<<"Contact "<<i<<" first "<<first<<" hurt "<<hit<<std::endl;
            if(mode=="test")return;
            if(hit<50 || first<0)throw std::runtime_error("Missing attack or short lead-in for "+std::to_string(i));
        } else if(start!=hit)throw std::runtime_error("Contact did not repeat");
    }
}
