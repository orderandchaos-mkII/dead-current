#pragma once
#include "visitor-pose.hpp"
#include "choir-pose.hpp"
#include "cover_timing.hpp"
#include <fstream>

// Only the introductions are posed. Action uses a second client as a
// camera and the same 60 Hz host, animation, damage and effects as a raid.
namespace dc::seven {
struct Lane {
    int id, district, coat;
    Vec mark;
    float bearing, gap; // eighths of pi, metres
    float side, swing, radius, height, focus;
    float face, portrait, lift;
    float angle() const {return bearing*pi/8;}
    bool choir() const {return id==9;} // the Choir isn't a Visitor
};
constexpr Lane crew[]{
    {2,0,4,{-66,168.6f},12,6.69f, .94f,-.06f,4.25f, .69f,1.46f,  .33f,3.62f,1.73f},
    {1,1,1,{-54,12},    6,4.56f,  .94f, .23f,4.10f,1.55f,1.31f,  .10f,3.06f,1.55f},
    {3,0,2,{-17,126},  12,4.72f, 1.19f, .32f,4.37f, .82f,1.52f,  .31f,3.33f,1.81f},
    {4,2,3,{-10.36f,-36},4,6.1f,  .75f, .26f,5.09f,2.42f,1.42f,  .12f,3.54f,1.75f},
    {7,2,3,{38.5f,-22.7f},6,4.6f,1.14f,-.20f,4.28f,3.62f,1.27f, -.19f,3.8f, 2.13f},
    {5,1,4,{-36,113},   0,6.3f,  1.12f,-.20f,5.39f,1.72f,1.67f,  .08f,3.73f,1.81f},
    {9,2,1,{0,-7.8f},   8,9.6f,  1.18f, .21f,6.57f,1.09f,2.17f,  .08f,5.17f,3.04f}
};
inline void stage(Game &g,const Lane &l,int now=800) {
    g=Game(1986);
    g.selectDistrict(l.district);
    if(!g.command(0,{Action::Deploy}) || g.bits.district!=l.district)
        throw std::runtime_error("Could not stage district");
    for(int j=clients;j<actors;j++){g.a[j]={};g.bots[j]={};}
    g.time=now;g.round=501+l.id;g.night=false;
    g.encounter={};g.events.clear();g.effects.clear();g.haunt={};g.choir={};g.pursuit={};
    g.invocation={};g.beacons={};g.bolts={};
    g.nextRival=g.relief.checkAt=g.relief.horrorAt=g.relief.waveAt=g.relief.musterAt=limit;
    g.loot.resize(world(g.bits).sites.size());
    for(auto &box:g.loot)box.pos={-98,-98};
    auto &p=g.a[0];
    const Vec dir=front(l.angle());
    p.pos=l.mark+dir*l.gap;
    p.yaw=g.input[0].yaw=l.angle()+pi;
    p.look=uint8_t(l.coat<<4);
    g.p[0].torch=0;
    if(l.id==5 || l.id==7){g.p[0].torch=1;p.look|=8;}
    if(l.choir()) {
        auto &c=g.choir;auto &h=g.pursuit;
        g.haunt.choirAt=1;
        c.health=Choir::strength;c.stage=Choir::Hunt;c.since=g.time;
        c.origin=c.pos=l.mark;c.bearing=int16_t(std::atan2(dir.x,dir.z)*10000);
        h.quarry=0;h.seen=g.time;h.goal=p.pos;h.visible=true;
        h.swingAt=h.rushAt=g.time+34;h.singAt=g.time+4;
    } else {
        auto &v=g.a[firstVisitor];auto &b=g.bots[firstVisitor];
        v.pos=l.mark;v.hp=255;v.yaw=l.angle();v.faction=2;v.look=uint8_t(8|(l.id<<4));
        v.animate(Gesture::Rest,0);
        g.encounter[0].start=b.home=b.goal=v.pos;
        g.encounter[0].nextCall=g.time+360;b.until=g.time+420;
    }
}
struct Camera {
    App &app;
    string path;
    int w,h;
    bool proof;
    std::ostream *raw=nullptr;
    bool tall() const {return w<h;}
    // A second draw from the exact same view lets the title ink follow
    // each moving silhouette, right down to the wires and fine spines.
    void matte(const View &cam,const string &name) {
        auto &r=app.scene;auto &g=app.game;
        glBindFramebuffer(GL_FRAMEBUFFER,r.fbo);
        glViewport(0,0,w,h);
        glUseProgram(r.program);
        for(int i=1;i>=0;--i){
            glActiveTexture(GL_TEXTURE0+i);
            glBindTexture(GL_TEXTURE_2D,r.textures[i]);
        }
        glUniform1i(r.u.mode,3);
        float lens=1.47f*cam.zoom;
        glUniform2f(r.u.lens,lens*h/w,lens);
        glClearColor(0,0,0,0);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        r.bind(r.stream);
        if(g.choir.present())r.horrors(g,g.a[1].pos);
        else {
            const auto &v=g.a[firstVisitor];
            r.visitor(v,cam.time,g.a[1].pos,nullptr,g.bits);
            for(auto &vertex:r.data)vertex.p.y+=v.floor(g.bits);
        }
        r.flush();
        glDisable(GL_DEPTH_TEST);
        Sheet mask(w,h);mask.take(0,0,w,h);
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        glClearColor(0,0,0,1);
        for(int i=0;i<w*h;i++){
            auto *p=mask.pixels.data()+i*4;
            mask.pixels[i]=(p[0]||p[1]||p[2]||p[3])?255:0;
        }
        png_image img{};
        img.version=PNG_IMAGE_VERSION;img.width=w;img.height=h;img.format=PNG_FORMAT_GRAY;
        if(!png_image_write_to_file(&img,(name+"-matte.png").c_str(),0,mask.pixels.data(),-w,nullptr))
            throw std::runtime_error(img.message);
    }
    void shoot(int n,Vec aim,Vec from,float level,float at,float zoom,float offset=0,bool captive=false) {
        auto &g=app.game;
        View cam{};
        cam.time=g.time*tick;cam.menu=false;cam.quality=View::Ultra;cam.cleanPlate=true;
        if(captive)cam.yaw=g.a[0].yaw;
        else {
            auto &eye=g.a[1];
            eye.pos=from;eye.jump=level+elevation(aim,g.bits)-elevation(from,g.bits)-1.62f;
            Vec d=aim-from;
            cam.zoom=zoom;cam.ads=1;
            cam.yaw=eye.yaw=std::atan2(d.x,-d.z)-std::atan(offset*w/(1.47f*zoom*h));
            cam.pitch=std::atan2(elevation(aim,g.bits)+at-eye.eye(g.bits),d.len());
        }
        draw(n,cam,captive?0:1);
    }
    void draw(int n,View cam,int viewer) {
        app.scene.render(app.game,viewer,cam,w,h);
        Sheet frame(w,h);frame.take(0,0,w,h);
        if(raw) {
            // Retain GL row order. The encoder flips it as it converts to YUV.
            raw->write(reinterpret_cast<const char*>(frame.pixels.data()),frame.pixels.size());
            if(!*raw)throw std::runtime_error("Camera write failed: "+path);
            return;
        }
        const string name=path+std::to_string(n+100);
        frame.save(name);
        if(n<48)matte(cam,name);
    }
};
#include "choir.inc"
#include "contact.inc"
#include "coverage.inc"
#include "escape.inc"

#include "covers.inc"
#include "inserts.inc"

inline void portrait(Camera &camera,const Lane &l) {
    auto &g=camera.app.game;
    auto &v=g.a[firstVisitor];
    g.a[0].hp=0;
    const bool tall=camera.tall();
    const int start=g.time;
    // Numbers 48..59 are macro inserts in the cold open.
    for(int f=0;f<(l.id==2 || l.id==7 || l.choir()?60:48);f++){
        if(camera.proof && f!=0 && f!=24 && f!=47 && f!=55)continue;
        const bool detail=f>=48;
        float u=detail?(f-48)/11.f:f/47.f;
        float t=Haunting::curve(u);
        g.time=start+2*f;
        const float turn=l.face<0?-1.f:1.f;
        const float pan=l.angle()+turn*(detail?.13f*(1-t):.24f*(1-u));
        float radius=l.portrait*(1.f-.104f*t);
        float level=.89f+.44f*(1-u),aim=l.lift+.13f*t;
        float zoom=1.29f+.27f*t;
        Vec mark=l.mark;
        if(l.choir())wakeChoir(g,l,t,detail,aim,level,zoom);
        else {
            v.yaw=l.angle()+l.face+turn*(detail?-.15f:.46f*(1-t));
            v.animate(l.id==1 || l.id==4?Gesture::Coil:Gesture::Challenge,.065f+.73f*t);
            if(l.id==5) {
                v.stride=uint8_t(32+31*t);
                v.jump=.32f+.82f*t;
                aim+=v.jump;level+=.46f*v.jump;
            }
            if(detail) {
                VisitorPose pose(profile(v.visitor()).folio,g.time*tick);
                pose.sample(v);pose.shelter(v,g.bits);
                V3 p=l.id==2?pose.hartJoints().face.at(0,0,.07f):pose.negativeJoints().lens.at(0,0,.15f);
                p=pose.posture(p);
                mark=mark+front(v.yaw)*p.z-right(v.yaw)*p.x;
                level=aim=p.y;
                zoom=3.87f+.77f*u;
            }
        }
        if(tall && !detail){zoom*=l.id==5?.59f:l.choir()?.67f:.78f;aim-=.48f;}
        float shift=tall?0:.37f;
        if(l.id==2)shift=tall?.19f:.42f;
        if(l.id==7)shift=tall?-.09f:.33f;
        camera.shoot(f,mark,l.mark+front(pan)*radius,level,aim,zoom,detail?0:shift);
    }
}
inline void capture(App &app,int argc,char **argv,int size) {
    const string mode=argv[5];
    if(mode=="inserts" || mode=="insert-keys"){
        inserts(app,argv[2],size,mode=="insert-keys",argc>6?argv[6]:"028");
        return;
    }
    if(mode=="escape" || mode=="escape-keys") {
        Camera lens{app,string(argv[2])+"run-",size,size*9/16,mode=="escape-keys"};
        escape(lens);
        return;
    }
    bool tall=mode=="tall" || mode=="tall-keys";
    bool angles=mode=="angles" || mode=="angle-keys" || mode=="angle-test";
    bool titles=mode=="portrait" || mode=="portrait-keys" || mode=="portrait-test";
    bool proof=mode=="keys" || mode=="tall-keys" || mode=="angle-keys" || mode=="portrait-keys";
    if(!tall && !angles && !titles && !proof && mode!="wide" && mode!="test")throw std::runtime_error("Unknown seven camera roll");
    for(const auto &l:crew) {
        if(argc>6 && !std::strchr(argv[6],char('0'+l.id)))continue;
        Camera camera{app,argv[2]+std::to_string(l.id)+"-",tall?size*9/16:size,tall?size:size*9/16,proof};
        Lane take=l;
        if(angles || titles){
            unit::place(app.game,take);
            if(argc>8){
                if(string(argv[8])!="night")throw std::runtime_error("Expected night after the camera letters");
                auto &g=app.game;
                g.night=true;
                g.p[0].vision=g.p[1].vision=0;
                // The Hart already has two practicals on the kerb.
                if(l.id!=2){g.p[0].torch=1;g.a[0].look|=8;}
                // The street lamp and the raider's torch both die when
                // the Moth dives. A dropped chemical light survives.
                if(take.id==5)g.beacons[0]={g.a[0].pos-front(take.angle())*.81f
                                          -right(take.angle())*1.06f,g.time+410,Glowstick};
            }
            app.scene.fxRound=-1;
            if(titles)cover(camera,take,mode=="portrait-test");
            else coverage(camera,take,argc>7?argv[7]:"",mode=="angle-test");
            continue;
        }
        if(l.id==2)hartStreet(app.game,take);
        else {
            // Keep the runner on the Moth's side of the Breakwater fence.
            if(l.id==5 && !clear(l.mark,l.mark+front(l.angle())*l.gap,{0,uint8_t(l.district)}))
                take.mark={-35.5f,117.7f};
            stage(app.game,take);
        }
        app.scene.fxRound=-1;
        contact(camera,take,mode=="test");
        if(mode!="test" && !(argc>7 && string(argv[7])=="action")){
            stage(app.game,l);
            app.scene.fxRound=-1;
            portrait(camera,l);
        }
    }
}
} // namespace dc::seven
