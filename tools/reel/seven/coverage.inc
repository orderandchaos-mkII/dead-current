// A take is one continuous 60 Hz exposure per host tick. There is no title,
// speed ramp or time cut in the negatives. The editor owns all three.
namespace unit {
// Keep every lens on the same encounter. In particular the low truck
// needs the Bell clear of the parked cars and the Moth's trailing camera
// needs room behind the wings on the near side of the Breakwater fence.
inline void place(Game &game,Lane &take) {
    if(take.id==2)return hartStreet(game,take);
    if(take.id==4)take.mark={-14.71f,-40.56f};
    if(take.id==5)take.mark={-38.9f,120.6f};
    stage(game,take);
}
struct Marks {
    Vec actor,face,raider;
    float y,eye,lift;
    Marks operator+(const Marks &b) const {
        return {actor+b.actor,face+b.face,raider+b.raider,y+b.y,eye+b.eye,lift+b.lift};
    }
    Marks operator*(float f) const {return {actor*f,face*f,raider*f,y*f,eye*f,lift*f};}
};
inline Marks marks(const Game &g,const Lane &l) {
    const auto &v=g.a[firstVisitor],&p=g.a[0];
    if(l.choir()){
        const auto &c=g.choir;
        ChoirPose pose(c,g.time,g.bits);
        return {c.pos,c.pos+c.forward()*pose.lead(0)+c.side()*pose.sway,p.pos,
                pose.floor+pose.height(0),p.eye(g.bits),0};
    }
    // Follow the articulated head instead of tying the lens to the root.
    VisitorPose pose(profile(v.visitor()).folio,g.time*tick);
    pose.sample(v);pose.shelter(v,g.bits);
    V3 head{};
    switch(l.id){
        case 2:head=pose.hartJoints().face.at(0,0,.09f);break;
        case 1:head=pose.listenerJoints().neck.at(0,.12f,.14f);break;
        case 3:head=pose.porterJoints().hood.c;break;
        case 4:head=pose.bellJoints().clapper.c;break;
        case 5:head=pose.mothJoints().hood.c;break;
        case 7:head=pose.negativeJoints().lens.c;break;
    }
    head=pose.posture(head);
    return {v.pos,v.pos+front(v.yaw)*head.z-right(v.yaw)*head.x,p.pos,
            v.floor(g.bits)+v.jump+head.y,p.eye(g.bits),v.jump};
}
// The dolly is heavier than the focus pull. Sample both on a bell-shaped
// time window so it can anticipate the jump and carry through the landing.
inline Marks track(const vector<Marks> &path,int frame,int radius) {
    Marks result{};
    float sum=0;
    for(int j=-radius;j<=radius;j++){
        const float x=j/float(radius+1),w=(1-x*x)*(1-x*x);
        result=result+path[clamp(frame+j,0,int(path.size())-1)]*w;
        sum+=w;
    }
    return result*(1.f/sum);
}

// Run the actual lens paths on the collision mesh before committing to a
// long render. The inserts frame a single subject. The remaining exterior
// cameras must also see the raider. G uses the game's own eye position.
struct Sightline {
    App &app;
    const Marks &target;
    char lens;
    void shoot(int frame,Vec aim,Vec from,float level,float at,float,float) const {
        const auto bits=app.game.bits;
        const float ground=elevation(aim,bits),eye=level+ground;
        if(Ray{from,target.face,eye,target.y}.loss(bits,true) ||
           Ray{from,aim,eye,at+ground}.loss(bits,true) ||
           (lens!='B' && lens!='H' && Ray{from,target.raider,eye,target.eye}.loss(bits,true)))
            throw std::runtime_error(string("Scenery blocks camera ")+lens+" at tick "+std::to_string(frame-60));
    }
    void draw(int,View,int) const {}
};
template<class Rig>
inline void expose(Rig &cam,const Lane &l,const vector<Marks> &path,char lens,
                   int f,int hit,int count) {
    const auto &g=cam.app.game;
    const float d=float(f-hit),u=f/float(count-1);
    const auto arc=[&](float a,float b){return Haunting::curve((d-a)/(b-a));};
    const auto follow=track(path,f+1,5),sled=track(path,f-2,13);
    const Vec dir=front(l.angle()),side=right(l.angle());
    const Vec centre=(sled.actor+sled.raider)*.5f;
    const float air=follow.lift;
    const bool choir=l.choir();
    const float big=choir?1.f:0.f;
    const float fly=arc(-36,5),exit=arc(2,52);
    // An impulse comes from the collision. Each mount absorbs it at a
    // different rate. Keep the last approach and the contact frame legible.
    const float kick=d>0?std::sin(d*.54f)*std::exp(-d*.137f):0;
    const float surge=arc(-47,6)-.83f*exit;
    const auto take=[&](Vec aim,Vec from,float level,float target,float zoom,float lead=0.f){
        cam.shoot(60+f,aim,from,level,target,zoom,lead);
    };
    const float floor=elevation(follow.face,g.bits),height=follow.y-floor;
    switch(lens){
    case 'A':{
        // Master. Start in motion on the old three-quarter line and slide
        // past the hit, hanging back just long enough to see the recoil.
        const float t=.49f*u+.51f*arc(-59,32);
        const Vec origin=l.mark+dir*(l.gap*.5f);
        const float pull=.40f+.59f*arc(-77,15);
        Vec aim=origin*(1-pull)+centre*pull+dir*(.18f+.64f*(1-t));
        float angle=l.angle()+l.side+.81f*(t-.55f);
        float arm=l.radius*(1.17f-.335f*t+.096f*exit);
        float level=l.height+.73f*(1-t)-.37f*surge+.32f*exit;
        take(aim,aim+front(angle)*arm,level,l.focus+.39f*air+.072f*kick,
             1.06f+.12f*surge+.095f*t);
        break;
    }
    case 'B':{
        // A close tracking arc from the eyes to a hard profile. Pull out
        // past the cheek as the antlers or jaws overtake the camera.
        const float sweep=.54f*u+.46f*arc(-53,10);
        const float yaw=l.angle()+.19f+1.67f*sweep;
        const float reach=2.09f+.98f*fly+big*.89f+.21f*std::cos(4.3f*u);
        Vec from=sled.face+front(yaw)*reach;
        Vec aim=follow.face+dir*(.052f+.163f*fly);
        const float level=sled.y-floor-.64f+.57f*sweep-.32f*fly;
        take(aim,from,std::max(.34f,level),height+.067f+.075f*kick,
             1.39f+.41f*arc(-74,-32)-.59f*fly+.28f*exit,-.145f+.21f*sweep);
        break;
    }
    case 'C':{
        // Cross the raider's shoulder. The foreground stays on screen
        // right while the subject grows from a distant shape to a threat.
        const float pan=.59f*u+.41f*arc(-28,17);
        Vec from=sled.raider+dir*(1.63f-.52f*pan+.64f*exit)
                  +side*(.63f+1.02f*pan);
        Vec aim=follow.face*.73f+follow.raider*.27f;
        const float h=1.23f+1.02f*u-.28f*surge;
        take(aim,from,h,.58f*height+.62f+.139f*kick,
             1.18f+.18f*arc(-69,-22)-.38f*fly,-.22f+.21f*pan);
        break;
    }
    case 'D':{
        // Crane. Drop from above the road markings and turn into the lane.
        const float t=.35f*u+.65f*arc(-67,43);
        Vec aim=centre+dir*(.36f+.36f*fly);
        float bearing=l.angle()+2.37f-1.69f*t;
        Vec from=aim+front(bearing)*(2.8f+1.43f*t);
        take(aim,from,10.64f-8.61f*t+big,.88f+.31f*air+.45f*big,
             1.7f-.57f*t+.09f*surge);
        break;
    }
    case 'E':{
        // Fast parallel truck across the wet road, down at hoof level.
        const float t=.43f*u+.57f*arc(-46,18);
        Vec aim=centre+dir*(.42f-.27f*exit);
        Vec from=aim+side*(4.81f-.95f*surge+big*1.29f)+dir*(2.27f-3.72f*t);
        float low=.21f+.32f*fly+.62f*exit;
        take(aim,from,low,1.13f+.18f*fly+.53f*air+.56f*big+.08f*kick,
             .96f+.13f*surge+.07f*exit);
        break;
    }
    case 'F':{
        // Chase from the other end of the lane. Hold the same screen
        // direction as the master, with the raider visible beyond the rack.
        float t=.39f*u+.61f*arc(-44,24);
        const float flank=l.id==5?1.25f*(1-.5f*t):0;
        Vec from=sled.actor-dir*(2.32f-1.10f*t)+side*(1.02f+flank+1.48f*t);
        Vec aim=follow.actor*.43f+follow.raider*.57f;
        take(aim,from,.94f+1.75f*t+.84f*sled.lift,
             1.51f+.36f*air+.43f*big+.07f*kick,1.12f-.19f*fly,.12f*(1-t));
        break;
    }
    case 'G':{
        // The raider's own eyes. Render the equipped hands, including the
        // native captive view when the Choir takes control.
        const auto &p=g.a[0];
        Vec point=follow.face*.52f+follow.actor*.48f;
        Vec delta=point-p.pos;
        View v{};
        v.time=g.time*tick;v.menu=false;v.quality=View::Ultra;v.cleanPlate=true;
        v.yaw=std::atan2(delta.x,-delta.z)+.106f*(1-2*arc(-65,17))+.048f*kick;
        v.pitch=std::atan2(follow.y-p.eye(g.bits)+.13f,std::max(1.9f,delta.len()))+.142f*kick;
        v.ads=1;v.zoom=1.21f-.33f*fly+.12f*exit;
        cam.draw(f+60,v,0);
        break;
    }
    case 'H':{
        // Rising insert. Pass the hooves and look up through the antlers.
        float t=arc(-75,-12),pan=.27f*u+.73f*arc(-65,13);
        Vec aim=sled.actor*(1-t)+follow.face*t;
        Vec from=aim+front(l.angle()+1.57f-.94f*pan)*(1.71f-.24f*t+.8f*fly);
        float tilt=.31f*(1-t)+t*(height+.06f);
        take(aim,from,.17f+.78f*t+.47f*air,tilt+.042f*kick,
             1.57f+.49f*t-.45f*fly);
        break;
    }
    case 'I':{
        // Long lens. Hold both profiles on the same plane at contact.
        float t=.51f*u+.49f*arc(-26,19);
        Vec aim=follow.face*.57f+follow.raider*.43f;
        Vec from=aim+side*(5.39f+.48f*exit)+dir*(.98f-1.87f*t);
        float at=height*.49f+(follow.eye-floor)*.51f;
        take(aim,from,2.09f-1.21f*t,at+.083f*kick,
             1.04f+1.67f*arc(-32,0)-1.16f*exit);
        break;
    }
    }
}
} // namespace unit
inline void coverage(Camera &cam,const Lane &l,string lenses,bool test){
    const int count=l.choir()?240:l.id==4?180:l.id==2?160:144;
    if(lenses.empty()){
        switch(l.id){
            case 2:lenses="ABCDEFGHI";break;
            case 1:lenses="ABCEG";break;
            case 4:lenses="ABCDE";break;
            case 5:case 7:lenses="ABCDF";break;
            default:lenses="ABCDG";
        }
    }
    for(char lens:lenses)if(lens<'A'||lens>'I')throw std::runtime_error("Use camera A through I");
    if(!test && !cam.proof && lenses.size()!=1)
        throw std::runtime_error("Record one full camera at a time");
    vector<unit::Marks> path;
    const string prefix=cam.path;
    auto &g=cam.app.game;
    int hp=g.a[0].hp,second=-1,hits=0;
    auto survey=[&](int f){
        path.push_back(unit::marks(g,l));
        if(l.id==4 && g.a[0].hp<hp && ++hits==2)second=f;
        hp=g.a[0].hp;
    };
    replay(cam,l,test,count,survey,[&](int first,int hit,int toss,auto advance){
        if(int(path.size())<count || hit>=count || (l.choir() && toss>=count))
            throw std::runtime_error("Short camera roll");
        if(l.id==4 && (second!=hit+threat::bellPeriod || second>=count))
            throw std::runtime_error("Bell's second wave missed its cue");
        std::cout<<"Frames "<<count<<" at 60 fps"<<std::endl;
        if(l.id==4)std::cout<<"Second wave "<<second<<std::endl;
        std::ofstream raw;
        if(!test && !cam.proof) {
            raw.open(prefix+lenses+".rgba",std::ios::binary);
            if(!raw)throw std::runtime_error("Cannot write camera negative");
            cam.raw=&raw;
        }
        for(int f=0;f<count;f++){
            advance(f);
            const auto m=unit::marks(g,l);
            if(dist(m.actor,path[f].actor)>.0001f || dist(m.face,path[f].face)>.0001f ||
               dist(m.raider,path[f].raider)>.0001f || std::abs(m.y-path[f].y)>.0001f)
                throw std::runtime_error("Camera changed the action on tick "+std::to_string(f));
            if(test){
                for(char lens:lenses){
                    unit::Sightline check{cam.app,m,lens};
                    unit::expose(check,l,path,lens,f,hit,count);
                }
                continue;
            }
            if(cam.proof && f!=0 && f!=hit-38 && f!=first && f!=hit-10 && f!=hit &&
               f!=hit+10 && f!=hit+34 && f!=second && f!=count-1 && !(l.choir() && (f==toss || f==toss-30)))continue;
            const auto observer=g.a[1];
            for(char lens:lenses){
                if(cam.proof)cam.path=prefix+lens+"-";
                unit::expose(cam,l,path,lens,f,hit,count);
                g.a[1]=observer;
            }
            if(!cam.proof && (f+1)%20==0)std::cout<<l.id<<" "<<lenses<<" "<<f+1<<"/"<<count<<std::endl;
        }
        if(cam.raw){
            raw.close();
            cam.raw=nullptr;
            if(!raw)throw std::runtime_error("Incomplete camera negative");
        }
        cam.path=prefix;
    });
}
