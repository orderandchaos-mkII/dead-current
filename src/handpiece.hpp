#pragma once
#include "sculpt.hpp"

namespace dc {
inline void handsetGrip(Sculpt &s,V3 a,V3 b,V3 facing,Color plastic,bool detail) {
    const float scale=std::sqrt((b.x-a.x)*(b.x-a.x)+(b.y-a.y)*(b.y-a.y)+(b.z-a.z)*(b.z-a.z))/.226f;
    const V3 stem=Sculpt::unit(b-a),across=Sculpt::unit(Sculpt::cross(stem,facing));
    const V3 n=Sculpt::cross(across,stem);
    V3 start=a-n*(.026f*scale),end=b-n*(.026f*scale);
    s.section(start,end,.019f*scale,.019f*scale,1.12f,plastic,detail?7:5,3);
    for(int sign:{-1,1}) {
        V3 p=sign==1?b:a;
        V3 socket=p-n*(.022f*scale);
        s.section(socket-stem*(.036f*sign*scale),socket,.02f*scale,.031f*scale,1,plastic,detail?6:4,2);
        V3 bell=p+n*(.029f*scale);
        s.section(socket-n*(.021f*scale),p,.029f*scale,.037f*scale,1,plastic*.81f,detail?8:5,1);
        if(!detail) {
            s.section(p,bell,.037f*scale,.042f*scale,1,plastic,5,2);
            continue;
        }
        s.section(p,bell,.037f*scale,.042f*scale,1,plastic,8);
        s.section(bell,bell+n*(.005f*scale),.042f*scale,.038f*scale,1,ink,8,2);
        s.section(bell+n*(.005f*scale),bell+n*(.008f*scale),.034f*scale,.033f*scale,1,plastic,8,2);
        // Perforations read as ink spots, even on the held receiver.
        V3 sx=across*(.004f*scale),sy=stem*(.004f*scale);
        for(int i=0;i<8;i++) {
            float theta=(2*pi/7)*i;
            V3 hole=bell+(across*std::sin(theta)+stem*std::cos(theta))*(i==7?0:.017f*scale)+n*(.0081f*scale);
            s.strip(hole+sx,hole+sy,hole-sx,hole-sy,n,ink);
        }
    }
}
inline void phoneCord(Sculpt &s,V3 a,V3 b,float slack,Color color,int loops,float ripple=0) {
    V3 delta=b-a;
    V3 tangent=Sculpt::unit(delta);
    V3 x=Sculpt::unit(Sculpt::cross(tangent,std::abs(tangent.y)>.84f?V3{1,0,0}:V3{0,1,0}));
    V3 z=Sculpt::cross(x,tangent);
    const int count=loops?loops*4:9;
    auto centre=[&](int j) {
        if(j==0)return a;
        if(j==count)return b;
        float u=float(j)/count,theta=u*2*pi*loops;
        V3 next=a+delta*u+V3{0,-slack*4*u*(1-u),0};
        next=next+x*(std::sin(ripple-7*u)*.041f*slack*std::sin(pi*u));
        if(loops)next=next+(x*std::sin(theta)+z*std::cos(theta))*.011f;
        return next;
    };
    // Keep the same three rim vertices on both sides of each bend.
    // Restarting a cylinder at every quarter turn leaves pinholes in the coil.
    V3 last=a,p=a,next=centre(1),side=x,prior[3]{};
    for(int j=0;j<=count;++j) {
        V3 following=j==count?next:centre(std::min(j+2,count));
        V3 axis=Sculpt::unit(next-last);
        V3 normal=Sculpt::cross(axis,side);
        if(normal.x*normal.x+normal.y*normal.y+normal.z*normal.z<.0001f)
            normal=Sculpt::cross(axis,std::abs(axis.y)<.89f?V3{0,1,0}:V3{1,0,0});
        normal=Sculpt::unit(normal);
        side=Sculpt::cross(normal,axis);
        constexpr float radius=.0057f;
        V3 row[3]={p+side*radius,p+(normal*.8660254f-side*.5f)*radius,
                   p+(normal*(-.8660254f)-side*.5f)*radius};
        if(j>0) {
            const Color base=j%4==2?color*1.34f:color;
            for(int i=0;i<3;++i) {
                const int k=(i+1)%3;
                auto n=Sculpt::unit(Sculpt::cross(prior[k]-prior[i],row[i]-prior[i]));
                s.strip(prior[i],prior[k],row[k],row[i],n,base*(.91f+.21f*n.y-.09f*n.x));
            }
        }
        for(int i=0;i<3;++i)prior[i]=row[i];
        last=p;
        p=next;
        next=following;
    }
}
} // namespace dc
