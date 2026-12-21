// Native-resolution key art uses the same press and rig as the motion cuts.
#include "cards.hpp"
using namespace od;
void cover(Canvas &c,bool teaser){
 bool t=c.w<c.h;
 auto &a=cards[0];
 baseCard(c,0);
 Pt centre=t?Pt{508,1030}:Pt{1253,652};
 speed(c,centre,t?828:1107,271,96,paper,.78f,.61f);
 c.push();c.tr(t?518:647,t?352:299);
 c.turn(-7.5);
 chrome(c,"OVERDRIVE",0,0,t?884:1046,t?189:228,a.ink,a.accent,.51f);
 c.pop();
 c.push();c.tr(t?540:542,t?548:493);c.turn(-8);
 swash(c,0,0,699,134,black,221);
 scrawl(c,"WEAPON MODS",0,0,568,82,mint);
 c.pop();
 brand(c,t?335:76,t?144:77,t?400:365);
 const auto &l=a.at(0);
 Pose p;p.yaw=t?23:19;p.tilt=t?12:14;p.roll=t?20:(teaser?11:6);
 p.distance=1.76;p.accent=hot;p.swipe=-.012f;
 if(!teaser){
  for(int j=0;j<10;j++){
    p.slot(j).offset=lift(j)*(t?.62f:.74f);
    if(j==2)p.slot(j).offset.x=-.30f;
  }
 }
 fit(l,p,t?900:1190,t?810:630,centre);
 Projector v(p);
 if(!teaser)for(auto &part:l.parts){
    auto delta=p.slot(part.slot).offset;
    if(delta.length()<.0001f)continue;
    V m=part.mesh->volume.mid();
    auto x=v.xy(m+delta),y=v.xy(m);
    float len=hypotf(y.x-x.x,y.y-x.y);
    auto dir=(y-x)*(1/max(len,1.f));
    for(float j=0;j<len;j+=15)c.line(x+dir*j,x+dir*min(len,j+9),paper,2.8f,.9f);
    c.ring(y.x,y.y,10,paper,2.7f);
 }
 model(c,l,p,1,9);
 shine(c,t?757:876,t?253:174,76,a.accent);
 c.push();c.tr(t?484:372,t?1535:957);c.turn(-5.5);
 float width=t?743:577;
 swash(c,0,0,width+64,134,black,153);
 c.shear(.15f);
 c.text("8 FRAMES", -width*.247f, 0, 43, paper,.5f,2.8,1);
 c.box(-1,-32,5,64,hot);
 c.text("32 BUILDS",width*.24f,0,43,mint,.5f,2.8,1);
 c.pop();
}
int main()try{
 catalogue();
 for(bool t:{false,true}){
  string dir=string(out)+"Cards/"+(t?"Vertical/":"Wide/");
  filesystem::create_directories(dir);
  posters.load(t);
  Canvas c(t?1080:1920,t?1920:1080);
  for(int i=0;i<8;i++){
    poster(c,i,16);
    c.save(dir+pad(1+i)+"-"+cards[i].name+".png");
  }
  for(bool teaser:{false,true}){
    cover(c,teaser);
    c.save(dir+(teaser?"Overdrive-15":"Overdrive")+".png");
  }
 }
 return 0;
}catch(const exception &e){cerr<<e.what()<<"\n";return 1;}
