// Directed encounters in a temporary solo game. Only the cast and the
// starting marks are staged. The combat, weather and sound are simulated.
struct CallSheet {
    Shot s;
    int kind=0,trigger=-1,strike=0,weapon=1;
    float distance=0,offset=0,focus=1;
    bool read(std::istringstream &r) {
        return bool(r>>s.tag>>s.area>>s.length>>s.sky>>strike>>s.at.x>>s.at.z>>s.pan>>s.tilt
            >>s.pose>>s.body>>kind>>distance>>offset>>trigger>>weapon>>focus) &&
            s.length>0 && s.area>=0 && s.area<districtCount && s.sky<6 &&
            kind>=0 && kind<15+4+visitorCount && focus>=1 && focus<4 && weapon>=1 && weapon<7;
    }
};

inline void company(App &app,Shot &s,int weapon,int layers,int strike) {
    auto &g=app.game;
    auto &mix=app.audio.mixer;
    auto next=std::make_unique<Game>(1986);
    g=std::move(*next);
    g.cast=mix.cast;
    Runner setup(g,s.area,weapon);
    setup.equip();
    collection(app);
    if(!g.command(0,Command::dress(2,style(10))))throw std::runtime_error("Outfit not available");
    if(layers<4){
        auto &kit=g.user[0].gear;
        auto worn=kit.worn;
        auto arm=kit.arms[Sling];
        kit=Loadout{};kit.active=Sling;kit.arms[Sling]=arm;
        if(layers>=1)kit.worn[Rig-Head]=worn[Rig-Head];
        if(layers>=2)kit.worn[Body-Head]=worn[Body-Head];
        if(layers>=3)kit.worn[Backpack-Head]=worn[Backpack-Head];
    }
    if(!g.command(0,{Action::Deploy}))throw std::runtime_error("Rejected loadout");
    for(int i=clients;i<actors;++i){g.a[i]={};g.bots[i]={};g.variations[i]={};g.chatter[i]={};}
    g.relief={};
    g.relief.checkAt=g.nextRival=g.nextParticle=limit;
    g.encounter={};g.switchboard={};g.haunt={};g.invocation={};
    g.choir={};g.pursuit={};g.bolts={};g.tideHunt={};g.beacons={};
    g.events.clear();g.effects.clear();g.bits.doors=0x3fff;
    g.night=s.night;
    Shot sky=s;
    sky.start=1681;sky.length=1;
    sky.settle(g.bits);
    g.time=sky.start-1-(s.sky<0?strike*2:0);
    if(g.time<0)throw std::runtime_error("Invalid storm time " + s.tag);
    auto &eye=g.a[0];
    eye.pos=s.at;eye.yaw=s.pan;eye.pitch=s.tilt;eye.pose=s.pose;
    if(!standingRoom(eye.pos,0,g.bits))throw std::runtime_error("Bad player mark "+s.tag);
    g.appearance(0);
    app.id=0;app.alive=true;app.show(Raid);app.focused=false;
    app.v=View{};app.v.menu=false;app.v.yaw=s.pan;app.v.pitch=s.tilt;
    app.v.time=g.time*tick;app.controls={};
    app.ads=app.fire=app.fired=false;app.debt=0;app.lastArm=-1;
    app.scene.fxRound=-1;
    mix.stopLocal();mix.voices={};mix.stormAudio.leaveRaid();
}

inline int antagonist(Game &g,int which,Vec mark,Vec look) {
    const int slot=which>=4?firstVisitor:clients+1;
    auto &foe=g.a[slot];auto &b=g.bots[slot];
    foe={};b={};
    foe.pos=mark;foe.yaw=angle(look-mark);foe.faction=2;
    if(which>=4){
        foe.hp=255;foe.look=8|((which-4)<<4);
        auto &m=g.encounter[0];
        m.start=mark;m.nextCall=g.time+52;
    }else{
        foe.look=uint8_t(which<<4);foe.hp=hollowHP[which];
    }
    b.goal=b.home=mark;b.until=g.time+300;
    if(!nav::fits(mark,g.bits,nav::body(foe)))throw std::runtime_error("Bad creature mark");
    return slot;
}

