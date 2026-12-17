#pragma once
#include "visitor-pose.hpp"

// Shoot one continuous push and one detail insert per creature. The actor
// gets its own pass in the outline buffer for the holdout matte on the
// split-colour titles. The colour pass includes the game's ink and bloom.
namespace dc::seven {
struct Cast {
    Visitor kind;
    float side, face, height, focal, close, detail;
    Gesture motion;
};
constexpr Cast cast[]{
    {Visitor::Listener,  1, .01f, .67f, 1.98f, 1.53f, 3.10f,Gesture::Coil},
    {Visitor::Hart,     -1,-.53f, .65f, 1.74f, 1.71f, 4.16f,Gesture::Challenge},
    {Visitor::Porter,    1, .28f, .60f, 1.91f, 1.79f, 3.91f,Gesture::Challenge},
    {Visitor::Bell,      1, .10f, .621f, 1.89f, 1.77f, 5.08f,Gesture::Coil},
    {Visitor::Moth,     -1,-.18f, .54f, 1.46f, 1.66f, 4.84f,Gesture::Challenge},
    {Visitor::Negative, -1,-.26f, .64f, 2.12f, 2.26f, 4.53f,Gesture::Challenge},
};

inline V3 focus(const Actor &v,float time,WorldState bits) {
    VisitorPose p(profile(v.visitor()).folio,time);
    p.sample(v);
    p.shelter(v,bits);
    switch(v.visitor()) {
    case Visitor::Listener: return p.listenerJoints().neck.at(0,.012f,.319f);
    case Visitor::Hart: return p.hartJoints().face.at(.046f,.066f,.115f);
    case Visitor::Porter: return p.porterJoints().hood.at(-.08f,.025f,.49f);
    case Visitor::Bell: return p.bellJoints().clapper.at(0,.02f,.156f);
    case Visitor::Moth: return p.mothJoints().light;
    case Visitor::Negative: return p.negativeJoints().lens.at(0,0,.20f);
    default: throw std::runtime_error("Missing lens mark");
    }
}
// Preserve the original projection for an actor-only silhouette. Both
// a Visitor and the Choir can be filmed without including the scenery.
template<class Draw>
void silhouette(Renderer &r,const View &cam,int w,int h,const string &path,Draw draw) {
    glBindFramebuffer(GL_FRAMEBUFFER,r.fbo);
    glUseProgram(r.program);
    for(int j=1;j>=0;j--) {
        glActiveTexture(GL_TEXTURE0+j);
        glBindTexture(GL_TEXTURE_2D,r.textures[j]);
    }
    glUniform1i(r.u.mode,0);
    float lens=1.47f*cam.zoom;
    glUniform2f(r.u.lens,lens*h/w,lens);
    glClearColor(0,0,0,0);
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    r.bind(r.stream);
    draw();
    r.flush();
    glDisable(GL_DEPTH_TEST);
    Sheet mask(w,h);
    mask.take(0,0,w,h);
    glBindFramebuffer(GL_FRAMEBUFFER,0);
    for(size_t p=0;p<mask.pixels.size();p+=4) {
        uint8_t a=mask.pixels[p+3] || mask.pixels[p] || mask.pixels[p+1] || mask.pixels[p+2]?255:0;
        mask.pixels[p]=mask.pixels[p+1]=mask.pixels[p+2]=a;
        mask.pixels[p+3]=255;
    }
    glClearColor(0,0,0,1);
    mask.save(path+"-matte");
}

#include "contact.inc"
#include "choir.inc"
inline void capture(App &app,int argc,char **argv,int w) {
    const int h=w*9/16;
    const string mode=argv[5];
    const bool full=mode=="shoot";
    bool action=mode=="contact" || mode=="rush" || mode=="test";
    if(!full && !action && mode!="keys")throw std::runtime_error("Unknown seven camera roll");
    auto &g=app.game;
    if(argc<=6 || std::strchr(argv[6],'9')) choirRoll(app,argv[2],w,h,mode,action);
    for(auto x:cast) {
        const int i=int(x.kind);
        if(argc>6 && !std::strchr(argv[6],char('0'+i)))continue;
        if(action) {contact(app,i,string(argv[2]),w,h,mode);continue;}
        auto &spec=profile(x.kind);
        const float start=plateSite(g,i);
        g.beacons={};g.haunt={};g.bolts={};g.p[0].exits=0;
        auto &v=g.a[firstVisitor];auto &eye=g.a[0];
        auto mark=v.pos;
        float range=dist(v.pos,eye.pos);
        const int clock=g.time;
        if(!g.p[0].kit().zoom())throw std::runtime_error("Portrait needs a zoom lens");
        for(int f=0;f<36;++f) {
            if(!full && f!=0 && f!=9 && f!=19 && f!=20 && f!=28 && f!=35)continue;
            bool detail=f>=20;
            float u=detail?(f-20)/15.f:f/19.f;
            float s=Haunting::curve(u);
            float pan=start+x.side*(detail?-.20f+.36f*s:.30f*(1-u));
            float radius=range*(detail?.813f-.08f*u:1.f-.088f*u);
            if(x.kind==Visitor::Negative && !detail)radius*=.902f+.098f*u;
            eye.pos=mark+front(pan)*radius;
            float level=detail?x.close-.42f+.34f*u:1.34f-.57f*u;
            if(x.kind==Visitor::Bell && !detail){level+=.88f*u;radius*=1-.16f*s;}
            float at=detail?x.close:spec.height*(.49f+(x.height-.49f)*s);
            eye.jump=level-1.62f;
            g.time=clock+int(2.5f*f);
            v.yaw=start+x.face+x.side*(detail?-.18f*(1-s):.85f*(1-s));
            v.animate(x.motion,detail?.48f+.34f*u:.02f+.59f*u);
            if(x.kind==Visitor::Moth)v.stride=uint8_t(8+31*s);
            View cam{};
            cam.time=g.time*tick;cam.quality=3;cam.menu=false;cam.ads=1;
            cam.zoom=detail?x.detail*(.88f+.16f*u):1.18f+(x.focal-1.18f)*s;
            Vec aim=mark;
            if(detail) {
                V3 joint=focus(v,cam.time,g.bits);
                aim=aim+front(v.yaw)*joint.z-right(v.yaw)*joint.x;
                at=joint.y;
            }
            Vec d=aim-eye.pos;
            cam.yaw=eye.yaw=std::atan2(d.x,-d.z);
            cam.pitch=std::atan2(elevation(mark,g.bits)+at-eye.eye(g.bits),d.len());
            app.scene.render(g,0,cam,w,h);
            Sheet print(w,h);
            print.take(0,0,w,h);
            std::string path=argv[2]+std::to_string(i)+"-"+std::to_string(100+f);
            if(f==19) silhouette(app.scene,cam,w,h,path,[&]{
                app.scene.visitor(v,cam.time,eye.pos,nullptr,g.bits);
            });
            print.save(path);
        }
    }
}
} // namespace dc::seven
