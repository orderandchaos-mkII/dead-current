#pragma once
#include "ink.hpp"
namespace od {
int tone(int rgb,float lum){return blend(black,rgb,lum);}
void dots(Canvas &c,float x,float y,float w,float h,int col,float alpha,float dir=0){
 c.push();c.tr(x,y);c.turn(dir);
 int nx=int(w*.075),ny=int(h*.075);
 for(int i=-nx;i<=nx;++i)for(int j=-ny;j<=ny;++j){
  float dist=i*i/float(nx*nx)+j*j/float(ny*ny);
  if(dist>=1)continue;
  float r=4.8f*min(1.f,(1-dist)*1.34f);
  cairo_new_sub_path(c.p);cairo_arc(c.p,i*13.f+(j%2)*6,j*13.f,r,0,2*pi);
 }
 c.fill(col,alpha);c.pop();
}
// Distinct screen-printed speed fields surround the moving mesh. No
// portraits. The dark eclipse is the same motif as the campaign cover.
void baseCard(Canvas &c,int i){
 const auto &a=cards[i];bool t=c.w<c.h;
 float W=c.w,H=c.h;
 int ink=a.ink,acc=a.accent;
 int navy=0x111022;
 c.box(0,0,W,H,navy);
 Pt p=t?Pt{594,983}:Pt{1259,547};
 float R=t?497:522;
 cairo_rectangle(c.p,0,0,W,H);
 c.gradient(0,0,.33f*W,H,{{0,float(tone(ink,.20f)),1},{.37f,0x110b21,1},{.82f,float(tone(ink,.48f)),1},{1,0x0e0a1f,1}});
 dots(c,t?160:277,t?989:781,688,340,ink,.38,-21);
 dots(c,t?1007:940,71,439,198,ink,.46,-17);
 c.push();c.tr(p.x,p.y);c.turn(t?-13:-10);
 // Diagonal darks and imperfectly registered pinstripes.
 float offset=t?-447:-360;
 c.poly({{-1530,330},{1540,offset-358},{1490,603},{-1510,516}});
 c.fill(ink,.87f);
 c.poly({{-1400,365},{1740,148},{1740,450},{-1276,593}});
 c.fill(black,.76f);
 for(int j=0;j<28;j++){
   float y=rnd(j+612)*710-302;
   float len=1040*rnd(j+719)+600;
   float h=1+52*powf(rnd(j+305),6);
   c.poly({{1235,y},{1201-len,y+225},{1190,y+h}});
   c.fill(j%4==1?acc:black,j%3==1?.72f:.36f);
 }
 c.line(-1930,475,1790,offset-424,ink,3);
 c.pop();
 // A halftone second pass breaks up the field. Long rays radiate from
 // behind the lower receiver, leaving the lettering clear of busy detail.
 dots(c,W-84,H*.51f,479,547,black,.32,14);
 dots(c,t?330:1114,H*.55f,686,364,ink,.72,16);
 c.glow(p.x,p.y,R*1.35f,ink,.75f);
 c.disc(p.x,p.y,R,blend(ink,black,.35f));
 c.push();c.tr(p.x,p.y);
 cairo_arc(c.p,0,0,R-6,0,2*pi);cairo_clip(c.p);
 cairo_rectangle(c.p,-R,-R,2*R,2*R);
 c.gradient(0,-R,0,R,{{0,0x0b081b,1},{.63f,float(tone(ink,.2f)),1},{1,float(ink),1}});
 for(int j=0;j<18;j++){
  float f=j/18.f;
  c.box(-R,R*(-.27f+1.31f*f),2*R,1+21*f*f,ink,.52f+f*.41f);
 }
 c.pop();
 c.ring(p.x,p.y,R+5,ink,8);
 c.ring(p.x,p.y,R+11,paper,2,.92f,189,142);
 c.ring(p.x,p.y,R+29,acc,3,.95f,-64,103);
 c.ring(p.x,p.y,R+35,ink,2,.94f,-78,102);
 for(int j=0;j<92;j++){
  float angle=(j*.57f-65)*rad;
  float u=cosf(angle),v=sinf(angle);
  c.line(p+Pt{u,v}*(R+48),p+Pt{u,v}*(R+48+(j%5==0?26:10)),paper,2,.7);
 }
 // Ink bursts and the torn baseline of the title card.
 for(int j=0;j<84;j++){
   float ang=(rnd(631+i*137+j)*2-.96f)*pi;
   Pt along{cosf(ang),sinf(ang)},n={-along.y,along.x};
   float span=92*powf(rnd(248+i+j),3);
   c.poly({p+along*(437+314*rnd(992+i+j)),p+along*2130+n*span,p+along*2200-n*(span*.19f)});
   c.fill(j%3?ink:black,j%5==0?.67f:.22f);
 }
 splat(c,t?Pt{146,1169}:Pt{84,834},248,black,99+i,120);
 c.push();c.tr(W/2,t?1504:1014);c.turn(-6);
 swash(c,0,t?130:138,W*1.6f,t?520:324,black,77);
 for(int j=0;j<7;j++){
  c.line(-W*.6f,-24+j*14,W*.6f,-50+j*12,ink,1+powf(rnd(329+j),3)*8,.64f);
 }
 c.pop();
 if(t)dots(c,608,1747,860,235,ink,.41,-16);
}
struct Posters{
 vector<unique_ptr<Canvas>> pages;
 void load(bool tall){
  pages.clear();
  for(int k=0;k<8;k++){
   auto b=make_unique<Canvas>(tall?1080:1920,tall?1920:1080);
   baseCard(*b,k);b->check();b->flush();pages.push_back(std::move(b));
  }
 }
} posters;
void label(Canvas &c,const Card &obj,int i,float f,float surge,bool loop){
 const bool t=c.w<c.h;float W=c.w;
 float enter=loop?1:fast(0,6,f);
 float hit=loop?0:1-smooth(3,11,f);
 float x=t?500:586,y=t?353:281;
 float width=t?840:(obj.name.size()>5?970.f:894.f);
 if(obj.name.size()==4)width*=.91f;
 float height=t?(obj.name.size()>6?181:208):(obj.name.size()>6?214:248);
 float scale=(1+.029f*hit+.002f*surge);
 c.push();c.tr(x-(1-enter)*284,y-(1-enter)*45);c.turn(t?-7:-6.5f);
 c.size(scale,scale);
 float sweep=loop?frac(f/144.f):sat((f-5)/22);
 chrome(c,obj.name,0,0,width,height,obj.ink,obj.accent,sweep);
 c.pop();
 float stamped=loop?1:fast(3,10,f);
 if(stamped>.01f){
  float w=t?555:clamp(46.f*obj.title.size(),437.f,539.f);
  c.push();c.tr((t?517:498)+(1-stamped)*177,t?522:454);c.turn(-9);
  c.size(stamped,stamped);
  swash(c,0,5,w+122,111,black,874+i);
  c.poly({{-w*.46f,45},{w*.6f,44},{-w*.54f,59}});
  c.fill(obj.ink);
  scrawl(c,obj.title,0,0,w,t?69:70,obj.accent);
  c.pop();
 }
 if(enter>.08){
  if(!t){
   swash(c,183,75,387,87,black,76);
   brand(c,82,77,237);
   c.text("0"+to_string(i+1)+"  /  08",424,76,19,paper,0,1.6f);
   c.line(381,58,368,96,obj.ink,5);
  }else{
   swash(c,280,160,544,78,black,90);
   brand(c,87,158,231);
   c.text("0"+to_string(i+1)+" / 08",388,156,18,paper,0,2.3f);
  }
 }
 float specW=t?360.f:338.f;
 c.push();c.tr(t?763:W-237,t?135:78);c.turn(t?-4:-3);
 swash(c,0,0,specW,64,obj.ink,118+i);
 c.text(obj.type,0,0,t?27:23,black,.5f,2,1,1,specW*.85f);
 c.pop();
}
void subset(Canvas &c,const Card &a,int look,float pulse){
 bool t=c.w<c.h;
 auto &m=a.at(look);
 c.push();c.tr(t?494.f:439.f,t?1450.f:960.f);c.turn(t?-5.5f:-4.5f);
 float r=t?1.09:1;
 c.size(r,r);
 swash(c,0,0,783,125,black,884);
 for(int j=0;j<4;j++){
   c.push();c.tr(-318.f+45*j,0);c.shear(.23f);
   bool picked=j==look;
   c.box(-20,-27,37,54,picked?a.accent:0x352b43);
   c.text(string(1,char('A'+j)),0,0,picked?30:22,picked?black:paper,.5f,0,1);
   c.pop();
 }
 c.text(m.pair,-127,0,32,paper,0,1,1,1,335);
 c.box(221,-22,3,44,a.ink);
 c.text(pad(m.capacity)+" RDS",289,1,26,a.accent,.5f,1,1);
 c.line(-336,43,348,43,a.ink,3.5+3*pulse);
 c.pop();
}
} // namespace od
namespace od {
struct Change{
 int look=0,prev=0,next=0;float elapsed=0,remaining=0;
};
Change change(float f,bool loop){
 if(loop) {
  float time=fmodf(f+18,144);
  int j=int(time/36);
  return {j,(j+3)%4,(j+1)%4,time-j*36,(j+1)*36-time};
 }
 if(f<24)return {0,0,1,f,24-f};
 if(f>=72)return {0,3,0,f-72,96-f};
 int j=1+int((f-24)/16);
 return {j,j-1,(j+1)%4,f-24-(j-1)*16,24+j*16-f};
}
bool different(const Look& other,const Part& part){
 auto *last=other.part(part.slot);return part.slot>=0&&(!last || last->name!=part.name);
}
// Constrain the real rotating vertices, including the floating modules, to
// print margins. A long muzzle can pass beside a name or above the caption.
float roomFor(const Look &m,const Pose &p,Pt anchor,bool t){
 Projector projector(p);float factor=1;
 for(auto &part:m.parts){
   Rigid body(part,p.slot(part.slot));
   for(auto &tri:part.mesh->tris){
    for(auto vertex:{tri.a,tri.b,tri.c}){
     Pt q=projector.xy(body.point(vertex));
     Pt v=q-anchor;
     auto limit=[](float delta,float dist){return delta>dist?dist/delta:1.f;};
     float fit=min({limit(v.x,(t?982:1858)-anchor.x),limit(-v.x,anchor.x-(t?55:70)),
                    limit(v.y,(t?1368:991)-anchor.y),limit(-v.y,anchor.y-(t?731:227))});
     if(t){
       fit=min(fit,limit(v.y+.096f*v.x,1365-anchor.y-.096f*(anchor.x-490)));
     }else{
       fit=min(fit,max(limit(-v.x,anchor.x-1122),limit(-v.y-.114f*v.x,anchor.y+.114f*anchor.x-521)));
       fit=min(fit,max(limit(-v.x,anchor.x-852),limit(-v.y-.158f*v.x,anchor.y+.158f*anchor.x-615)));
       fit=min(fit,max(limit(-v.x,anchor.x-881),limit(v.y+.08f*v.x,911-anchor.y-.08f*anchor.x)));
     }
     factor=min(factor,fit);
    }
   }
 }
 return factor;
}
Pose cardPose(int i,float f,bool loop,bool t,Change timing){
 const auto &a=cards[i];const auto &m=a.at(timing.look);
 float q=f/(loop?144:96),cycle=2*pi*q;
 float easeIn=loop?0:1-fast(0,6,f),exit=loop?0:smooth(90,97,f);
 float phase=cycle+.42f*i;
 float wobble=cosf(phase),sweep=sinf(phase);
 float pulse=1-smooth(.4f,6,timing.elapsed);
 float tilt=(i%2?1:-1);
 Pose p{};
 p.yaw=12+21*wobble+easeIn*32-exit*38;
 p.tilt=9+9*sweep+easeIn*22;
 p.roll=(t?19.f:11.f)+tilt*(6*sweep)+easeIn*13-19*exit;
 p.distance=(i==1||i==6)?1.10f:1.49f;
 p.swipe=loop?.67f*sinf(phase):.65f-(q*1.75f);
 p.accent=a.accent;
 float kick=loop?0:sinf(.67f*f)*expf(-f*.15f);
 p.hit=(!loop&&f<3)?(1-smooth(0,3,f))*.86f:0;
 p.punch=pulse*.08f;
 float centre=t?518:1196;
 float y=t?1050:641;
 float maxW=t?897:1414,maxH=t?598:682;
 if(i==1 || i==6){maxW*=t?.99f:.92f;maxH*=1.035f;}
 float size=1+easeIn*.60f+exit*.36f+.021f*pulse+.041f*kick;
 fit(m,p,maxW*size,maxH*size,{centre+22*sweep+14*kick+easeIn*241-exit*343,y+15*wobble-kick*24+easeIn*41+exit*108});
 for(auto &part:m.parts)if(part.slot>=0){
  auto &motion=p.slot(part.slot);
  float outer=different(a.at(timing.next),part)?1-smooth(0,loop?7.f:3.f,timing.remaining):0;
  float inner=different(a.at(timing.prev),part)?1-fast(-1,loop?8.f:5.f,timing.elapsed):0;
  float spring=max(outer,inner)*.25f+inner*.035f*sinf(timing.elapsed*1.2f);
  motion.offset=lift(part.slot)*spring;
  motion.spin={spring*26,0,spring*10};motion.charge=inner*.74f;
 }
 Pt anchor{centre,y};float limit=roomFor(m,p,anchor,t);
 float ratio=lerp(limit,1,sat(easeIn*1.6f+exit*1.9f));
 p.pivot=anchor+(p.pivot-anchor)*ratio;p.scale*=ratio;
 return p;
}
void poster(Canvas &c,int index,float frame,bool loop=false){
 const auto &a=cards[index];bool t=c.w<c.h;
 const auto time=change(frame,loop);
 const float pulse=1-smooth(.4f,7,time.elapsed);
 float first=loop?0:1-smooth(1,11,frame);
 float turn=frame/(loop?144:96);
 c.flush();
 auto &sheet=*posters.pages[index];
 memcpy(c.pix.data(),sheet.pix.data(),c.pix.size()*sizeof(uint32_t));c.dirty();
 Pt centre=t?Pt{474,1066}:Pt{1024,693};
 speed(c,centre,t?880:1150,index*15+246,116,paper,.57f+first*.41f,turn);
 speed(c,centre,t?790:950,index*15+286,85,black,.83f,turn*2);
 if(first>0)c.box(0,0,c.w,c.h,a.ink,first*.28f);
 label(c,a,index,frame,pulse,loop);
 auto p=cardPose(index,frame,loop,t,time);
 const auto &l=a.at(time.look);
 c.glow(p.pivot.x-89,p.pivot.y,445,a.accent,.24f+pulse*.16f);
 model(c,l,p,1,t?8:10);
 if(!loop && frame<20){
   sparks(c,centre,frame/20,a.accent,t?630:857,769+index);
   shine(c,t?337:328,t?320:284,123*first,a.accent);
 }
 if(loop || (frame>4 && frame<92))subset(c,a,time.look,pulse);
 float spec=loop?powf(max(0.f,cosf(turn*2*pi-.75f)),18):smooth(13,17,frame)*smooth(22,17,frame);
 if(spec>.004f)shine(c,t?768:879,t?226:142,67*spec,a.accent,.93f);
}
} // namespace od
