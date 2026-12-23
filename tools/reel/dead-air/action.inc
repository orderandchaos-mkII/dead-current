// The two stage crews use the same simulation, light settings and suits as
// the standalone weapon and Throughborn shoots. Keep the runner in one coat.
void Roll::action(){
    for(auto s:livefire::scenes)if(scene==s.name){
        g=Game(1986+frameIndex(s.gun));
        s.coat=1;
        livefire::Unit u(s,g);
        for(int n=0;n<livefire::length;++n){
            u.advance(n);v=u.v;
            r.updateEffects(g,tick,0);
            record(n);
            for(const auto &e:g.events)if(e.kind==Sound::Pulse)
                log<<n<<" shot "<<int(e.who)<<" rounds "<<int(p.kit().charge)<<'\n';
            print("pov",n,v);
            print("hud",n,v,0,true);
            Vec x=right(in.yaw),f=front(in.yaw);
            const float t=ease(n,-12,142);
            auto &foe=g.a[(s.gun==Lumen&&n>91)||(s.gun==Vesper&&!u.finale&&n>72)?u.other:u.lead];
            auto b=foe.pos;
            const Vec axis=front(bearing(a.pos,b)),side=right(bearing(a.pos,b));
            const auto mid=(a.pos+b)*.5f;
            const float height=u.finale?1.43f:1.31f;
            // Track the flanker from behind the shooter's right shoulder.
            // Take the dolly down the outside of the patrol on the reverse.
            exterior("shoulder",n,a.pos-f*(1.61f-.38f*t)+x*(1.18f-.45f*t),1.05f+.94f*t,
                     a.pos+f*2.34f,1.37f,1.55f,-.05f);
            exterior("impact",n,b-axis*(3.46f-1.33f*t)-side*(1.25f+.71f*t),.67f+.52f*t,b,height,1.51f,-.16f);
            exterior("wide",n,mid+side*(dist(a.pos,b)*.63f+3.1f)+axis*(1.66f-3.1f*t),
                     .78f+1.49f*t,mid,1.09f,1.27f);
            const float theta=.52f+1.33f*t;
            Vec barrel=a.pos+f*.55f+x*.18f;
            exterior("bore",n,barrel+f*(1.13f*std::cos(theta))-x*(1.13f*std::sin(theta)),
                     1.21f+.18f*t,barrel,1.46f,1.54f,w<h?-.68f:0.f);
        }
        return;
    }
    throw std::runtime_error("No action roll "+scene);
}
void Roll::encounter(){
    using namespace seven;
    int id=scene=="choir"?9:scene=="hart"?2:scene=="moth"?5:4;
    Lane lane=*std::find_if(std::begin(crew),std::end(crew),[&](auto &l){return l.id==id;});
    lane.coat=1;
    auto reset=[&](){
        unit::place(g,lane);
        if(id==4||id==5){
            g.night=true;p.torch=1;a.look|=8;
            if(id==5)g.beacons[0]={a.pos-front(lane.angle())*.81f-right(lane.angle())*1.06f,g.time+410,Glowstick};
        }
    };
    int count=lane.choir()?240:id==4?180:id==2?160:144,hit=-1;
    vector<unit::Marks> marks;
    auto advance=[&](int n){
        g.events.clear();g.effects.clear();
        if(n==4&&!lane.choir()&&id!=5)g.provoke(firstVisitor,0,a.pos);
        g.step();
    };
    reset();
    for(int n=0;n<count;++n){
        auto hp=a.hp;advance(n);
        if(hit<0&&(lane.choir()?g.choir.stage==Choir::Hold:a.hp<hp&&g.encounter[0].struck[0]))hit=n;
        marks.push_back(unit::marks(g,lane));
    }
    check(hit>=0,"Missed "+scene);log<<"contact "<<hit<<'\n';
    reset();
    struct Angle {
        Roll &roll;App &app;string name;
        void shoot(int n,Vec to,Vec from,float y,float aim,float zoom,float off) {
                if(roll.w<roll.h&&roll.scene=="hart"&&name=="I")zoom*=.51f;
            roll.exterior(name,n-60,from,y,to,aim,zoom,off);
        }
        void draw(int n,View v,int eye){roll.print(name,n-60,v,eye);}
    };
    for(int n=0;n<count;++n){
        advance(n);record(n);
        r.updateEffects(g,tick,1);
        check(dist(unit::marks(g,lane).face,marks[n].face)<.0002f,"Diverged at "+std::to_string(n));
        for(char lens:string("ABCDEFGHI")){
            if(w<h&&id==2&&lens=='E'){
                // In a vertical frame, truck alongside the head until the reverse on contact.
                auto focus=unit::track(marks,n+1,4);
                Vec side=right(lane.angle()),dir=front(lane.angle());
                float u=ease(n,50,78);
                auto from=focus.face+side*(3.34f-.61f*u)+dir*(2.82f-1.99f*u);
                exterior("E",n,from,.84f+.54f*u,focus.face,focus.y-elevation(focus.face,g.bits),1.29f,.04f);
                continue;
            }
            Angle rig{*this,app,string(1,lens)};
            if(wanted(rig.name,n))unit::expose(rig,lane,marks,lens,n,hit,count);
        }
    }
}
