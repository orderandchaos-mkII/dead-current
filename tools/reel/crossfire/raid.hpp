// The performers have starting marks. Once the slate drops, input packets,
// ordinary AI, collision, projectiles, damage and extraction own the take.
struct Scene {
    Roll &roll;
    Game &g;
    View &v;
    Actor &me;
    Player &p;
    Input &in;
    string take;
    int total;
    std::ofstream path;
    int n=0,f=0;
    float u=0;
    bool overhead=false;
    std::function<void()> afterStep;
    static constexpr int ox=firstVisitor;
    static constexpr int watch=22,second=40,third=15;
    static constexpr int beast=7;
    Scene(Roll &r,string t,int count):roll(r),g(r.app.game),v(r.app.v),me(g.a[0]),p(g.p[0]),
        in(g.input[0]),take(t),total(count),path(r.dir+"blocking.tsv"){
        roll.halfSpeed=take=="intercept" || take=="flight";
    }
    void load(Vec start,float yaw,int offset=628,int area=0,Item rail=None) {
        if(!g.selectDistrict(area)||!g.command(0,Command::dress(1,wear::Outfit::issue(1))))
            throw std::runtime_error("Cannot book Lamplighter");
        auto &gear=g.user[0].gear;
        gear={};
        gear.worn[Head-Head]=Visor;
        gear.worn[Body-Head]=Carapace;
        gear.active=Sling;
        if(take=="loot" || take=="intercept") {
            gear.worn[Rig-Head]=Webbing;gear.worn[Backpack-Head]=Survey;
            gear.set(0,VesperRibbon,false,0,1);
            for(Item k:{Bandage,Trauma,Stim,Water,Ration,Patch,Flare,Antiserum,Salts}) {
                bool turn=false;
                int pos=gear.space(k,turn);if(pos>=0)gear.set(pos,k,turn);
            }
        }
        Kit &arm=gear.arms[Sling];
        arm={Shrike,featured};
        arm.parts[4]=rail;
        arm.charge=arm.capacity();
        gear.set(0,arm.ammo(),false,0,std::min(arm.capacity(),maxStack(arm.ammo())));
        if(!arm.valid()||!g.command(0,{Action::Deploy}))throw std::runtime_error("Loadout rejected");
        for(int i=clients;i<actors;i++)g.a[i].hp=0;
        g.switchboard={};g.invocation={};g.haunt={};g.bolts={};
        g.nextRival=g.relief.musterAt=g.relief.checkAt=limit;
        g.time=offset;g.night=false;g.effects.clear();g.events.clear();
        me.pos=start;me.yaw=in.yaw=v.yaw=yaw;
        if(blocked(start,g.bits))throw std::runtime_error("Player in collision at "+xy(start));
        v.time=g.time*tick;v.optic=true;v.zoom=1.75f;
        g.appearance(0);
        std::cout<<"Start "<<xy(start)<<" load "<<int(p.kit().frame)<<" exits "<<int(p.exits)<<" raider "<<me.raider()<<'\n';
    }
    void guard(int id,Vec start,Vec face,bool sentry=true){
        Actor &a=g.a[id];auto &bot=g.bots[id];
        if(blocked(start,g.bits))throw std::runtime_error("Guard in collision at "+xy(start));
        a.pos=start;a.hp=100;a.faction=1;a.yaw=az(start,face);
        bot.home=bot.goal=bot.station=start;bot.patrol=face;
        bot.sentry=sentry;bot.watchYaw=a.yaw;bot.post=0;
        bot.route={};bot.cd=.1f;
    }
    void kiln(Vec start,int target){
        if(!g.placeVisitor(ox,Visitor::Kiln,start))throw std::runtime_error("No ox site");
        g.a[ox].yaw=az(g.a[ox].pos,g.a[target].pos);
        if(target>=0)g.provoke(ox,target,g.a[target].pos);
    }
    void hollowAt(Vec start,int type){
        if(blocked(start,g.bits))throw std::runtime_error("Hollow in collision at "+xy(start));
        auto &a=g.a[beast];a={};a.pos=start;a.hp=100;a.faction=2;a.look=type<<4;
        a.yaw=az(start,me.pos);
        auto &b=g.bots[beast];b={};b.home=b.goal=start;
    }
    void aim(Vec target,float height,float tau=.12f,float maxTurn=.065f){
        float yaw=az(me.pos,target);
        float pitch=std::atan2(elevation(target,g.bits)+height-me.eye(g.bits),dist(me.pos,target));
        const auto kick=p.kick.shift;
        yaw-=kick.x*.7f;pitch-=kick.z*.78f;
        in.yaw+=clamp(std::remainder(yaw-in.yaw,2*pi)*tau,-maxTurn,maxTurn);
        in.pitch+=clamp((pitch-in.pitch)*tau,-maxTurn,maxTurn);
    }
    void aimActor(int id,float height=1.33f,float tau=.15f){
        aim(g.a[id].pos,height-.49f*g.a[id].crouch(),tau);
    }
    void frame(Vec a,float y,Vec look,float h,float zoom=1,float reveal=0){
        overhead=true;
        if(!roll.take(f))return;
        auto &cam=g.a[1];auto original=cam;auto previous=g.p[1].gear;
        cam={};cam.pos=a;cam.jump=y-1.62f;
        g.p[1].gear=p.gear;
        View outer{};outer.menu=false;outer.quality=3;outer.time=v.time;
        outer.yaw=cam.yaw=az(a,look);
        outer.pitch=cam.pitch=std::atan2(elevation(look,g.bits)+h-cam.eye(g.bits),dist(a,look));
        outer.optic=true;outer.ads=1;outer.zoom=zoom;
        // The camera knows the performer's frame even before the first shot.
        roll.app.scene.handling[0]={p.kit().frame,p.shotAge,p.reload,p.reloadSpan,p.reloadCount};
        if(reveal<=0){
            roll.grab(f,g,outer,1);
            cam=original;g.p[1].gear=previous;
            return;
        }
        Sheet shoulder(roll.w,roll.h);
        if(reveal<1){
            roll.app.scene.render(g,1,outer,roll.w,roll.h);
            shoulder.take(0,0,roll.w,roll.h);
            roll.match=&shoulder;
        }
        cam=original;g.p[1].gear=previous;
        auto initial=me;me.pos=a;
        me.jump=y-1.62f;
        View inner=v;inner.yaw=outer.yaw;inner.pitch=outer.pitch;
        inner.gait.camera*=reveal;
        roll.reveal=reveal;
        roll.grab(f,g,inner,0,true);
        roll.match=nullptr;
        me=initial;
    }
    void audit(){
        path<<f<<'\t'<<xy(me.pos)<<'\t'<<me.hp<<'\t'<<int(p.kit().charge)<<'\t'<<in.yaw<<'\t'<<in.pitch<<'\t'<<me.speed<<'\t'<<p.portal.seconds();
        for(int j:{watch,second,third,ox,beast}){
            auto &a=g.a[j];
            if(a.hp>0)path<<'\t'<<j<<'@'<<xy(a.pos)<<'/'<<int(a.hp)<<':'<<g.bots[j].target<<':'<<int(a.action());
        }
        path<<'\n';
    }
    template<typename Play,typename Shoot> void play(Play move,Shoot shoot,bool hud=true) {
        const int step=roll.halfSpeed?1:2;
        for(n=0;n<total*step;n++){
            f=n/step;u=float(f)/(total-1);
            in={v.yaw,v.pitch};
            move();
            v.yaw=in.yaw;v.pitch=in.pitch;
            g.step();
            if(afterStep)afterStep();
            v.time+=tick;
            v.gait.update(me,p,in,v.yaw,tick,g.held(0));
            v.ads+=(float(in.ads)-v.ads)*(1-std::exp(-tick*19));
            v.flare=std::max(0.f,v.flare-tick*8);v.hit-=tick;
            v.hurt=std::max(0.f,v.hurt-tick*1.8f);
            if(p.hitTick && g.time+1>=p.hitTick){
                float since=(g.time+1-p.hitTick)*tick;
                v.hurt=std::max(v.hurt,(.44f+.56f*std::min(1.f,p.impact/25.f))*std::exp(-3.15f*since));
            }
            roll.sound(g,v,n);
            if(n%step==0) {
                audit();overhead=false;shoot();
                if(!overhead)roll.grab(f,g,v,0,hud);
            }
            if(me.hp<=0){std::cout<<"Cut at "<<f<<" hp "<<me.hp<<" result "<<int(p.result)<<std::endl;break;}
        }
    }
    // Repeatable rail check. Record either camera from identical inputs
    // through a last round, a dry reload, a butt strike and aimed fire.
    void railStudy(Item item,bool witness) {
        load({21.95f,293.6f},0,735);
        p.gear.active=isSidearm(item)?Holster:Sling;
        auto &arm=p.gear.arms[p.gear.active];
        arm={item,deviceReel::direction(item).parts};
        arm.parts[4]=Laser;
        arm.charge=1;
        p.gear.set(0,arm.ammo(),false,0,std::min(arm.capacity(),maxStack(arm.ammo())));
        if(!arm.valid())throw std::runtime_error("Invalid rail study loadout");
        g.appearance(0);
        v.optic=arm.zoom()>0;
        play([&]{
            in.pitch=-.064f;
            in.fire=n==19 || n==266;
            in.ads=n>=236 && n<283;
            if(n==54 && !g.command(0,{Action::Reload}))throw std::runtime_error("Dry reload rejected");
            if(n==176 && !g.command(0,{Action::Melee}))throw std::runtime_error("Strike rejected");
        },[&]{
            if(witness)frame(me.pos+Vec{-1.18f,-.87f},1.61f,me.pos+Vec{-.01f,-.385f},1.42f,1.16f);
        },false);
    }
    #include "escape.hpp"
    #include "pursuit.hpp"
    void hook(){
        load(spot(201,158),0,726);
        auto &h=g.haunt;
        h.breachAt=g.time;h.breach=spot(211.4f,158);
        play([&]{
            if(n<65)in.z=1;
            if(n<135)aim(spot(216,160.5f),.68f,.068f);
            else aim(h.breach,1.45f,.17f);
            in.fire=n>=256 && n<354;
        },[&]{
            if(take=="leap")frame(spot(208.3f-u*3,161.4f),.71f,spot(208,158),1.17f,1.02f);
        });
    }
    void docks() {
        load(spot(195.4f,160),-.07f,520);
        play([&]{
            in.z=1;
            in.sprint=n<61;
            aim(spot(227,158),1.39f,.07f);
        },[&]{
            float q=.47f*u+.53f*ease(u);
            if(take=="approach"){
                // Follow the dock lane and run an unbroken arc around her
                // right shoulder. Never jump to the far side of the runner.
                const float pass=ease(f,34,119);
                const float back=20.5f*(1-ease(f,-15,78));
                Vec cam=me.pos-front(0.f)*back+front(2.11f-1.91f*pass)*(2.86f-.72f*pass);
                const float lower=1-ease(f,-23,73);
                const float y=.89f+lower*20+.26f*ease(f,86,119);
                Vec mark=me.pos+front(0)*(5.4f*(1-ease(f,4,57)))+right(0)*(.27f*pass);
                frame(cam,y,mark,1.01f+.29f*ease(f,74,119),1.10f+.51f*ease(f,58,119));
            }else if(take=="docks"){
                frame(spot(176+q*22.5f,156+q*3),1.38f+19.8f*(1-q)*(1-q),
                    spot(199+q*9,158),1.14f,1.06f+.17f*(1-q));
            }else if(take=="hero"){
                const Vec eye=me.pos+front(.79f-.79f*q)*(4.6f-2.54f*q);
                frame(eye,.66f+.48f*q,me.pos+right(0)*.31f,1.09f+.21f*q,1.42f+.28f*q);
            }else frame(me.pos+Vec{2.14f,1.3f},1.27f,me.pos,1.2f,1.f);
        });
    }
    // Press on the body, move the cursor with the button held, and
    // release on the second long-arm slot. All feedback is the game's.
    void fieldStrip() {
        auto &app=roll.app;
        float x=ease(f,399,420),t=ease(f,425,466),away=ease(f,476,496);
        app.mx=std::lround(701+177*x-708*t+96*away);
        app.my=std::lround(256-95*x+306*t+32*std::sin(t*pi)+22*away);
        SDL_Event e{};
        e.type=SDL_EVENT_MOUSE_MOTION;
        if(n==842||n==942) {
            e.type=n==842?SDL_EVENT_MOUSE_BUTTON_DOWN:SDL_EVENT_MOUSE_BUTTON_UP;
            e.button.button=SDL_BUTTON_LEFT;e.button.clicks=1;
        }
        app.inventoryEvent(e);
        if(n==842 && app.inv.held!=Vesper)throw std::runtime_error("Vesper missing from the body");
        if(n==942 && (app.inv.held!=None || p.gear.arms[Back].frame!=Vesper))
            throw std::runtime_error("Drop failed: "+app.msg);
        if(n==942)std::cout<<"Vesper slung at "<<f<<std::endl;
    }
    void ice(){
        load(spot(196,160),.021f,628,0,Laser);
        guard(watch,spot(218.6f,158.2f),me.pos);
        guard(second,spot(227.2f,161.6f),me.pos,false);
        guard(third,spot(237,160.7f),spot(254,161.3f));
        play([&]{
            if(take=="loot" && n>=432) {
                const auto index=int(world(g.bits).sites.size());
                int k=-1;
                for(int j=index;j<int(g.loot.size());++j)
                    if(dist(g.loot[j].pos,spot(216,164))<2.8f){k=j;break;}
                if(k<0)throw std::runtime_error("Missing guard");
                const Vec target=g.loot[k].pos;
                const float range=dist(me.pos,target);
                aim(target,range>4?1.38f:.42f,.11f);
                in.z=range>1.1f;
                in.sprint=range>2.04f;
                if(range<1.26f && me.pose==0)g.command(0,{Action::Pose,1});
                if(p.opened>=0)fieldStrip();
                if(range<1.25f && p.opened<0 && in.pitch<-.36f && g.command(0,{Action::Inspect,k})) {
                    roll.app.page=Pack;
                    std::cout<<"Search "<<k<<" "<<xy(target)<<" start "<<f<<std::endl;
                }
                return;
            }
            in.z=n<101 || (n>=235 && n<324) || (n>=516 && n<607) || (n>410 && g.a[second].hp<=0 && g.a[watch].hp<=0);
            in.x=n>=120 && n<174 ? -1:n>=206 && n<252 ? 1:n>=417 && n<481 ? -1:0;
            in.sprint=n<64;
            int j=g.a[watch].hp>0?watch:g.a[second].hp>0?second:third;
            if(n<48 || g.a[j].hp<=0)aim(spot(229,157),1.72f,.052f);
            else if(n>248 && n<327)aim(spot(227,162),.56f,.048f);
            else aimActor(j,1.38f+.13f*std::sin(n*.038f),.254f);
            in.ads=(n>=58 && n<212)||(n>=357 && n<502)||(n>=614 && n<770);
            in.fire=g.a[j].hp>0 && ((n>=82 && n<168 && n%37<27)||(n>=371 && n<494 && n%39<29)||(n>=639 && n<756));
            if(n==201 || n==293)g.command(0,{Action::Pose,1});
            if(n==204||n==511)g.command(0,{Action::Reload});
        },[&]{
            if(take=="intercept"){
                const Vec a=spot(217.19f-2.68f*u,162.84f-.41f*u);
                frame(a,1.26f-.50f*u,g.a[watch].pos,1.24f,1.85f-.26f*u);
            }
            if(take=="ice-wide"){
                Vec a=spot(190+u*31,161.2f+.4f*std::sin(u*pi));
                frame(a,11.3f-10.52f*ease(u),spot(216+u*12,159.5f),1.26f,1.f+.38f*u);
            }
            if(take=="guard")frame(g.a[watch].pos+Vec{-1.35f,-1.3f},1.51f,me.pos,1.3f,1.53f);
            if(take=="charge")frame(spot(211.1f-3.1f*u,161.92f),.77f,me.pos,1.15f,1.53f);
            if(take=="pursuit")frame(spot(230-7.15f*u,157.9f),1.39f,g.a[watch].pos,1.24f,1.44f);
            if(take=="hit")frame(spot(220.5f,160.5f-2.48f*u),1.19f,g.a[second].pos,1.22f,1.51f);
        });
    }
    void cross(){
        load(spot(420,288.7f),-.66f,1646);
        guard(watch,spot(425,281.5f),spot(438,281));
        guard(second,spot(420,277),spot(434,279),false);
        guard(third,spot(417,282),spot(435,278));
        kiln(spot(437,280.2f),watch);
        play([&]{
            if(n==0)g.command(0,{Action::Pose,1});
            aimActor(ox,1.18f,.053f);
            if(in.yaw>-.78f)in.z=1;
            else if(in.yaw>-1.3f){in.z=1;in.x=1;}
            else if(in.yaw>-2.29f)in.x=1;
            else if(in.yaw>-2.94f){in.x=1;in.z=-1;}
            else in.z=-1;
        },[&]{
            const auto &a=g.a[ox];
            if(take=="ox-wide")frame(spot(453-u*34,288-7*u),14.5f-13.2f*ease(u),a.pos,1.16f,1.24f);
            if(take=="ox-low")frame(spot(427+u*3,285),.53f,a.pos,1.47f,1.42f);
            if(take=="rear")frame(spot(418-u*7,278.7f+u*.3f),1.13f,a.pos,1.27f,1.65f);
            if(take=="claw")frame(spot(414-u*7,282.7f),.64f,a.pos,1.16f,1.32f);
            if(take=="punch")frame(a.pos+Vec{4.4f,-1.5f},.97f,a.pos,1.36f,1.12f);
            if(take=="strike")frame(spot(414+u*2,284.3f),.61f,a.pos,1.14f,1.16f);
            if(take=="high")frame(spot(424-u*9,274.3f),10.2f-6*u,a.pos,1.14f,1.57f);
            if(take=="side")frame(me.pos+Vec{2.85f,-1.6f},1.34f,me.pos+Vec{-2.07f,-.56f},1.04f,1.16f);
            if(take=="chase")frame(me.pos+Vec{2.29f,1.8f},1.78f,me.pos+Vec{-2.7f,-1},1.22f,1.25f);
            if(take=="pincer")frame(spot(405-7*u,282+2*u),1.47f,a.pos,1.32f,1.4f);
            if(take=="hunted")frame(spot(401.5f-4*u,275.14f),1.5f,a.pos,1.51f,1.67f);
            if(take=="back")frame(spot(401+9*u,284.7f),1.26f,a.pos,1.3f,1.15f);
            if(take=="crane")frame(spot(409-7*u,290-4*u),8.9f-6.1f*u,(a.pos+g.a[watch].pos)*.5f,1.24f,1.22f);
            if(take=="fence")frame(me.pos+Vec{-1.63f,-2.04f},.89f,me.pos+Vec{-.04f,1.f},1.04f,1.24f);
            if(take=="reverse")frame(me.pos+Vec{-1.6f,-3.74f},1.55f,me.pos+Vec{-2.4f,3.42f},1.23f,1.29f);
            if(take=="clash")frame(spot(423,284.1f),1.44f,a.pos,1.35f,1.2f);
        });
    }
};
