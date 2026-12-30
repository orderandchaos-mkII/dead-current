#include "render.hpp"

namespace dc {
namespace {
// A pressure pulse can reveal motion through one thin obstruction. Reject
// underground paths, different floors, separated walls and thick structures.
bool echoPath(Ray path,WorldState bits) {
    if(std::abs(path.h-path.y)>2.45f || path.terrainHit(bits)<1)return false;
    float from=1,to=0,total=dist(path.a,path.b);
    bool stop=false;
    auto wall=[&](const Block &b) {
        float lo,hi;
        if(!path.intersectWorld(b,bits,lo,hi))return false;
        if(b.deck() || b.stair()){stop=true;return true;}
        from=std::min(from,lo);
        to=std::max(to,hi);
        stop=(to-from)*total>.86f;
        return stop;
    };
    spatial(bits).trace(path.a,path.b,false,wall);
    if(stop)return false;
    const auto &doors=world(bits).barriers();
    for(int i=0;i<int(doors.size());++i)
        if(gateContact(bits,i,doors[i],wall))return false;
    return !stop && to>from;
}
} // namespace
void Renderer::drawEcho(const Game &g,int viewer,V3 camera) {
    const auto &runner=g.a[viewer];
    const int left=g.p[viewer].diet.left(Benefit::Echo);
    const int age=(240-left%240)%240;
    // The picture freezes at the pulse. Turning or changing weapon cannot
    // resample a mover between pulses. Discard late packets for old echoes.
    const int at=g.time-age;
    auto &e=echoImage;
    if(!left || age>=79)return;
    if(e.round!=g.round || e.tick!=at || e.viewer!=viewer) {
        e.mesh.clear();e.round=g.round;e.tick=at;e.viewer=viewer;
        if(age>14)return;
        const Vec from{camera.x,camera.z};
        std::array<int,4> chosen{};
        int count=0;
        for(int j=0;j<actors;++j) {
            const auto &a=g.a[j];
            if(a.hp<=0 || a.fall.active() || a.speed<.64f || runner.allied(a))continue;
            float d=dist(from,a.pos);
            if(d>16 || !echoPath({from,a.pos,camera.y,a.eye(g.bits)-.19f},g.bits))continue;
            int k=0;
            while(k<count && dist(from,g.a[chosen[k]].pos)<=d)++k;
            if(k>=int(chosen.size()))continue;
            if(count<int(chosen.size()))++count;
            for(int n=count-1;n>k;--n)chosen[n]=chosen[n-1];
            chosen[k]=j;
        }
        for(int n=0;n<count;++n) {
            int j=chosen[n];
            const auto &a=g.a[j];
            const auto start=data.size();
            // Freeze actual posed silhouettes, at distant mesh detail.
            actor(a,g.time*tick,a.pos+Vec{0,36},&g.bits,&rigs[j]);
            float y=a.floor(g.bits);
            for(size_t k=start;k<data.size();++k)data[k].p.y+=y;
        }
        e.mesh.swap(data);
    }
    if(e.mesh.empty())return;
    data=e.mesh;
    float gain=1.f-HeavePose::ease(float(age),25.f,79.f);
    for(auto &v:data)v.c.x=gain;
    // Hidden pixels only. Do not touch scene depth or write through the
    // weapon. The dither pattern is independent of triangle overdraw.
    glDepthMask(GL_FALSE);
    glDepthFunc(GL_GREATER);
    glUniform1i(u.mode,8);
    flush();
    glUniform1i(u.mode,0);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
}
} // namespace dc