inline void printCue(const App &app,int id,int frame){
    const auto &g=app.game;
    auto &b=g.bots[id];auto &q=g.a[id];
    const auto &me=g.a[0];
    std::cerr<<"  f "<<frame<<" dist "<<dist(me.pos,q.pos)<<" hp "<<q.hp
        <<" target "<<int(b.target)<<" self "<<int(me.hp)<<" cue "<<int(q.look)
        <<" ammo "<<int(g.p[0].kit().charge)<<" h "<<q.jump<<std::endl;
}
// The hidden window never reads keys. Step the prescribed input once, then
// present that tick to the real game camera, renderer and spatial mixer.
inline void drive(App &app,Input input,int listener=-1) {
    auto &g=app.game;
    auto gait=app.v.gait;
    g.input[0]=input;
    g.step();
    app.fire=input.fire;app.ads=input.ads;
    app.v.yaw=input.yaw;app.v.pitch=input.pitch;
    app.debt=-tick;app.update(tick,listener);
    app.controls=input;
    if(app.alive){
        gait.update(app.me(),app.pack(),input,app.v.yaw,tick,g.held(0),app.me().floor(g.bits));
        app.v.gait=gait;
    }
}
#include "incidents.hpp"

inline void duel(Camera &c,CallSheet shot){
    auto &app=c.app;auto &g=app.game;
    auto &s=shot.s;
    company(app,s,shot.weapon,4,shot.strike);
    Vec mark=s.at+front(s.pan)*shot.distance+front(s.pan+pi*.5f)*shot.offset;
    if(shot.kind>=13)return incident(c,shot,mark);
    const int id=antagonist(g,shot.kind,mark,s.at);
    auto &foe=g.a[id];auto &me=g.a[0];
    if(!clear(mark,me.pos,g.bits))throw std::runtime_error("Blocked sightline "+s.tag);
    auto &v=app.v;
    for(int i=0;i<2*s.length && c.running();i++){
        const float t=float(i)/std::max(1,s.length*2-2);
        auto &player=g.p[0];
        if(shot.trigger>=0 && foe.hp>0 && i>=(shot.trigger-11)*2){
            float up=shot.kind<4?1.17f:profile(Visitor(shot.kind-4)).height*.55f;
            float h=foe.floor(g.bits)+up+foe.jump-me.eye(g.bits);
            float pan=angle(foe.pos-me.pos)-.61f*player.kick.shift.x;
            float pitch=std::atan2(h,dist(foe.pos,me.pos))-.72f*player.kick.shift.z;
            v.yaw+=clamp(diff(pan,v.yaw)*.13f,-.042f,.042f);
            v.pitch+=clamp((pitch-v.pitch)*.12f,-.035f,.035f);
        }else if(!s.body){
            v.yaw=s.pan+.045f*(Haunting::curve(t)-.5f);
        }
        if(shot.kind==11 && i==16)g.command(0,{Action::Light});
        const int moveAt=shot.trigger==-2?137:0;
        if(moveAt && i==moveAt)g.command(0,{Action::Pose,1});
        const bool step=i>=moveAt && i<moveAt+24 &&
                        (shot.kind==5 || shot.kind==7 || shot.kind==10 || shot.kind==12);
        const bool fire=shot.trigger>=0 && i>=shot.trigger*2 && foe.hp>0;
        drive(app,{v.yaw,v.pitch,0,int8_t(step),0,uint8_t(step && shot.kind==5),0,uint8_t(fire)});
        if(!(i%24))printCue(app,id,i/2);
        if(c.expose()){
            // An external lens can only be used on an empty plate.
            if(!s.body){v.ads=1;v.zoom=shot.focus;}
            c.picture(s.body==2,!s.body);
            if(!s.body)v.ads=0;
        }
        c.tickSound();
    }
}

template<class T, class Shoot>
void takes(Camera &c,const string &file,const string &only,Shoot shoot){
    std::ifstream marks(file);
    string line;int count=0;
    while(std::getline(marks,line) && c.running()){
        if(line.empty() || line[0]=='#')continue;
        T take;
        std::istringstream row(line);
        if(!take.read(row))throw std::runtime_error("Invalid take "+line);
        const auto &s=take.s;
        if(only!="*" && only!=s.tag)continue;
        std::cerr<<"Take "<<s.tag<<" start "<<c.clock/2<<" length "<<s.length<<std::endl;
        shoot(c,take);++count;
    }
    if(!count)throw std::runtime_error("No takes from "+file);
}
