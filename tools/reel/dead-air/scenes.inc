// One player from signing with Mara to delivering the recording. We restage
// the intervening journey, but keep the contract, cargo and actual crossing.
void Roll::job(){
    stage();
    const auto &spot=world(g.bits).sites[jobs[0].site];
    a.pos=spot;a.yaw=v.yaw=bearing(a.pos,spot.display());v.pitch=-.71f;
    in={v.yaw,v.pitch};
    check(g.command(0,{Action::Inspect,0}),"Cannot inspect the Exchange log");
    for(int t=0;p.searchUntil&&t<2000;++t)g.step();
    check(p.opened==0&&app.store()&&(*app.store())[Recording],"Missing recording");
    g.events.clear();g.effects.clear();app.page=Pack;
    InventoryLayout layout(app.ui.w);
    Bounds b=layout.storage(app.store()->anchor(Recording),0);
    const int slot=readyCount+2;
    Bounds target=layout.carried(slot);
    log<<"case "<<spot.x<<" "<<spot.z<<" from "<<b.x<<" "<<b.y<<" to "<<target.x<<" "<<target.y<<'\n';
    const Slot source{Place::Store,Recording};
    for(int n=0;n<180;n++){
        const float t=ease(n,39,103),hover=ease(n,0,27),end=ease(n,120,157);
        app.mx=int(b.x+26+(target.x-b.x)*t-102*(1-hover)+31*end);
        app.my=int(b.y+24+(target.y-b.y)*t+165*(1-hover)-23*std::sin(t*pi)+68*end);
        if(n==37){
            app.inv.chosen=app.inv.source=source;
            app.inv.selected=app.inv.held=Recording;app.inv.dragging=true;
        }
        if(n==106){
            check(g.command(0,{Action::Move,Recording,p.opened,source,{Place::Cell,slot}}),"Transfer failed");
            app.inv={};
            check(p.gear.count(Recording)&&(p.found&1),"Not carrying the tape");
            log<<n<<" recovered recording\n";
        }
        move(n);
        print("kit",n,v,0,true);
    }
    check(g.command(0,{Action::Close}),"Cannot close case");app.page=Raid;
    // Set up on a straight approach with the eclipse behind Dust Lane.
    const int gate=0;
    const auto &exit=world(g.bits).exits[gate];
    p.exits=(1<<gate)|2;
    Vec hold=returnTest::approach(exit,g.bits);
    const Vec back=(hold-exit)*(1.f/dist(hold,exit));
    a.pos=exit+back*9.6f;
    a.yaw=v.yaw=bearing(hold,exit);
    float yaw=v.yaw;
    v.gait={};v.pitch=.036f;
    g.time=limit-580;g.effects.clear();g.events.clear();
    int first=-1,opened=-1,jump=-1,done=-1;
    for(int n=0;n<510;++n){
        int k=180+n;
        float d=dist(a.pos,exit);
        in={yaw,.041f-.163f*ease(n,20,95)+.105f*ease(n,245,321)};
        in.z=d>2.25f || (opened>=0&&n>=opened+34);
        in.sprint=d>3.7f;
        if(d<.84f && jump<0){
            check(g.command(0,{Action::Jump}),"Jump refused");jump=n;
        }
        move(k);
        if(first<0&&p.portal.ticks)first=n;
        if(opened<0&&p.portal.open())opened=n;
        if(p.result){done=n;break;}
        if(!(n%15))log<<"approach "<<n<<" d "<<d<<" ticks "<<int(p.portal.ticks)<<" hp "<<a.hp<<'\n';
        const float t=ease(n,-23,111),s=ease(n,194,374);
        Vec side=right(yaw);
        exterior("high",n,exit+back*(15.6f-7.8f*t)+side*(6.55f-5.9f*t),9.11f-7.56f*t,
                 a.pos*.6f+Vec(exit)*.4f,1.07f,1.28f+.18f*t);
        exterior("circle",n,exit+back*(5.95f-2.97f*s)+side*(2.45f+1.74f*s),.68f+.59f*s,
                 exit+back*.8f,1.41f+.12f*s,1.22f-.17f*s);
        exterior("leap",n,exit+back*2.81f-side*4.02f,.58f,exit+back*.91f,1.19f+.31f*s,w<h?1.105f:1.23f);
        print("hud",n,v,0,true);
        print("through",n,v);
    }
    log<<"charge "<<first<<" open "<<opened<<" jump "<<jump<<" extracted "<<done<<'\n';
    check(p.result==1&&g.user[0].secured==1&&p.completed==1&&opened-first==239&&jump>=opened,
          "Did not extract with the contract");
    check(g.command(0,{Action::Deliver,0,0})&&g.user[0].done==1&&g.user[0].stash[Credits]==340,"Delivery failed");
    log<<"Mara paid 140 CR\n";
}
void Roll::run(){
    stage(2,false,0);
    const auto door=world(g.bits).doors[1];
    float start=1.5f;while(start<18&&!blocked(door+Vec{start+.2f,0},g.bits,.5f))start+=.1f; a.pos=door+Vec{start,0};a.yaw=v.yaw=-pi*.5f;
    p.exits=3;int opened=-1;
    for(int n=0;n<310;n++){
        const float t=ease(n,-21,108);
        const float gap=a.pos.x-door.x;
        in={-pi*.5f,.196f-.245f*ease(n,39,114)};
        if(gap>1.67f||(opened>=0&&n>opened+19))in.z=1;
        in.sprint=gap>3.85f;
        if(gap<1.83f&&opened<0 &&g.command(0,{Action::Door,1}))opened=n;
        move(n);
        if(n%15==0)log<<n<<" "<<a.pos.x<<" "<<a.pos.z<<" gap "<<gap<<" opened "<<opened<<"\n";
        Vec dir=front(in.yaw),side=right(in.yaw);
        exterior("track",n,a.pos-dir*(5.31f-3.26f*t)+side*(2.51f-1.42f*t),4.3f-3.46f*t,
                 a.pos+dir*1.52f,1.19f+.21f*t,1.21f);
        exterior("face",n,a.pos+dir*(2.9f-.69f*t)+side*(1.37f-.95f*t),.62f+.85f*t,
                 a.pos,1.29f+.13f*t,1.96f+.28f*t);
        print("in",n,v);
        app.showExits=true;app.watchHold=1;
        print("clock",n,v,0,true);
    }
    check(opened>0&&a.pos.x<door.x-3,"Door or approach blocked");
    log<<"door "<<opened<<" end "<<a.pos.x<<'\n';
}
void Roll::bench(){
    stage();a.pos={16.99f,-38.42f};v.yaw=bearing(a.pos,{13.84f,-35.73f});v.pitch=-.058f;
    const Kit kit=p.kit();check(kit.valid(),"Bench load");
    v.cleanPlate=true;
    r.render(g,0,v,w,h);
    for(int n=0;n<180;++n){
        if(!wanted("parts",n))continue;
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        glClearColor(0,0,0,0);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        DeviceInspection d;
        d.yaw=-1.04f+1.75f*ease(n,-18,163);
        d.pitch=.28f-.48f*ease(n,0,118);
        d.spread=ease(n,6,35)*(1-ease(n,84,110));
        d.zoom=.916f+.28f*(1-ease(n,-14,31))+.21f*ease(n,116,162);
        r.devicePreview(kit,d,0,0,1280,720,-1);
        plate.take(0,0,w,h);
        int visible=0;
        for(size_t i=3;i<plate.pixels.size();i+=4)visible+=plate.pixels[i]>0;
        check(visible>w*h/48 && visible<w*h*.65f,"Lost the workbench alpha");
        string path=file("parts",n);
        plate.save(path+".part");
        fs::rename(path+".part.png",path);
    }
}
#include "action.inc"
void Roll::play(){
    if(scene.rfind("fall-",0)==0)return strike();
    if(scene=="choir"||scene=="hart"||scene=="moth"||scene=="bell")return encounter();
    for(auto &s:livefire::scenes)if(scene==s.name)return action();
    if(scene=="job")return job();
    if(scene=="run")return run();
    if(scene=="bench")return bench();
    location();
}
