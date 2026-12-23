#pragma once
#include "cut.hpp"

// One orthographic square camera per attack. Bound each full turn once
// to keep the feet and the tip of the longest wing in the composition.
namespace dc::seven {
inline void rollcall(App &app,string path,int size,const string &mode) {
    if(mode!="square" && mode!="square-keys")throw std::runtime_error("Unknown cast take");
    auto &r=app.scene;
    glActiveTexture(GL_TEXTURE0);
    r.resize(1440,1440);
    r.displayWidth=r.displayHeight=size;
    Sheet image(size,size);
    int i=0;
    for(auto shot:warnings::lineup) {
        const auto &s=turntable::roster[shot.slot];
        if(s.group!=turntable::Horror || turntable::capitals(s.label)!=shot.name)
            throw std::runtime_error("Cast order changed");
        auto spin=[&](int f){
            float u=f/35.f;
            if(s.style==16)return .23f-.48f*u;
            return -(s.angle+.48f-.86f*u)*(i%2?-1:1);
        };
        turntable::Bounds b;
        for(int f=0;f<36;f++){
            turntable::pose(app,s,shot.start+f);
            float a=spin(f),c=std::cos(a),d=std::sin(a);
            for(const auto &v:r.data)b.take(turntable::lift(turntable::Plate::yaw(v.p,c,d)));
        }
        const float scale=std::min(1.50f/(b.hi-b.lo),1.84f/(b.right-b.left))/r.previewLens;
        const float z=std::min(scale,1.91f/b.z);
        for(int f=0;f<36;f++){
            if(mode=="square-keys" && f!=0 && f!=12 && f!=24 && f!=35)continue;
            turntable::pose(app,s,shot.start+f);
            float a=spin(f),c=std::cos(a),d=std::sin(a);
            float frame=scale*(.95f+.05f*turntable::ease(f/24.f));
            for(auto &v:r.data){
                auto p=turntable::lift(turntable::Plate::yaw(v.p,c,d));
                v.p={(p.x-.5f*(b.left+b.right))*frame,
                     1.04f+.199f/r.previewLens+(p.y-.5f*(b.lo+b.hi))*frame,p.z*z};
                v.n=turntable::lift(turntable::Plate::yaw(v.n,c,d));
            }
            // The archive discards its empty pixels. Reserve one exact RGB
            // value outside the game palette so the print can lay in ink.
            glBindFramebuffer(GL_FRAMEBUFFER,0);
            glClearColor(0,1,0,1);
            glClear(GL_COLOR_BUFFER_BIT);
            glUseProgram(r.program);
            glUniform1f(r.u.time,(shot.start+f)/30.f);
            r.previewMesh(0,0,720,720);
            image.take(0,0,size,size);
            image.save(path+turntable::digits(1000+i*36+f));
        }
        ++i;
    }
}
} // namespace dc::seven
