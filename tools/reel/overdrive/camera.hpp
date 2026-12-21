#pragma once
#include "press.hpp"
namespace od {
// Use the coordinates in the site's packed armoury meshes. Muzzle is negative X, vertical is Z, viewer is on -Y.
struct V{
 float x=0,y=0,z=0;
 V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
 V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
 V operator*(float k)const{return {x*k,y*k,z*k};}
 float dot(V b)const{return x*b.x+y*b.y+z*b.z;}
 V cross(V b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
 float length()const{return sqrtf(dot(*this));}
 V unit()const{return *this*(1/max(length(),1.e-9f));}
};
struct Basis{
 V right,up,into;
 Basis(float yaw=0,float tilt=0,float bank=0){
  auto a=yaw*rad,b=tilt*rad,c=bank*rad;
  V u={cosf(a),-sinf(a),0},v={sinf(b)*sinf(a),sinf(b)*cosf(a),cosf(b)};
  into={sinf(a)*cosf(b),cosf(a)*cosf(b),-sinf(b)};
  right=u*cosf(c)-v*sinf(c);up=v*cosf(c)+u*sinf(c);
 }
 V view(V p)const{return {right.dot(p),up.dot(p),into.dot(p)};}
};
struct Bounds{
 V lo={1e20f,1e20f,1e20f},hi={-1e20f,-1e20f,-1e20f};
 void push(V p){
  lo.x=min(lo.x,p.x);lo.y=min(lo.y,p.y);lo.z=min(lo.z,p.z);
  hi.x=max(hi.x,p.x);hi.y=max(hi.y,p.y);hi.z=max(hi.z,p.z);
 }
 V mid()const{return (lo+hi)*.5f;}
 V size()const{return hi-lo;}
};
struct Face{V a,b,c,n,col;bool light;};
struct Mesh{
 vector<Face> tris; Bounds volume;
 void read(const uint8_t *p,int count){
  tris.reserve(count);
  for(int i=0;i<count;++i,p+=22){
   auto get=[&](int offset){return int16_t(p[offset]|(p[offset+1]<<8))*(1.f/25000);};
   auto point=[&](int offset)->V{return {get(offset),get(offset+2),get(offset+4)};};
   V a=point(0),b=point(6),c=point(12),n=(b-a).cross(c-a);
   if(n.length()<1.e-9f)continue;
   volume.push(a);volume.push(b);volume.push(c);
   tris.push_back({a,b,c,n.unit(),{float(p[18]),float(p[19]),float(p[20])},bool(p[21])});
  }
 }
};
map<string,Mesh> meshes;
struct Part{int slot;const Mesh *mesh;string name;};
struct Look{
 int id,mods,capacity;float rpm;string pair;vector<Part> parts;Bounds bounds;
 const Part* part(int slot)const{for(auto &a:parts)if(a.slot==slot)return &a;return nullptr;}
};
struct Tick{int frame,socket;string label,part;};
struct Card{
 string name,title,type;
 int ink,accent,count;
 map<int,Look> look;
 vector<Tick> ticks;
 const Look& at(int n)const{return look.at(n);}
};
vector<Card> cards;
void catalogue(){
 const auto binary=contents(string(tmp)+"weapons.bin");
 ifstream stream(string(tmp)+"lineup.txt");
 string tag;
 while(stream>>tag){
  if(tag=="mesh"){
   string name;int first,n;
   stream>>name>>first>>n;
   if(size_t(first)+n*22>binary.size())throw runtime_error("Short pack");
   meshes[name].read((const uint8_t*)binary.data()+first,n);
  }else if(tag=="card"){
   auto &c=cards.emplace_back();
   stream>>c.name>>quoted(c.title)>>quoted(c.type)>>hex>>c.ink>>c.accent>>dec>>c.count;
   c.title=upper(c.title);c.name=upper(c.name);c.type=upper(c.type);
  }else if(tag=="tick"){
   auto &v=cards.back().ticks.emplace_back();
   stream>>v.frame>>v.socket>>quoted(v.label)>>quoted(v.part);
   v.label=upper(v.label);v.part=upper(v.part);
  }else if(tag=="look"){
   int id,count;stream>>id;
   auto &v=cards.back().look[id];v.id=id;
   stream>>v.mods>>v.capacity>>v.rpm>>quoted(v.pair)>>count;
   v.pair=upper(v.pair);
   for(int i=0;i<count;i++){
    auto &s=v.parts.emplace_back();stream>>s.slot>>s.name;
    s.mesh=&meshes.at(s.name);
    v.bounds.push(s.mesh->volume.lo);v.bounds.push(s.mesh->volume.hi);
   }
  }else throw runtime_error("Bad record "+tag);
 }
 if(cards.size()!=8 || cards[0].ticks.size()!=10)throw runtime_error("Missing cards");
}
struct Motion{
 V offset={},spin={};float charge=0,reveal=1;
 bool spinOn()const{return spin.dot(spin)>1.e-5f;}
};
struct Pose{
 Pt pivot{};
 float scale=1300,distance=2,yaw=0,tilt=0,roll=0;
 float punch=0,hit=0,stroke=1,swipe=0;
 int accent=mint;
 V target{};
 array<Motion,11> parts{}; // frame body at 0, mount j at j+1
 Motion& slot(int j){return parts.at(j+1);}
 const Motion& slot(int j)const{return parts.at(j+1);}
};
struct Projector{
 Pose pose;
 Basis basis;
 Projector(Pose p):pose(p),basis(p.yaw,p.tilt,p.roll){}
 V project(V p)const{
   V local=basis.view(p-pose.target);float q=max(.05f,pose.distance+local.z);
   float k=pose.scale*pose.distance/q;
   return {pose.pivot.x+k*local.x,pose.pivot.y-k*local.y,-1/q};
 }
 Pt xy(V p)const{auto v=project(p);return {v.x,v.y};}
};
struct Rigid{
 V at,to;
 float a,b,c,d,e,f;bool spin=false;
 Rigid(const Part &piece,const Motion &motion):at(piece.mesh->volume.mid()),to(at+motion.offset),spin(motion.spinOn()){
  a=cosf(motion.spin.x*rad);b=sinf(motion.spin.x*rad);
  c=cosf(motion.spin.y*rad);d=sinf(motion.spin.y*rad);
  e=cosf(motion.spin.z*rad);f=sinf(motion.spin.z*rad);
 }
 V vector(V p)const{
  if(!spin)return p;
  V q{p.x,p.y*a-p.z*b,p.z*a+p.y*b};
  V r{q.x*c+q.z*d,q.y,q.z*c-q.x*d};
  return {r.x*e-r.y*f,r.y*e+r.x*f,r.z};
 }
 V point(V p)const{return vector(p-at)+to;}
};
Bounds measure(const Look &look,const Pose &pose){
 Bounds bounds;Projector view(pose);
 for(auto &p:look.parts){
  Rigid r(p,pose.slot(p.slot));
  for(const auto &t:p.mesh->tris){
   bounds.push(view.project(r.point(t.a)));bounds.push(view.project(r.point(t.b)));bounds.push(view.project(r.point(t.c)));
  }
 }
 return bounds;
}
void fit(const Look &look,Pose &pose,float maxW,float maxH,Pt centre){
 pose.target=look.bounds.mid();pose.pivot={0,0};pose.scale=1;
 auto b=measure(look,pose);
 pose.scale=min(maxW/b.size().x,maxH/b.size().y);
 pose.pivot=centre-Pt{b.mid().x,b.mid().y}*pose.scale;
}
V lift(int s){
 constexpr V axis[]={{.03f,0,.235f},{.01f,-.24f,-.18f},{-.24f,0,0},{.08f,-.275f,.16f},{-.095f,-.21f,.15f},{.15f,-.035f,-.17f},
                     {-.08f,0,-.21f},{.245f,0,-.035f},{-.16f,0,0},{.01f,0,-.2f}};
 return s<0?V{}:axis[s];
}
} // namespace od
