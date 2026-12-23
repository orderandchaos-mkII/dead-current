// One unbroken simulation on the southern road in Breakwater. The player
// only supplies a forward sprint. The lens can never steer either actor.
inline void escape(Camera &cam) {
    auto &g=cam.app.game;
    const Lane &moth=crew[5];
    stage(g,moth);
    cam.app.scene.fxRound=-1;
    auto &p=g.a[0];auto &v=g.a[firstVisitor];auto &b=g.bots[firstVisitor];auto &e=g.encounter[0];
    // The two poles move across the road as the pavements change width.
    auto find=[&](float x){
        for(auto i:trial::layout(g.bits.district).streetlights)
            if(dist(world(g.bits).lamps[i],{x,151})<3.f)return int(i);
        throw std::runtime_error("Retake needed: streetlight moved");
    };
    int oldLamp=find(-31),newLamp=find(-10);
    const Vec from=world(g.bits).lamps[oldLamp],to=world(g.bits).lamps[newLamp];
    const Vec line=(to-from)*(1.f/dist(from,to));
    const float yaw=std::atan2(line.x,-line.z);
    v.yaw=p.yaw=g.input[0].yaw=yaw;
    // Measure back from the lure to keep the lamp change on the same beat.
    e.start=b.home=b.goal=v.pos=to-line*19.87f;
    p.pos=v.pos+line*14.8f;
    p.look=4<<4;g.p[0].torch=0;
    g.input[0].z=g.input[0].sprint=1;
    int f=-1,seen=-1,released=-1;
    for(int n=0;n<264;n++) {
        int frame=n+std::max(0,n-186);
        while(f<frame) {
            ++f;
            g.step();
            if(b.target==0 && seen<0)seen=f;
            if(e.streetlight==newLamp && released<0)released=f;
            if((!f && e.streetlight!=oldLamp) || p.hp<maxHealth || (released>=0 && b.target>=0))
                throw std::runtime_error("Streetlight escape diverged");
            cam.app.scene.updateEffects(g,tick,1);
            g.events.clear();g.effects.clear();
        }
        if(cam.proof && n%15 && n!=35 && n!=36 && n!=98 && n!=99 && n!=185 && n!=186 && n!=263)continue;
        if(n<36) {
            float t=n/35.f;
            Vec focus=v.pos*.73f+from*.27f;
            cam.shoot(n+60,focus,focus+front(yaw+.62f-.38f*t)*(5.57f-.83f*t),.79f,2.54f+.45f*t,1.08f);
        } else if(n<99) {
            float t=(n-36)/62.f;
            Vec focus=p.pos*.48f+v.pos*.52f;
            cam.shoot(n+60,focus,focus+front(yaw+1.36f+.36f*t)*(9.37f-1.31f*t),3.95f-1.13f*t,2.31f,.94f-.12f*t);
        } else if(n<186) {
            float t=(n-99)/86.f;
            Vec focus=v.pos*.62f+to*.38f;
            cam.shoot(n+60,focus,focus+front(yaw+.83f+.55f*t)*(7.32f-1.48f*t),3.55f-.79f*t,2.37f,1.16f);
        } else {
            float t=(n-186)/77.f;
            Vec focus=to*.86f+v.pos*.14f;
            cam.shoot(n+60,focus,focus+front(yaw+2.47f-.66f*t)*(7.47f+2.58f*t),4.59f+3.60f*t,2.11f,1.14f);
        }
    }
    std::cout<<"Sight "<<seen<<", changed lamp "<<released<<", final distance "<<dist(v.pos,to)<<std::endl;
    if(seen!=0 || released!=60 || dist(v.pos,to)>threat::moth::pool)
        throw std::runtime_error("Resynchronise streetlight edit");
}
