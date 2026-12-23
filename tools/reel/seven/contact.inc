// The edit keys off the first wounded tick or the instant of capture.
// Keep every tick round the Hart's impact, including the first step back.
inline int offset(int id,int n) {
    int d=n-36;
    if(id==2 || id==3 || id==5)return d+std::min(d+15,0)+std::max(d-9,0);
    return 2*d;
}
// Keep the title portrait in the yard. Film the charge on the wet road
// outside Meridian Exchange during a single, seeded storm discharge.
inline void hartStreet(Game &g,Lane &l) {
    l.district=2;
    l.mark={-7.30f,-44.55f};
    l.bearing=-3.16f*8/pi;
    const auto along=front(l.angle()),across=right(l.angle());
    // Give the raider room to stagger on layouts with a car at the kerb.
    if(blocked(l.mark+along*(l.gap+1.25f),{0,uint8_t(l.district)}))
        l.mark={-9.05f,-46.05f};
    stage(g,l,1680);
    g.round=1421;
    g.beacons[0]={l.mark+along*7.96f-across*2.4f,g.time+178,Flare};
    g.beacons[1]={l.mark+along*2.21f+across*.73f,g.time+206,Glowstick};
}
inline void hartAction(Camera &cam,const Lane &l,int n) {
    const auto &g=cam.app.game;
    const auto &v=g.a[firstVisitor],&p=g.a[0];
    const Vec dir=front(l.angle()),mid=(v.pos+p.pos)*.5f;
    const float t=Haunting::curve(n/59.f);
    // Original three-quarter tracking angle. Ride in with the leap and
    // ease the lens back as the raider is driven away from the skull.
    const float follow=.47f+.49f*t;
    const float push=Haunting::curve((n-11)/26.f)*(1-.77f*Haunting::curve((n-37)/21.f));
    const float radius=l.radius*(1-.113f*t);
    const float angle=l.angle()+l.side+l.swing*(t-.5f);
    Vec target=(l.mark+dir*(l.gap*.5f))*(1-follow)+mid*follow+dir*(.23f+.58f*(1-t));
    float zoom=1.065f+.138f*t+.124f*push;
    if(cam.tall()){
        // Bias toward the nearer raider and leave room for the rack.
        const float gap=dist(p.pos,v.pos);
        target=mid+dir*(.055f+.136f*gap);
        zoom=.637f*radius/(.815f*gap+1.49f);
    }
    cam.shoot(60+n,target,target+front(angle)*radius,l.height+.3f*t,
              l.focus+.33f*v.jump+.115f*push,zoom);
}
inline void action(Camera &cam,const Lane &l,int n) {
    if(l.id==2)return hartAction(cam,l,n);
    auto &g=cam.app.game;
    auto &v=g.a[firstVisitor];auto &p=g.a[0];
    float t=Haunting::curve(n/59.f);
    Vec origin=l.mark+front(l.angle())*(l.gap*.5f);
    Vec centre=(v.pos+p.pos)*.5f;
    float follow=.7f+.21f*t;
    Vec target=origin*(1-follow)+centre*follow;
    float radius=l.radius*(1.12f-.18f*t);
    float side=l.side+l.swing*(t-.5f);
    float focus=l.focus+.31f*v.jump;
    float zoom=1.06f+.123f*t;
    if(cam.tall()){
        side*=.73f;
        zoom=.91f;
        radius=std::max(radius,(dist(v.pos,p.pos)*std::sin(side)+1.88f)*1.38f);
        target=target+front(l.angle())*(.113f*dist(v.pos,p.pos)*std::cos(side));
    }
    Vec from=target+front(l.angle()+side)*radius;
    cam.shoot(60+n,target,from,l.height+.36f*(1-t),focus,zoom);
}
// Both the promo edit and the uncut cameras use the same two passes. The
// first scouts the action, the second advances to exact host ticks on demand.
template<class Survey,class Shoot>
inline void replay(Camera &cam,const Lane &l,bool rehearsal,int tail,Survey survey,Shoot shoot) {
    auto &g=cam.app.game;
    auto &p=g.a[0];auto &v=g.a[firstVisitor];
    auto initial=std::make_unique<Game>(g);
    const int hp=p.hp;
    auto step=[&](int f,bool effects){
        if(f==4 && !l.choir() && l.id!=5)g.provoke(firstVisitor,0,p.pos);
        g.step();
        if(effects)cam.app.scene.updateEffects(g,tick,1);
        g.events.clear();g.effects.clear();
    };
    auto contactNow=[&]{
        return l.choir()?g.choir.stage==Choir::Hold:p.hp<hp && g.encounter[0].struck[0];
    };
    int first=-1,hit=-1,toss=-1,damage=0;
    for(int f=0;f<330;f++) {
        step(f,false);
        if(first<0 && (l.choir()?g.choir.stage==Choir::Rush:v.action()==Gesture::Strike))first=f;
        if(hit<0 && contactNow()){hit=f;damage=hp-p.hp;}
        if(l.choir() && toss<0 && g.choir.stage==Choir::Toss)toss=f;
        survey(f);
        if(hit>=0 && f>=hit+tail && (!l.choir() || toss>hit))break;
    }
    std::cout<<"Roll "<<l.id<<" attack "<<first<<" contact "<<hit<<" damage "<<damage;
    if(l.choir())std::cout<<" toss "<<toss;
    std::cout<<std::endl;
    if(first<0 || hit+offset(l.id,0)<0 || (l.choir() && toss<hit+78))
        throw std::runtime_error("Missed cue on roll "+std::to_string(l.id));
    if(l.id==2 && (first!=57 || hit!=80))
        throw std::runtime_error("Hart launch or contact drifted off the storm cue");
    g=std::move(*initial);
    int f=-1;
    auto advance=[&](int frame){
        if(frame<f || frame<0)throw std::runtime_error("Camera ran backwards");
        while(f<frame) {
            step(++f,!rehearsal);
            if((f<=hit && contactNow()!=(f==hit)) || (f==toss && g.choir.stage!=Choir::Toss))
                throw std::runtime_error("Contact did not repeat");
        }
    };
    shoot(first,hit,toss,advance);
}
inline void contact(Camera &cam,const Lane &l,bool rehearsal) {
    replay(cam,l,rehearsal,0,[](int){},[&](int,int hit,int toss,auto advance){
        for(int n=0;n<(l.choir()?96:60);++n){
            advance(n>=72?toss+2*(n-76):hit+offset(l.id,n));
            if(rehearsal)continue;
            if(cam.proof && n!=0 && n!=23 && !(l.id==2 && n==29) && n!=35 && n!=36 && n!=40 && n!=54 && n!=78 && n!=93)continue;
            if(l.choir())choirAction(cam,l,n);
            else action(cam,l,n);
        }
    });
}
