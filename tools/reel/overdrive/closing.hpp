#pragma once
#include "cards.hpp"
namespace od {
// Eight guns on one screen. They're live turns on the original rig,
// with a short stagger in depth before the press locks into place.
void lineup(Canvas &c,float f){
 float W=c.w,H=c.h;
 c.box(0,0,W,H,black);
 float drift=smooth(42,49,f);
 for(int i=0;i<8;i++){
  float cx=238+481*(i%4),cy=i<4?231:846;
  float enter=fast(i%4,8+i%4,f);
  const auto &a=cards[i];
  int ink=a.ink;
  c.push();c.tr(cx,cy);c.shear(.115);
  float x=(i%4==0?-430:-237),w=(i%4==0||i%4==3?666:474);
  c.clip(x,-285,w,557);
  c.box(x,-285,w,557,blend(black,ink,.21f));
  c.glow(27,95,459,ink,.64f);
  c.disc(0,31,178,black,.68f);
  c.ring(0,31,182,ink,3,.86);
  c.ring(0,31,194,ink,1.6f,.62f,150+f*1.2f,160);
  for(int j=0;j<12;j++)c.box(x,56+16*j,w,1.1f+j*.55f,ink,.3f);
  c.pop();
  float d=1-enter;
  Pose p;
  p.roll=14+5*sinf(i*.4f+f*.107f)-17*d;
  p.tilt=11+7*cosf(f*.07f+i*.2f)+22*d;
  p.yaw=31-f*.84f+i%2*10+60*d+drift*39;
  p.hit=.74f*(1-smooth(i%4,8+i%4,f));
  p.accent=ink;p.stroke=.55f;p.swipe=.49f-.023f*f;
  const auto &l=a.at(0);
  float z=.1f+.9f*enter+.28f*drift;
  fit(l,p,425*z,304*z,{cx-41*d,cy+(i<4?3:-3)+(-242*d+drift*431)*(i<4?1:-1)});
  model(c,l,p,1,5,enter);
 }
 c.push();c.tr(W/2,H/2);c.turn(-2);
 swash(c,0,0,2260,235,black,905);
 c.line(-1110,106,1090,82,hot,6);
 c.line(-1110,-80,1090,-102,mint,2);
 float press=fast(0,7,f);
 c.size(.78f+.22f*press,1);
 int total=0;for(const auto &card:cards)total+=card.count;
 c.push();c.shear(.18f);
 c.text("8 FRAMES",-601,0,102,mint,.5f,5,1);
 c.text(number(total)+" LOADOUTS",305,0,104,paper,.5f,4.5,1,1,1162);
 c.box(-317,-68,12,132,hot);c.box(-291,-68,12,132,hot);
 c.pop();
 if(f<23)shine(c,-286,-61,102*smooth(3,9,f)*(1-smooth(9,21,f)),gold);
 c.pop();
}
// Parse only the relative cut marks used by the game's own title SVG.
// They chip the same places in all three passes through the press.
void cuts(cairo_t *p,const string &s){
 const char *z=s.c_str();float x=0,y=0,x0=0,y0=0;
 auto num=[&](){
  char *end=nullptr;float u=strtof(z,&end);
  if(end==z)throw runtime_error("Unexpected logo path");
  z=end;return u;
 };
 while(*z){
   char action=*z++;
   if(action=='M'||action=='m'){
    if(action=='M'){x=0;y=0;} x0=x=x+num();y0=y=y+num();cairo_move_to(p,x,y);
   }else if(action=='l'){
    while(*z && !isalpha(*z)){x+=num();y+=num();cairo_line_to(p,x,y);}
   }else if(action=='z'){
    x=x0;y=y0;cairo_close_path(p);
   }else throw runtime_error("Unhandled SVG cut mark");
 }
}
struct Closing{
 vector<string> code;
 string play;
 array<string,4> curves;
 void load(){
  istringstream file(contents(string(tmp)+"armoury.qr"));
  file>>play;string row;
  while(file>>row)code.push_back(row);
  if(code.empty())throw runtime_error("Expected QR");
  for(auto &r:code)if(r.size()!=code.size())throw runtime_error("Invalid QR");
  const auto svg=contents("docs/media/title.svg");
  size_t j=0;
  for(auto &s:curves){
    auto a=svg.find(" d=\"",j);if(a==string::npos)throw runtime_error("Missing logo");
    a+=4;j=svg.find('"',a);
    s=svg.substr(a,j-a);
  }
 }
 void mark(Canvas &c,float px,float py,float width,float f)const{
   float intro=1-fast(0,9,f),scale=width/552*(1+.31f*intro);
   c.push();c.tr(px-252*intro,py-48*intro);
   c.size(scale,scale);c.tr(-276,-128);
   auto type=[&](float x,float y,int colour){
    c.push();c.tr(x,y);seven::outline(c.p,curves[0].c_str());c.fill(colour);c.pop();
   };
   for(int i=12;i>=0;i-=3)type(1+i*.59f,3+i*.6f,0x0e081d);
   c.push();
   cairo_rectangle(c.p,-86,-129,737,562);
   cuts(c.p,curves[2]);cuts(c.p,curves[3]);cairo_clip(c.p);
   type(-3-intro*38,1.4f,0x41e2c2);
   type(3.8f+intro*33,3,0xfe225c);
   type(0,0,0xf6f3df);
   if(f>5&&f<28){
     seven::outline(c.p,curves[0].c_str());cairo_clip(c.p);
     c.shear(.18f);c.box((f-5)*33-61,-45,52,334,0xffffff,.61f);
   }
   c.pop();
   c.tr(449,61);
   c.sigil(0,0,113,black);c.sigil(-3,-5,111,hot);
   if(f<32)shine(c,-22,-38,68*smooth(13,16,f)*(1-smooth(16,25,f)),paper);
   c.pop();
 }
 void scan(Canvas &c,float f)const{
   float enter=fast(14,23,f);if(enter<.00001)return;
   int cell=6,width=(int(code.size())+8)*cell;
   int dx=1464+int((1-enter)*550),dy=401;
   c.push();c.tr(dx,dy);
   swash(c,width*.5f,width*.5f+4,width+132,width+195,black,313);
   c.box(7,8,width,width,hot);c.box(0,0,width,width,paper);
   for(int y=0;y<int(code.size());y++)for(int x=0;x<int(code.size());x++){
    if(code[y][x]=='1')cairo_rectangle(c.p,(x+4)*cell,(y+4)*cell,cell,cell);
   }
   c.fill(0x0c071a);
   c.text("SCAN TO MOD",width*.5f,-42,26,mint,.5f,4);
   c.push();c.tr(width*.5f,width+49);c.turn(-4);
   scrawl(c,"HIGH BEAM",0,0,254,46,paper);c.pop();
   c.pop();
 }
 void end(Canvas &c,float f,float length)const{
  const auto &hall=art("corridor");
  float w=c.w,h=c.h;bool t=h>w;
  float size=h/hall.h*(1+.11f*(f/length)+.18f*(1-fast(0,10,f)));
  c.image(hall,(w-hall.w*size)*.5f,(h-hall.h*size)*.5f,hall.w*size,hall.h*size);
  c.box(0,0,w,h,0x070b1d,.33);
  c.glow(.21f*w,.56f*h,t?531:950,hot,.21f);
  c.glow(.88f*w,.5f*h,t?604:899,0x188ba4,.22f);
  cairo_rectangle(c.p,0,0,w,h);
  c.gradient(0,0,0,h,{{0,0x060413,.04},{.47f,0x0c051a,.56f},{.8f,0x050419,.42f},{1,0x070416,.82f}});
  for(int i=0;i<136;i++){
   float x=rnd(701+i)*w+9*sinf(rnd(i+710)*22+f*.034f);
   float y=frac(rnd(479+i)-f*(.0008f+.0018f*rnd(i+159)))*h;
   float a=smooth(0,130,y)*smooth(h,h-122,y)*(.4f+.27f*sinf(.087f*f+i));
   c.disc(x,y,.6f+rnd(i+473)*2.6f,i%5?mint:hot,a);
  }
  float left=t?515:837;
  float cy=t?704:388;
  if(f<21){
   speed(c,{left,cy},947,460,177,paper,.82f*(1-smooth(0,21,f)),.031f*f);
   sparks(c,{left,cy},f/20,hot,1042,47);
  }
  mark(c,left,cy,t?899:1028,f);
  float enter=fast(5,13,f);
  if(enter>.001f){
   c.push();c.tr(left+(1-enter)*303,t?1039:746);c.turn(-4);
   c.size(enter,enter);
   float width=t?878:996;
   swash(c,-6,13,width+75,162,black,45);
   swash(c,0,0,width,141,hot,99);
   c.shear(.16f);
   c.text("PLAY IN YOUR BROWSER",3,2,t?72:86,black,.5f,3.5f,1,1,width*.885f);
   c.pop();
  }
  float cut=smooth(10,18,f);
  if(cut>0){
   float y=(t?1233:912)+18*(1-cut);
   c.text(play,left,y,t?27:30,paper,.5f,0,0,cut,t?908:1110);
   c.text("SOLO DEMO   /   KEYBOARD + MOUSE",left,y+(t?76:61),t?21:19,mint,.5f,2,0,cut,t?834:957);
  }
  if(!t)scan(c,f);
 }
} closing;
} // namespace od
