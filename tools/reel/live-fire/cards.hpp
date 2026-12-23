#pragma once
#include "press.hpp"

namespace live {
// The thirds are actual concurrent hand animations. In portrait they stack
// across the frame so the magazines don't slide out of the crop.
void strips(Canvas &c,int n) {
    const bool tall=c.w<c.h;
    const float w=c.w,h=c.h;
    const int local=n-144;
    const float left=fast(5,25,local),right=fast(17,37,local);
    const float first=left*(tall?.328f:.334f),last=1-right*(tall?.332f:.34f);
    const float lean=tall?.091f:.208f;
    const float push=1+.066f*smooth(24,156,local);
    struct Panel{string id;int start;float rate,shift;};
    Panel panels[]={{"lumen-pov",169,.726f,.091f},{"vesper-pov",161,.65f,.062f},{"morrow-pov",151,.75f,.039f}};
    for(int k=0;k<3;k++){
        float a=k==0?-.3f:k==1?first:last,b=k==2?1.3f:k==1?last:first;
        if((k==0&&left==0)||(k==2&&right==0))continue;
        c.push();
        if(!tall)c.poly({{w*a+h*lean*.5f,0},{w*b+h*lean*.5f,0},{w*b-h*lean*.5f,h},{w*a-h*lean*.5f,h}});
        else c.poly({{0,h*a+w*lean*.5f},{w,h*a-w*lean*.5f},{w,h*b-w*lean*.5f},{0,h*b+w*lean*.5f}});
        cairo_clip(c.p);
        auto &shot=panels[k];
        int frame=shot.start+int(shot.rate*local);
        Negative neg(path(shot.id,frame,false));
        float x=k==0?w*(first*.5f):k==1?w*.5f*(first+last):w*(last+1)*.5f;
        float y=k==0?h*(first*.5f):k==1?h*.5f*(first+last):h*(last+1)*.5f;
        if(tall){
            const float size=std::max(.764f,(std::min(b,1.f)-std::max(a,0.f))*h/neg.h*.99f);
            neg.place(c,w*.5f-neg.w*(.5f+shot.shift)*size,y-.505f*neg.h*size,size);
        }else{
            float sc=push*(k==1?1.f:1.046f);
            const float centre=.5f+shot.shift*(k==1?left:1.f);
            neg.place(c,x-neg.w*centre*sc,(h-neg.h*sc)*.5f,sc);
        }
        c.pop();
    }
    const auto divide=[&](float pos,int colour){
        c.push();
        if(!tall){c.tr(pos*w,h*.5f);c.shear(lean);}
        else {c.tr(w*.5f,pos*h);c.turn(90);c.shear(-lean);}
        c.box(-10,-1300,20,2600,ink);c.box(-3,-1300,6,2600,colour);c.pop();
    };
    if(left>0)divide(first,ice);
    if(right>0)divide(last,redInk);
    if(n<188)return;
    const float reveal=fast(188,199,n);
    c.box(0,0,w,h,ink,.41f*reveal);
    c.push();
    c.tr(w*.5f,h*.5f+14);c.turn(-4.1f);
    const float scale=(1+.005f*(n-192)/24.f)*(1+.75f*std::pow(1-reveal,2.f));
    c.size(scale,scale);
    cairo_push_group(c.p);
    float wide=tall?960.f:1575.f,t=tall?153.f:220.f;
    c.poly({{-1147,-t*.50f},{1153,-t*.78f},{1097,t*.57f},{-1165,t*.71f}});
    c.fill(ink,.79f);
    dots(c,wide*.36f,-42,427,219,ink,.66f,12);
    for(int i=0;i<31;++i){
        float d=i%2==0?-1:1,u=rnd(i+260);
        float a=d*wide*.44f,b=d*(wide*.48f+238*rnd(i+78));
        float y=t*(u-.5f)*1.63f;
        c.poly({{a,y-3},{b,y-17*rnd(i+61)},{a,y+5}});
        c.fill(i%3==0?ice:i%3==1?redInk:ink,.59f);
    }
    block(c,"LIVE",-wide*.264f,2,wide*.429f,t,milk,redInk,.083f,.152f);
    block(c,"FIRE",wide*.236f,-4,wide*.489f,t,ice,redInk,.083f,.152f);
    const float capY=-.5f*t-(tall?82:87);
    float capW=tall?515:594;
    bar(c,20,capY,capW+59,tall?103:116,ink);
    c.logo(20,capY,capW,milk);
    c.line(-wide*.46f,.81f*t,wide*.467f,.73f*t,redInk,6,.98f);
    c.line(-wide*.462f,.81f*t+8,wide*.24f,.81f*t+3,ice,2,.94f);
    cairo_pop_group_to_source(c.p);cairo_paint_with_alpha(c.p,reveal);
    c.pop();
}
void eclipse(Canvas &c,float frame,bool cover=false){
    const float w=c.w,h=c.h;
    const float a=w>h?1:1.2f;
    const float x=w*.5f,y=h*.5f;
    const float radius=(w>h?485.f:578.f)*(cover?1.f:1.025f-.029f*smooth(0,187,frame));
    c.box(0,0,w,h,0x0a0719);
    c.push();c.tr(x,y);
    c.glow(-.92f*radius,-.43f*radius,radius*1.96f,0x167c93,.83f);
    c.glow( .91f*radius, .56f*radius,radius*1.99f,0xc81063,.79f);
    c.turn(-11);
    c.poly({{-1438,-1040},{-523,-1034},{792,1077},{-354,1186}});c.fill(0x180e39,.67f);
    for(int k=0;k<122;k++){
        float i=2*pi*rnd(17+k);
        float z=rnd(8181+k);
        float dist=radius*(1.05f+frac(z+.0017f*frame)*1.84f);
        float len=(.058f+.67f*std::pow(rnd(509+k),3.f))*radius;
        c.push();c.turn(i/rad);
        c.poly({{dist-len,-1},{dist,-2-17*rnd(1205+k)},{dist,2+28*rnd(3199+k)}});
        c.fill((k%3==0?(std::cos(i)<0?ice:redInk):ink),.12f+.51f*rnd(112+k));c.pop();
    }
    dots(c,-618*a,-229,544,530,ice,.64f,13);
    dots(c,608*a,282,552,462,redInk,.66f,13);
    c.glow(0,0,radius*1.42f,0xc933a6,.75f);
    c.disc(0,0,radius,0x100926);
    c.push();cairo_arc(c.p,0,0,radius,0,2*pi);cairo_clip(c.p);
    c.glow(0,.95f*radius,radius*1.28f,0x702d94,.72f);
    for(int j=0;j<26;j++){
        float y=(j*.049f-.19f)*radius;
        c.box(-radius,y,2*radius,1.1f+j*.62f,j%2?0x160a28:ink,.69f);
    }
    c.pop();
    c.ring(0,0,radius+4,0xff5dc3,9,.95f);
    c.ring(0,0,radius+7,milk,2,.92f);
    c.ring(0,0,radius+26,ice,4,.92f,104+frame*.16f,123);
    c.ring(0,0,radius+31,redInk,12,.83f,-63+frame*.14f,112);
    c.pop();
}
// The hero rigs keep moving on the lockup. Contact-sheet art and both
// print formats are lit and projected from the local Armoury geometry.
void rifles(Canvas &c,float f,bool cover=false){
    const bool tall=c.w<c.h;
    for(int i=0;i<4;i++){
        const int slots[]={5,3,4,0};
        const bool L=i==0||i==2,T=i<2;
        auto &gun=cards[slots[i]];
        auto &mesh=gun.at(0);
        float pop=cover?1:fast(1+i*2,18+i*2,f);
        if(pop<.001f)continue;
        float t=cover?.59f:f/192.f;
        float x=tall?(L?266.f:814.f):(L?449.f:1471.f);
        float y=tall?(T?347.f:1571.f):(T?(L?199.f:174.f):(L?891.f:900.f));
        float dx=(L?-1.f:1.f),dy=(T?-1.f:1.f);
        Pose p;
        p.roll=dx*dy*(tall?43:9)+2.8f*std::sin(2.75f*t+.54f*i);
        p.yaw=(L?159:-21)+dx*(26*t-11)+13*(1-pop);
        p.tilt=13+10*std::sin(3.2f*t+i);
        p.accent=gun.accent;p.stroke=.73f;p.hit=.6f*(1-pop);p.swipe=1.3f-t*1.9f;
        float z=.983f+.018f*t;
        Pt center{x+dx*((1-pop)*560-8*t),y+dy*((1-pop)*169-10*t)};
        fit(mesh,p,(tall?464:751)*z,(tall?487:(i==1?243:258))*z,center);
        model(c,mesh,p,1,5.2f);
    }
}
void closing(Canvas &c,int time){
    float f=time;
    bool tall=c.h>c.w;
    eclipse(c,f);
    rifles(c,f);
    float w=c.w,h=c.h;
    float t=fast(4,17,f),call=fast(22,33,f);
    if(t<.01f)return;
    c.push();c.tr(w*.5f,h*.5f);c.turn(-3.75);
    float recoil=1+.24f*(1-t)+.04f*(1-smooth(15,37,f))+.019f*smooth(40,190,f);
    c.size(recoil,recoil);
    cairo_push_group(c.p);
    float top=tall?-288:-202,bottom=tall?287:172;
    c.poly({{-1240,top+31},{1203,top-12},{1181,bottom},{-1230,bottom+44}});
    c.fill(ink,.93f);
    c.line(-1160,top+12,1220,top-26,ice,5,.94f);
    c.line(-1180,bottom+59,1200,bottom+12,redInk,8,.93f);
    dots(c,w*.44f,top+66,318,189,0x502244,.74f,11);
    if(tall){
        block(c,"DEAD",5,-146,749,175,milk,redInk,.081f,.14f);
        block(c,"CURRENT",0,60,929,172,milk,redInk,.081f,.14f);
    }else logo(c,0,-49,1586);
    if(call>0){
        c.push();
        c.tr(0,(tall?243:119)+67*(1-call));
        c.size(.92f+.08f*call,1);
        bar(c,0,0,564,87,ice);
        c.shear(.135f);
        seven::word(c.p,"PLAY THE DEMO",0,0,487,48,7);c.fill(ink);
        stripes(c,-332,0,67,80,redInk);
        stripes(c,332,0,67,80,redInk);
        c.pop();
    }
    cairo_pop_group_to_source(c.p);cairo_paint_with_alpha(c.p,t);c.pop();
    if(f<8)c.box(0,0,w,h,milk,.27f*(1-smooth(0,8,f)));
}
} // namespace live
