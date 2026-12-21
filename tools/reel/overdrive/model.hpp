#pragma once
#include "camera.hpp"
namespace od {
// A small double-sided, perspective-correct rasterizer. Each pixel has a
// surface index as well as a depth so folds print differently from outlines.
struct Surface{V n;int col;bool light;float opacity=1;};
struct Sample{float depth=0;int id=0;};
int samples=3;
struct Raster{
 int w,h,x0,y0,ss;
 const Pose &pose;
 Projector lens;
 vector<Sample> grid;
 vector<Surface> surfaces;
 Raster(const Canvas &im,const Look &l,const Pose &pose):pose(pose),lens(pose){
  auto b=measure(l,pose);ss=samples;
  x0=max(0,int(b.lo.x)-4);y0=max(0,int(b.lo.y)-4);
  w=max(0,min(im.w,int(b.hi.x)+5)-x0)*ss;
  h=max(0,min(im.h,int(b.hi.y)+5)-y0)*ss;
  if(w==0||h==0)return;
  grid.resize(w*h);
  surfaces.push_back({{},0,false});
  for(const auto &k:l.parts)draw(k);
 }
 V project(V q)const{
   auto v=lens.project(q);
   return {(v.x-x0)*ss-.5f,(v.y-y0)*ss-.5f,v.z};
 }
 void triangle(V a,V b,V c,int index){
   int i=max(0,int(ceilf(min({a.x,b.x,c.x})))),j=min(w-1,int(floorf(max({a.x,b.x,c.x}))));
   int k=max(0,int(ceilf(min({a.y,b.y,c.y})))),m=min(h-1,int(floorf(max({a.y,b.y,c.y}))));
   if(i>j||k>m)return;
   V u=b-a,v=c-a;
   float det=u.x*v.y-u.y*v.x;
   if(fabsf(det)<.0002f)return;
   float r=v.y/det,s=-v.x/det,t=-u.y/det,f=u.x/det;
   for(int y=k;y<=m;y++){
    auto *o=grid.data()+y*w;
    float g=(i-a.x)*r+(y-a.y)*s,l=(i-a.x)*t+(y-a.y)*f;
    for(int x=i;x<=j;x++,g+=r,l+=t){
     if(g<-.000018f||l<-.000018f||g+l>1.000018f)continue;
     float depth=a.z+g*u.z+l*v.z;
     // Some enamel plates meet the same plane as the steel backing.
     // Stable draw order stops those coplanar layers crawling during a pan.
     if(depth<=o[x].depth+1.2e-6f)o[x]={depth,index};
    }
   }
 }
 void draw(const Part &p){
   auto &motion=pose.slot(p.slot);
   auto axis=Rigid(p,motion);
   auto accent=pose.accent;
   const float lit=motion.charge;
   for(auto &t:p.mesh->tris){
    V n=lens.basis.view(axis.vector(t.n));
    V centre=axis.point((t.a+t.b+t.c)*(1.f/3));
    V eye=lens.basis.view(centre-pose.target)+V{0,0,pose.distance};
    if(eye.dot(n)>0)n=n*(-1);
    float key=n.dot({-.37,.74,-.56});
    float face=max(0.f,-n.z);
    float blueLight=max(0.f,n.dot({-.78f,.56f,.19f}));
    float pink=max(0.f,n.dot({.86f,.42f,.26f}));
    float spec=powf(sat(n.dot({-.22f,.58f,-.784f})),18);
    float edge=powf(1-face,4);
    float lum=.58f+.16f*face+.21f*max(0.f,key)+.19f*smooth(.1f,.23f,key)+.08f*smooth(.56f,.71f,key);
    V col=t.col*lum+V{4,2,11}+V{18,88,104}*blueLight+V{150,3,50}*pink+V{91,72,52}*spec;
    col=col+V{float(red(accent)),float(green(accent)),float(blue(accent))}*(.35f*edge);
    if(t.light)col=t.col*1.33f+V{7,22,22};
    float sheen=smooth(.102f,0.f,fabsf(eye.x+.4f*eye.y-pose.swipe));
    col=col+V{65,67,72}*(sheen*(.42f+.58f*face))+V{80,185,166}*lit+V{130,77,22}*(pose.hit*max(.04f,-n.x));
    col=col+V{175,132,112}*pose.punch;
    int i=int(surfaces.size());
    surfaces.push_back({n,rgb(col.x,col.y,col.z),t.light,motion.reveal});
    triangle(project(axis.point(t.a)),project(axis.point(t.b)),project(axis.point(t.c)),i);
   }
 }
 int colour(int x,int y,const Sample &m)const{
  const auto &s=surfaces[m.id];
  float line=0,edge=0,shade=0;
  float slope=m.depth*m.depth/pose.scale*pose.distance;
  const int b=max(1,int(ss*pose.stroke+.5f)),d=ss*4;
  auto neighbour=[&](const Sample &a,int side){
   if(m.id==a.id)return;
   if(!a.id){line=1;return;}
   float depth=a.depth-m.depth;
   if(depth>6*slope || depth< -7*slope){line=1;return;}
   float alignment=abs(s.n.dot(surfaces[a.id].n));
   if(alignment<.82f && !s.light){
    line=max(line,.90f-.27f*alignment);
    if(side>0 && s.n.y>.52)edge=max(edge,.34f);
   }
  };
  int i=y*w+x;
  if(x>=b&&x<w-b&&y>=b&&y<h-b){
   neighbour(grid[i-b],1);neighbour(grid[i+b],-1);
   neighbour(grid[i-b*w],1);neighbour(grid[i+b*w],-1);
  }
  if(!s.light&&x>d&&y>d&&x<w-d&&y<h-d){
   float delta=9*slope;
   const float occlusion=.083f;
   shade=occlusion*((grid[i-d].depth<m.depth-delta)+(grid[i+d].depth<m.depth-delta)
                   +(grid[i-d*w].depth<m.depth-delta)+(grid[i+d*w].depth<m.depth-delta));
  }
  int c=blend(s.col,0x180d25,shade);
  if(line)c=blend(c,0x140c23,line*.91f);
  if(edge)c=blend(c,paper,edge);
  return c;
 }
 void plate(Canvas &im,float outline,int style,float alpha=1){
  if(w<=0||h<=0)return;
  int width=w/ss,height=h/ss;
  vector<uint32_t> fill(width*height);
  vector<uint8_t> mask(width*height);
  int n=ss*ss;
  for(int y=0;y<height;y++)for(int x=0;x<width;x++){
   int r=0,g=0,b=0,a=0;float opacity=0;
   for(int j=0;j<ss;j++)for(int k=0;k<ss;k++){
     int u=x*ss+k,v=y*ss+j;
     auto m=grid[u+w*v];if(!m.id)continue;
     opacity+=surfaces[m.id].opacity;
     int c=colour(u,v,m);r+=red(c);g+=green(c);b+=blue(c);a++;
   }
   if(!a)continue;
   float dust=(rnd(114839u*(x+x0)+5791u*(y+y0))-.5f)*.11f;
   float screen=.99f+dust-.035f*((x+x0+2*(y+y0))%5==0);
   float mult=screen/a;
   int c=rgb(r*mult,g*mult,b*mult);
   int z=width*y+x;
   fill[z]=uint32_t(c);
   mask[z]=uint8_t(opacity*255/n+.5f);
  }
  im.flush();
  // Widen the silhouette once in each direction. The offset ink shadow and
  // keyline follow the sub-pixel mask, including the gaps in stocks and grips.
  int pad=max(1,int(outline)),swell=pad*2+2;
  int W=width+2*swell,H=height+2*swell;
  vector<int> acc(W*H);
  for(int j=0;j<height;j++){
   int v=0;for(int k=0;k<width;k++){v+=mask[j*width+k];acc[(swell+j)*W+k+swell]=v;}
   for(int k=width+swell;k<W;k++)acc[(swell+j)*W+k]=v;
  }
  for(int j=1;j<H;j++){
   int *row=&acc[j*W];for(int k=0;k<W;k++)row[k]+=row[k-W];
  }
  auto coverage=[&](int x,int y,int r){
    if(x+r>=W||x-r<1||y+r>=H||y-r<1)return 0.f;
    int *u=acc.data()+W*(y+r)+x;
    int *v=u-W*(2*r+1);
    return sat((u[r]-u[-1-r]-v[r]+v[-1-r])*(1.f/((2*r+1)*255)));
  };
  int widthKey=style==1?int(pad*.60f):0;
  for(int y=max(-swell,-y0);y<min(height+swell,im.h-y0);y++){
   auto line=im.pix.data()+(y+y0)*im.w+x0;
   for(int x=max(-swell,-x0);x<min(width+swell,im.w-x0);x++){
    int q=x+swell,t=y+swell,c=line[x]&0xffffff,original=c;
    if(style==1){
     float shadow=coverage(q+pad,t-pad,pad);
     if(shadow)c=blend(c,0x090616,shadow);
    }else{
     float shadow=coverage(q+pad/2,t-pad,pad);
     if(shadow)c=blend(c,0x050517,shadow*.80f);
    }
    float outer=coverage(q,t,pad);
    if(outer)c=blend(c,style==1?0xfff4d8:0x090719,outer);
    if(widthKey)c=blend(c,0x0b0719,coverage(q,t,widthKey));
    if(x>=0&&y>=0&&x<width&&y<height){
     int z=y*width+x;
     if(mask[z])c=blend(c,fill[z],mask[z]/255.f);
    }
    line[x]=0xff000000u|uint32_t(alpha<1?blend(original,c,alpha):c);
   }
  }
  im.dirty();
 }
};
void model(Canvas &c,const Look &l,Pose p,int style=0,float edge=5,float alpha=1){
 Raster r(c,l,p);r.plate(c,edge,style,alpha);
}
} // namespace od
