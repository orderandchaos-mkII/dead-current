#pragma once
#include "model.hpp"
namespace od {
// Fill the missing letters in the game's informal sign alphabet. The main
// capitals below use the project lettering from the original cast reels.
seven::Glyph paint(char c){
 switch(c){
 case 'B':return {79,"M-3 98L9 55L3 51L14 44L19 19L6 17L11 2C57-9 105 5 60 44C108 55 76 111-3 98ZM32 41C67 30 63 12 37 17ZM23 81C71 78 68 47 30 58Z"};
 case 'C':return {76,"M67 35L51 29C69-18 7 44 23 83L63 53L76 66C50 98-4 126 0 73C1 16 91-37 74 20Z"};
 case 'P':return {78,"M-3 100L11 24L0 16L4 3C94-16 102 48 25 61L19 105ZM31 42C63 32 60 16 35 19Z"};
 case 'U':return {80,"M12-3L34 4C32 32 12 87 27 81C41 75 53 46 63-3L84 7C73 57 45 112 12 100C-7 93 3 43 12-3Z"};
 case 'W':return {108,"M-2 4L17-2L20 60L45 3L62 8L63 63L91-5L111 4L67 99L45 103L42 57L22 104L2 98Z"};
 case 'Z':return {76,"M5 20L10 2L82-2L76 17L27 81L70 70L67 95L-6 105L0 82L49 19Z"};
 case ' ':return {22,""};
 default:return seven::brush(c);
 }
}
void scrawl(Canvas &c,const string &title,float x,float y,float w,float h,int color){
 float advance=-3;
 for(auto j:title)advance+=paint(j).width+3;
 c.push();c.tr(x-w*.5f,y-h*.5f);
 c.size(w/advance,h/100);c.shear(.14);c.tr(8,0);
 for(int i=0;i<int(title.size());++i){
   const auto glyph=paint(title[i]);
   c.push();c.tr(0,(rnd(i+25u)-.5f)*6);c.turn(2*rnd(72+i)-1);
   seven::outline(c.p,glyph.strokes);c.fill(color);c.pop();
   c.tr(glyph.width+3,0);
 }
 c.pop();
}
void swash(Canvas &c,float x,float y,float w,float h,int colour,int seed=0,float alpha=1){
 c.push();c.tr(x,y);c.size(w,h);
 for(int k=0;k<3;k++){
  c.move(-.46f,-.44f);
  for(int j=0;j<=30;j++)c.to(j/30.f-.46f,-.44f-.055f*rnd(1000+seed+65*k+j));
  for(int j=0;j<=32;j++)c.to(.54f-.04f*rnd(seed+j+113*k)-j*.0025f, j/32.f*.94f-.46f);
  for(int j=30;j>=0;j--)c.to(j/30.f-.53f,.43f+.04f*rnd(seed+139*k+j));
  for(int j=32;j>=0;j--)c.to(-.45f-.04f*rnd(seed+209*k+j)-j*.0027f, j/32.f*.94f-.46f);
  c.fill(colour,alpha);
 }
 for(int j=0;j<65;j++){
  float a=rnd(224+j+seed),u=j%2?1:-1,t=(rnd(355+j+seed)-.5f)*1.04f;
  float from=(.42f+a*.165f)*u-.08f*t;
  c.poly({{from,t},{from-.14f*u,t-.012f},{from-.26f*u,t+.025f*rnd(seed+76+j)}});
  c.fill(colour,alpha);
 }
 c.pop();
}
void splat(Canvas &c,Pt at,float r,int color,int seed,int n=140,float strength=1){
 for(int j=0;j<n;j++){
   float a=rnd(j+seed)*6.284f,u=rnd(j*193+seed+1);
   float x=at.x+cosf(a)*r*u,y=at.y+sinf(a)*r*u;
   float m=rnd(j+seed+375);
   float d=r*(.003f+.042f*powf(m,6))*(1-.66f*u);
   c.disc(x,y,d,color,strength);
   if(j%2==0)c.disc(x+d*1.8f,y+d*.73f,d*.28f,color,strength);
 }
}
// Chrome with cut vinyl counters. The bevel, return and enamel are separate
// strokes, so the name remains readable through the highlight and hit stop.
void chrome(Canvas &c,const string &t,float x,float y,float w,float h,int ink,int secondary,float glint){
 c.push();c.tr(x,y);c.shear(.19);
 auto path=[&](float x,float y){seven::word(c.p,t,x,y,w,h,5.3f);};
 for(int k=6;k>=0;k--){
   float u=k/6.f;path(-h*.059f*u,h*.115f*u);
   c.stroke(black,h*.092f,1,true);c.fill(black);
 }
 path(-h*.043f,h*.095f);c.fill(ink);
 path(-h*.03f,h*.06f);c.fill(blend(ink,black,.49));
 path(-h*.018f,h*.035f);c.fill(black);
 path(h*.009f,-h*.014f);c.stroke(secondary,max(1.f,h*.008f),1,true);c.fill(secondary);
 path(0,0);
 c.stroke(black,h*.026f,1,true);c.stroke(0xfff4da,h*.009f,1,true);
 float v=h*.51f;
 c.gradient(0,-v,0,v,{{0,0xffffff,1},{.1f,paper,1},{.41f,float(blend(paper,secondary,.26)),1},
   {.485f,0xfffce5,1},{.495f,0xfffce5,1},{.5f,float(blend(ink,0x432040,.32)),1},
   {.52f,float(blend(ink,0xfff1d6,.36f)),1},{.67f,float(blend(paper,ink,.18)),1},{.9f,paper,1},{1,0xffeca5,1}});
 c.push();path(0,0);cairo_clip(c.p);
 for(int i=0;i<4;i++)c.line(-w*.53f,h*(.05f+i*.026f),w*.53f,h*(.05f+i*.026f),black,h*.0045f,.42f);
 // Worn edges and tiny horizontal cuts sit in ink, fixed to the letters.
 for(int i=0;i<int(w*.73f);i++){
  float x=w*(rnd(i+1539)-.5f),y=h*(rnd(71000+i)-.5f),b=rnd(8100+i);
  c.line(x,y,x+w*(.0008f+.018f*powf(b,9)),y-h*.007f,black,.7f+1.85f*rnd(28+i),.55f);
 }
 if(glint>0&&glint<1){
   c.tr(w*(glint*1.6f-.8f),0);c.shear(.26);
   c.box(-w*.052f,-h,w*.073f,h*2,0xffffff,.53f);
   c.box(w*.036f,-h,w*.014f,2*h,0xffffff,.63f);
 }
 c.pop();c.pop();
}
void shine(Canvas &c,float x,float y,float r,int color,float a=1){
 if(r<=.05f||a<.01f)return;
 c.glow(x,y,r,color,.65f*a);
 c.push();c.tr(x,y);c.turn(-6);
 for(int j=0;j<4;j++){
  c.poly({{0,-r*.064f},{r*(j%2?.85f:1.45f),0},{0,r*.058f}});
  c.fill(0xffffef,a);c.turn(90);
 }
 c.disc(0,0,r*.1f,paper,a);c.pop();
}
void brand(Canvas &c,float x,float y,float wid,float a=1){
 c.sigil(x+wid*.087f,y,wid*.17f,hot);c.logo(x+wid*.606f,y,wid*.788f,paper,a);
}
void speed(Canvas& c,Pt from,float size,int seed,int n,int col,float opacity,float phase){
 for(int j=0;j<n;j++){
   float a=rnd(seed+j)*2*pi;
   float u=cosf(a),v=sinf(a);
   float f=frac(rnd(seed+723+j)+phase);
   float d=(.42f+.62f*f)*size;
   float width=(.001f+.008f*powf(rnd(seed+6941+j),5))*size;
   float len=(.02f+powf(rnd(j+367+seed),2)*.47f)*size;
   Pt origin=from+Pt{u,v}*d;
   c.poly({origin,origin+Pt{u,v}*len+Pt{-v,u}*width,origin+Pt{u,v}*(len+width*4)});
   c.fill(col,opacity*min(1.f,(1-f)*7)*min(1.f,f*7));
 }
}
void sparks(Canvas &c,Pt at,float t,int col,float radius,int seed){
 if(t<0||t>=1)return;
 for(int i=0;i<42;i++){
   float a=rnd(i+seed)*6.284f;
   float len=radius*(.25f+rnd(51+i+seed)*.75f);
   float f=fast(0,1.24f,t);
   Pt d{cosf(a),sinf(a)},ori=at+Pt{0,t*t*radius*.23f};
   Pt b=ori+d*(f*len),p=b-d*(len*(1-t)*(.02f+powf(rnd(207+i+seed),3)*.28f));
   c.line(p,b,i%3?col:paper,1+rnd(310+i+seed)*3,1-t*t);
 }
}
} // namespace od
