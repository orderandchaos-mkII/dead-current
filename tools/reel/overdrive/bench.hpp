#pragma once
#include "cards.hpp"
namespace od {
unique_ptr<Canvas> studio;
void blockCamera(bool tall);
void background(Canvas &c){
 bool t=c.w<c.h;
 float w=c.w,h=c.h;
 // A quiet layer from the actual Meridian Ward corridor. The grid and
 // mounting guides are part of the film's bench, outside the mesh pass.
 const auto &corridor=art("corridor");
 float width=corridor.w*(h/corridor.h);
 c.image(corridor,(w-width)/2,0,width,h);
 c.box(0,0,w,h,0x06091a,.78f);
 float cy=t?826:510;
 c.glow(w*.34f,cy,762,0x136f80,.38);
 c.glow(w*.87f,cy-18,692,0x8e244e,.41);
 c.push();
 if(t)c.clip(0,337,w,1094);
 else c.clip(0,139,w,708);
 for(int j=-24;j<=24;j++){
   c.line(w/2+54*j,0,w/2+54*j,h-1,0x74ced6,1,j%4==0?.092f:.034f);
   c.line(0,cy+54*j,w,cy+54*j,paper,1,j%4==0?.069f:.034f);
 }
 for(int i=-6;i<=6;i++)for(int j=-6;j<=6;++j){
   float x=w/2+i*216,y=cy+j*216;
   c.line(x-5,y,x+5,y,0x92fbef,1.6,.45);
   c.line(x,y-5,x,y+5,0x92fbef,1.6,.45);
 }
 c.pop();
 cairo_rectangle(c.p,0,0,w,h);
 c.gradient(0,0,0,h,{{0,0x060716,1},{.29f,0x0b1025,.18},{.68f,0x0d1320,.08},{1,0x070915,1}});
 if(t)dots(c,853,1796,742,232,0x80345b,.26f,-19);
 c.flush();
}
void setupBench(bool t){
 art("corridor","art/districts/raids/M-reverse-night.png");
 int i=0;
 for(auto stem:{"oracle","reservoir","surge","cradle","laser","post","wellmag","walnut","lance","gyro"})
   art("mod"+to_string(i++),"docs/media/items/"+string(stem)+".webp");
 studio=make_unique<Canvas>(t?1080:1920,t?1920:1080);background(*studio);blockCamera(t);
}
struct Move{
 float frame,yaw,tilt,roll,targetX,targetZ,scale,distance;
};
const Move keys[]={
 {0,49,16,-10,-.253f,.038f,4230,.84f},
 {12,34,12,-6,-.224f,.048f,2860,1.25f},
 {26,15,6,1,-.189f,.073f,1410,1.6f},
 {36,6,4,2,-.198f,.002f,1480,1.69f},
 {48,-8,9,-3,-.188f,0,1620,1.77f},
 {58,-25,28,-6,-.143f,-.025f,1410,1.47f},
 {72,-13,24,1,-.14f,-.015f,1700,1.55f},
 {84,9,16,6,-.214f,.025f,1710,1.32f},
 {96,40,12,7,-.318f,0,1490,1.93f},
 {102,31,8,6,-.256f,0,1595,1.83f},
 {118,-21,10,-4,-.078f,0,1430,1.71f},
 {126,-26,8,-7,-.137f,0,1510,1.68f},
 {144,8,20,5,-.198f,0,1430,1.93f},
 {156,19,12,6,-.207f,-.028f,1325,1.84f},
 {166,15,2,-4,-.179f,-.041f,1281,1.55f},
 {180,-8,-7,4,-.233f,-.052f,1200,1.83f},
 {189,-15,9,6,-.233f,-.041f,1240,2.19f},
 {203,-2,3,0,-.232f,-.038f,850,2.63f},
 {213,12,9,1,-.230f,-.036f,853,2.7f},
 {222,27,15,6,-.223f,-.046f,1300,1.77f},
 {230,41,13,6,-.293f,.0f,1682,1.53f},
 {240,74,8,17,-.427f,.017f,3250,1.28f}
};
Move path(float f){
 int n=0;while(n<int(size(keys))-2 && f>keys[n+1].frame)++n;
 auto a=keys[max(n-1,0)],b=keys[n],c=keys[n+1],d=keys[min(n+2,int(size(keys))-1)];
 float t=sat((f-b.frame)/(c.frame-b.frame)),s=t*t*(3-2*t);
 auto k=[&](float Move::*v){
   float l=(c.*v-a.*v)*(c.frame-b.frame)/(c.frame-a.frame);
   float r=(d.*v-b.*v)*(c.frame-b.frame)/(d.frame-b.frame);
   if((c.*v-b.*v)*(b.*v-a.*v)<=0)l=0;
   if((d.*v-c.*v)*(c.*v-b.*v)<=0)r=0;
   return lerp(b.*v,c.*v,s)+t*(1-t)*(l*(1-t)-r*t);
 };
 return {f,k(&Move::yaw),k(&Move::tilt),k(&Move::roll),k(&Move::targetX),k(&Move::targetZ),k(&Move::scale),k(&Move::distance)};
}
struct BenchTime{
 int done=0,active=0,id=-1;float lock=0,drop=0,flash=0,open=0,appear=1;
 BenchTime(const Card &a,float f){
  while(done<10&&a.ticks[done].frame<=f)++done;
  float prev=done?a.ticks[done-1].frame:0;
  float next=done<10?a.ticks[done].frame:241;
  float start=prev+(next-prev)*(done?.34f:.46f);
  active=clamp(done-int(f<start&&done),0,9);
  lock=f-a.ticks[active].frame;
  id=done?done+3:-1;
  if(done<10&&f>=start){
    id=4+active;
    float x=sat((f-start)/(next-start));
    float range=lerp(.47f,1.f,smooth(4,21,next-start));
    drop=(1-smooth(.19f,1,x))*(.65f+.37f*(1-fast(0,.58f,x)))*range;
    appear=fast(0,min(3.5f,(next-start)*.41f),f-start);
  }
  flash=done?1-smooth(0,6,f-prev):0;
  open=fast(191,205,f)*(1-smooth(214,222,f));
 }
};
Pose choreograph(float f,const BenchTime &time,bool t){
 auto &a=cards[0];auto frame=path(f);
 float hit=time.flash;
 float opening=time.open;
 float touch=hit*sinf((f-(time.done?a.ticks[time.done-1].frame:0))*1.39f);
 Pose p;
 p.yaw=frame.yaw;p.tilt=frame.tilt;
 p.roll=frame.roll+touch*.62f;
 p.target={frame.targetX,0,frame.targetZ};
 p.pivot={t?517.f:960.f,(t?829.f:511.f)+touch*8};
 p.scale=frame.scale*(t?(.8f+.04f*smooth(150,220,f)):1);
 p.distance=frame.distance;
 p.punch=hit*.076f;p.accent=mint;p.swipe=.62f-1.6f*frac(f/75);
 auto &tick=a.ticks[time.active];
 for(int i=0;i<10;i++){
   auto &motion=p.slot(i);
   V delta=lift(i);
   if(i==2)delta.x=-.42f; // Keep a running muzzle outside the detached barrel.
   motion.offset=delta*opening;
   motion.spin={0,opening*((i%3-1)*6.f),0};
   if(tick.socket==i){
    float v=time.drop;
    motion.offset=motion.offset+lift(i)*v;
    if(i==1)motion.offset=motion.offset+V{-.027f,-.04f,-.028f}*v;
    motion.spin=motion.spin+V{16*v,7*v,-13*v};
    motion.charge=(time.lock>=0?hit:(1-time.appear))*.82f;
    motion.reveal=time.appear;
   }
 }
 return p;
}
// A look-ahead rig avoids a lens jump on the first frame of a new part.
// For each shot fit the full set of triangles, then smooth the camera path
// within those bounds. The macro intro and the snap zoom allow bleed.
struct FrameSpace{
 float left,top,right,bottom;
 Bounds b;
 Pt point;
 float zoom;
 void contain(){
  zoom=min({zoom,(right-left)/b.size().x,(bottom-top)/b.size().y});
  float x=left-b.lo.x*zoom,y=top-b.lo.y*zoom;
  point.x=clamp(point.x,x,max(x,right-b.hi.x*zoom));
  point.y=clamp(point.y,y,max(y,bottom-b.hi.y*zoom));
 }
};
array<array<FrameSpace,241>,2> cameraPath;
void blockCamera(bool tall){
 auto &a=cards[0];
 auto &path=cameraPath[tall];
 for(int i=0;i<=240;i++){
  BenchTime b(a,i);
  Pose p=choreograph(i,b,tall);
  float bleed=1-smooth(1,16,i)*smooth(237,221,i);
  auto &s=path[i];
  s.point=p.pivot;s.zoom=p.scale;
  s.left=(tall?57:98)-bleed*860;
  s.top=(tall?426:168)-bleed*775;
  s.right=(tall?989:1822)+bleed*860;
  s.bottom=(tall?1197:819)+bleed*795;
  p.pivot={};p.scale=1;
  s.b=measure(a.at(b.id),p);
  if(i>=194&&i<=221){
    s.top-=53;s.bottom+=87;
  }
  s.contain();
 }
 // Ease into tight bounds in advance, including when an attachment
 // first appears. A parabolic envelope softens hard minima in lens space.
 auto required=path;
 for(int j=17;j<219;j++){
  for(int k=max(17,j-17);k<min(219,j+18);k++){
   float v=(j-k);
   path[j].zoom=min(path[j].zoom,required[k].zoom*expf(.0033f*v*v));
  }
 }
 for(int j=1;j<17;++j){
  float u=smooth(0,17,j);
  path[j].zoom=path[0].zoom*powf(path[17].zoom/path[0].zoom,u);
  path[j].point=path[0].point+(path[17].point-path[0].point)*u;
  path[j].contain();
 }
 auto target=path;
 for(int pass=0;pass<75;++pass){
  for(int j=1;j<240;++j){
   int i=pass%2?240-j:j;
   auto &s=path[i],&l=path[i-1],&r=path[i+1];
   float w=i<17?.46f:i>186?.19f:.065f;
   s.zoom=min(target[i].zoom,(l.zoom+r.zoom+target[i].zoom*w)/(2+w));
   s.point=(l.point+r.point+target[i].point*w)*(1/(2+w));
   s.contain();
  }
 }
}
Pose workPose(float f,const BenchTime &time,bool t){
 auto p=choreograph(f,time,t);
 const auto &frame=cameraPath[t];
 int i=clamp(int(f),0,239);
 auto &a=frame[i],&b=frame[i+1];
 p.pivot=a.point+(b.point-a.point)*frac(f);
 p.scale=lerp(a.zoom,b.zoom,frac(f));
 return p;
}
void viewfinder(Canvas &c,float f,const BenchTime &bt){
 bool t=c.w<c.h;
 float x=c.w*.5f,y=t?820:498;
 c.glow(x,y,t?618:715,0x354564,.42f);
 int ink=0x70d3e7;
 float r=(t?387:420)+bt.open*73+sin(f*.028)*9;
 c.ring(x,y,r,ink,1,.34f);
 c.ring(x,y,r-30,ink,2,.08);
 c.ring(x,y,r+10,mint,4,.46,f*.44f,64);
 c.ring(x,y,r+10,hot,4,.44,f*.44f+180,64);
 for(int j=0;j<120;++j){
   float a=(3*j-.11f*f)*rad;
   float v=j%10==0?39:j%5?7:19;
   float d=r-4,rr=d-v;
   c.line(x+cosf(a)*rr,y+sinf(a)*rr,x+cosf(a)*d,y+sinf(a)*d,ink,v>10?2:1,v>10?.34f:.24f);
 }
 for(int side:{-1,1})for(int vertical:{-1,1}){
  Pt p{x+side*(t?478.f:873.f),y+vertical*(t?416.f:326.f)};
  c.line(p,p+Pt{-44.f*side,0},paper,2.6,.63f);
  c.line(p,p+Pt{0,-28.f*vertical},paper,2.6,.63f);
 }
 for(int i=0;i<92;i++){
  float u=rnd(484+i)*c.w;
  float v=frac(rnd(274+i)+f*(.00043f+.00086f*rnd(1542+i)));
  float a=.45f*(1-smooth(.26f,.42f,fabsf(v-.49f)));
  c.disc(u+12*cosf(.032f*f+i),v*c.h,rnd(i+745)*1.5f+.6f,i%3?mint:hot,a);
 }
 if(f>188)speed(c,{x,y},t?610:846,1153,173,paper,.72f*smooth(188,231,f),f*.035f);
}
void leader(Canvas &c,Pt x,Pt y,int color,float a){
 float len=hypotf(y.x-x.x,y.y-x.y);
 if(len<.1f)return;
 auto d=(y-x)*(1/len);
 for(float j=0;j<len;j+=17)c.line(x+d*j,x+d*(min(j+9,len)),color,2.3f,a);
 c.ring(y.x,y.y,11,color,1.65f,a);
 c.disc(y.x,y.y,3,color,a);
}
void reticle(Canvas &c,const Pose &p,const Look &l,float f,const BenchTime &bt){
 auto &a=cards[0];auto &tick=a.ticks[bt.active];
 auto *k=l.part(tick.socket);
 if(!k||f>=191)return;
 Projector proj(p);auto mid=k->mesh->volume.mid();
 Pt centre=proj.xy(mid+p.slot(k->slot).offset);
 auto axis=lift(k->slot);
 float strength=bt.drop>0?smooth(0,.31f,bt.drop):1-smooth(0,8,bt.lock);
 if(strength<.01f)return;
 float size=37+54*strength;
 if(bt.drop>0){
  float r=55+24*bt.drop;
  for(int k=0;k<4;k++)c.ring(centre.x,centre.y,r,mint,2,.79f*strength,k*90+f*2,22);
  Pt dir=proj.xy(mid+axis*.5f)-proj.xy(mid);
  c.line(centre,centre+dir*.42f,mint,1.6,.82f*strength);
 }else{
  c.ring(centre.x,centre.y,160-size,mint,3.6f,strength*.85f);
  sparks(c,centre,bt.lock/9,mint,136,527+bt.active);
  shine(c,centre.x,centre.y,80*strength,mint,.73f);
 }
}
void ticker(Canvas &c,const BenchTime &b,float f,bool t){
 const auto &a=cards[0];float exit=smooth(190,202,f);
 c.push();
 c.tr(0,-exit*440);
 float y=t?169:78;
 brand(c,t?85:91,y,t?293:257);
 if(!t)c.line(393,45,370,109,hot,5);
 float name=t?718:558;
 c.push();c.tr(name,y);c.shear(.17f);
 seven::word(c.p,"LUMEN",0,0,t?350:242,t?74:51,7);
 c.fill(paper);c.pop();
 float x=t?720:1654,cy=t?311:78;
 c.text("WORKBENCH",x-(t?112:97),cy-1,t?30:23,mint,1,4,0,.91);
 c.push();c.tr(x,cy);c.shear(.11f);
 c.box(-65,-51,130,102,0x182034,.84);
 c.box(-64,-52,128,2,0x426573);
 c.box(-64,50,128,2,0x426573);
 c.clip(-65,-49,130,98);
 float dy=b.done?1-fast(0,3.8f,f-a.ticks[b.done-1].frame):0;
 for(int digit=0;digit<2;digit++){
  float u=digit?26:-26;
  bool roll=dy>0&&(digit||b.done==10);
  int now=digit?b.done%10:b.done/10;
  if(roll)c.text(to_string(digit?(b.done-1)%10:0),u,-(1-dy)*93,78,paper,.5f,0,1);
  c.text(to_string(now),u,roll?dy*93:0,78,blend(paper,mint,b.flash),.5f,0,1);
 }
 cairo_rectangle(c.p,-65,-50,130,100);
 c.gradient(0,-50,0,50,{{0,0x0c1125,.96},{.18f,0x121425,0},{.82f,0x121425,0},{1,0x0c1125,.96}});
 c.pop();
 c.text("/ 10",x+79,cy+13,t?29:25,paper,0,1.5f,0,.74f);
 c.line(t?78:87,t?408:141,t?1002:1833,t?408:141,0x87bec5,1,.38f);
 c.pop();
}
void rack(Canvas &c,const BenchTime &b,float f,bool t){
 const auto &a=cards[0];
 const auto &active=a.ticks[b.active];
 float y=t?1428:944;
 float w=t?93:106;
 float x=t?113:590;
 float done=b.done==10?smooth(186,191,f):0;
 float off=smooth(190,201,f);
 c.push();c.tr(0,off*(t?824:413));
 float label=t?92:91,cy=t?1280:y;
 string part=done>.5?"HIGH BEAM":active.part;
 float power=b.flash;
 c.push();c.tr(label,cy);
 c.text(done>.5?"BUILD COMPLETE":active.label,0,-47,t?31:22,mint,0,4);
 c.push();c.tr(0,23);c.shear(.14f);
 c.text(part,0,0,t?72:76,paper,0,2,1,1,t?527:409);c.pop();
 c.pop();
 auto &actual=a.at(b.done?b.done+3:-1);
 c.push();c.tr(t?933:1828,cy);
 c.text("ROUNDS",0,-46,t?25:20,0xc3d3df,1,2);
 c.text(pad(actual.capacity),0,19,72,blend(paper,mint,power),1,1,1);
 c.pop();
 for(int j=0;j<10;j++){
  const Art &icon=art("mod"+to_string(j));
  bool installed=j<b.done,selected=j==b.active;
  float cut=installed?1.f:0,now=selected?1.f:0;
  float jy=selected?-10+4*power:0;
  float side=w-6;
  c.push();c.tr(x+w*j,y+jy);
  c.box(-side/2,-side*.52f,side,side,selected?mint:0x384150,selected?.18f:.26f);
  c.box(-side/2,side*.57f,side,6,installed?mint:selected?hot:0x45505e);
  float scale=min(1.f,(w*.78f)/max(icon.w,icon.h));
  float height=icon.h*scale,width=icon.w*scale;
  c.image(icon,-width*.5f,-height*.5f,width,height,.46f+.27f*cut+.27f*now);
  if(selected){
    cairo_rectangle(c.p,-side*.5f,-side*.52f,side,side);
    c.stroke(installed?mint:hot,3.2);
    c.poly({{-9,-side*.68f},{0,-side*.59f},{9,-side*.68f}});
    c.fill(installed?mint:hot);
  }
  c.pop();
 }
 c.pop();
}
void bench(Canvas &c,float f){
 bool t=c.w<c.h;const auto &a=cards[0];BenchTime b(a,f);
 auto p=workPose(f,b,t);auto &l=a.at(b.id);
 c.flush();memcpy(c.pix.data(),studio->pix.data(),c.pix.size()*4);c.dirty();
 viewfinder(c,f,b);
 Projector lens(p);
 for(auto &piece:l.parts){
  auto &m=p.slot(piece.slot);
  if(m.offset.length()>.004f){
    V centre=piece.mesh->volume.mid();leader(c,lens.xy(centre+m.offset),lens.xy(centre),mint,b.open?.74f:.92f);
    Pt mid=lens.xy(centre+m.offset);
    c.glow(mid.x,mid.y,233,mint,b.open?.12f:.21f);
  }
 }
 model(c,l,p,0,5.f);
 reticle(c,p,l,f,b);
 if(f<202){
  if(f<18){
   float y=t?1160:810;
   float a=1-smooth(10,18,f);
   cairo_rectangle(c.p,0,y-160,c.w,c.h-y+160);
   c.gradient(0,y-160,0,y+90,{{0,0x07091a,0},{.56f,0x07091a,.77f*a},{1,0x07091a,.98f*a}});
   cairo_rectangle(c.p,0,0,c.w,380);
   c.gradient(0,0,0,t?369:245,{{0,0x07091a,a},{.45f,0x07091a,.84f*a},{1,0x07091a,0}});
  }
  ticker(c,b,f,t);rack(c,b,f,t);
 }
 if(f>216&&f<233){
  float drift=1-smooth(222,233,f);
  sparks(c,{c.w*.5f,c.h*.5f},(f-216)/17,mint,1002,8430);
  shine(c,c.w*.5f+96,t?784:452,175*drift*smooth(216,222,f),paper);
 }
 if(f>=232){
  float u=smooth(232,240,f);
  c.push();c.tr(c.w*.5f,c.h*.5f);c.turn(-10);
  for(int j=0;j<12;j++){
   float v=(j-6)*220;
   float k=smooth(0,1,u*1.36f-.45f*rnd(387+j));
   c.poly({{1410,v-189},{1410-2950*k,v+40},{1410,v+280}});
   c.fill(j%3?hot:paper,.78f);
  }
  c.pop();
 }
}
} // namespace od
