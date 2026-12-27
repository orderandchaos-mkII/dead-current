// Orthographic plate from the game's packed 16-byte district stream.
// Both the in-game maps and the Field Atlas use these exact samples.
// One implementation per standalone baker, independent of a GL context.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <zlib.h>
#include "../../src/district-instances.hpp"
#include "../../src/district-pages.hpp"
namespace {
using namespace std;
using Byte=unsigned char;
constexpr int W=288*12,H=416*12;
float scale=12,halfW=144,halfH=208;
struct Colour {
    float r,g,b;
    Colour operator*(float v)const{return {r*v,g*v,b*v};}
    Colour operator+(Colour v)const{return {r+v.r,g+v.g,b+v.b};}
};
struct RGB {Byte r,g,b;};
Byte clip(float a){return Byte(clamp(a,0.f,255.f));}
RGB pack(Colour c){return {clip(c.r),clip(c.g),clip(c.b)};}
Colour unpack(RGB c){return {float(c.r),float(c.g),float(c.b)};}
Colour mix(Colour a,Colour b,float v){return a*(1-v)+b*v;}
struct Vertex {
    int16_t x,y,z;
    RGB colour;
    int8_t nx,ny,nz;
    Byte material,u,v,w;
};
static_assert(sizeof(Vertex)==16);
struct P {
    float x,y,h;
    P(Vertex a,float ox,float oz):x((halfW+ox+a.x/512.f)*scale),y((halfH+oz+a.z/512.f)*scale),h(a.y/512.f){}
};
// The Studio batcher spatially sorts the mesh. Recover roofs from the
// packed horizontal tar faces independently of the grouping and colours.
enum class Family : uint8_t { other, road, fence, crossing, crown, verge, poles, boundary, line, van, field };
enum class Access : uint8_t { none, interior, foyer, sealed };
struct Roof {
    string id;
    Access access;
    float x,z,w,d,c,s;
    int corners=0,group=0;
    float error=0;
    bool matches(float wx,float wz) const {
        const float dx=wx-x,dz=wz-z;
        return abs(c*dx+s*dz)<=w/2+.01f && abs(-s*dx+c*dz)<=d/2+.01f;
    }
    void vertex(float wx,float wz){
        const float dx=wx-x,dz=wz-z;
        const float u=c*dx+s*dz, v=-s*dx+c*dz;
        // Slabs overhang the outside grid by ten centimetres on each side.
        const float e=hypot(abs(u)-.1f-w/2,abs(v)-.1f-d/2);
        if(e<.012f){
            corners|=1<<((u>0?1:0)+(v>0?2:0));
            error=max(error,e);
        }
    }
};
vector<Roof> roofs;
void readIndex(){
    int plots;
    if(!(cin>>plots) || plots<=0 || plots>4096)throw runtime_error("Missing mesh index");
    for(int i=0;i<plots;i++){
        Roof r; string access; float theta;
        if(!(cin>>r.group>>r.id>>r.x>>r.z>>r.w>>r.d>>theta>>access) || r.w<2 || r.d<2)
            throw runtime_error("Invalid survey");
        r.c=cos(theta);r.s=sin(theta);
        r.access=access=="interior"?Access::interior:access=="foyer"?Access::foyer:Access::sealed;
        roofs.push_back(r);
    }
}
struct Pixel {float h=-100;RGB c{};Byte m=0;Family group{};Access access{};};
// Independently rasterise the roof faces into an ID buffer. A covered
// centre alone would not prove that the displayed footprint was right.
vector<uint16_t> roofPixels(W*H);
void audit(){
    int n=0,samples=0;
    float error=0;
    for(auto &r:roofs){
        n++;
        if(r.corners!=15)throw runtime_error("No continuous eaves at the declared corners of "+r.id);
        error=max(error,r.error);
        for(int i=-8;i<=8;i++)for(int j=-8;j<=8;j++){
            float u=r.w*i/16.f,v=r.d*j/16.f;
            int x=int((r.x+r.c*u-r.s*v+halfW)*scale),y=int((r.z+r.s*u+r.c*v+halfH)*scale);
            if(x<0 || x>=W || y<0 || y>=H || !roofPixels[y*W+x] || roofs[roofPixels[y*W+x]-1].group!=r.group)
                throw runtime_error("Missing roof surface inside "+r.id);
            samples++;
        }
    }
    cout<<"{\"roofs\":"<<n<<",\"samples\":"<<samples<<",\"cornerErrorMm\":"<<ceil(error*10000)/10<<"}\n";
}
vector<Pixel> world(W*H);
vector<array<Byte,4>> mask(2048*2048);
void triangle(Vertex v,Vertex b,Vertex c,float ox,float oz){
    P a(v,ox,oz),p(b,ox,oz),q(c,ox,oz);
    const float ux=p.x-a.x,uy=p.y-a.y,vx=q.x-a.x,vy=q.y-a.y,det=ux*vy-vx*uy;
    if(fabs(det)<.001f)return;
    const int l=max(0,int(floor(min({a.x,p.x,q.x})))),r=min(W-1,int(max({a.x,p.x,q.x})));
    const int t=max(0,int(floor(min({a.y,p.y,q.y})))),d=min(H-1,int(max({a.y,p.y,q.y})));
    const float light=clamp(.72f+(.34f*v.ny+.29f*v.nz-.23f*v.nx)/127,.52f,1.22f);
    RGB rgb=pack(unpack(v.colour)*light);
    uint16_t mark=0;
    if(v.material==13 && v.ny>125 && v.y==b.y && v.y==c.y) {
        const float midX=ox+(v.x+b.x+c.x)/1536.f, midZ=oz+(v.z+b.z+c.z)/1536.f;
        for(auto &roof:roofs)if(roof.matches(midX,midZ)){
            for(auto u:{v,b,c})roof.vertex(ox+u.x/512.f,oz+u.z/512.f);
            mark=uint16_t(&roof-roofs.data()+1);
            break;
        }
    }
    auto family=v.material==4?Family::crown:v.material==3?Family::road:Family::other;
    for(int y=t;y<=d;y++)for(int x=l;x<=r;x++){
        float dx=x+.5f-a.x,dy=y+.5f-a.y;
        float u=(dx*vy-dy*vx)/det,w=(ux*dy-uy*dx)/det;
        if(u<-.00001f||w<-.00001f||u+w>1.00001f)continue;
        auto &s=world[x+y*W];
        float z=a.h+u*(p.h-a.h)+w*(q.h-a.h);
        if(mark)roofPixels[x+y*W]=mark;
        if(z>=s.h)s={z,rgb,v.material,family,Access::none};
    }
}
void readMesh(const string &path){
    gzFile f=gzopen(path.c_str(),"rb");
    if(!f)throw runtime_error("Missing district mesh");
    auto load=[&](void *p,size_t size){if(gzread(f,p,unsigned(size))!=int(size))throw runtime_error("Short stream");};
    float header[2];load(header,sizeof header);
    if(!(header[0]>0&&header[0]<=4096&&header[1]>3&&header[1]<16777216))throw runtime_error("Invalid header");
    vector<float> batches(int(header[0])*6);
    load(batches.data(),batches.size()*4);
    size_t range=0;
    int head=3;
    for(size_t j=0;j<batches.size()/6;j++){
        const float *b=batches.data()+j*6;
        if(b[0]!=head || !(b[1]>0) || int(b[1])%3)throw runtime_error("Incomplete draw list");
        head+=int(b[1]);
    }
    if(head!=int(header[1]))throw runtime_error("Unaccounted scenery");
    vector<Vertex> block(3*8192);
    bool shared=false,paged=false;
    for(int i=0;i<int(header[1]);){
        int n=min(int(header[1])-i,int(block.size()));
        if(n%3)throw runtime_error("Incomplete faces");
        load(block.data(),n*sizeof(Vertex));
        if(!i){
            const auto *sky=reinterpret_cast<const Byte*>(block.data());
            shared=dc::DistrictInstances::marked(sky);
            paged=dc::DistrictPageIndex::marked(sky);
        }
        for(int j=i?0:3;j<n;j+=3){
            while(range+1<batches.size()/6 && batches[6*(range+1)]<=i+j)range++;
            const float level=batches[6*range+5];
            if(level==2 || level==5 || (level==3 && scale<12))continue;
            triangle(block[j],block[j+1],block[j+2],batches[6*range+2],batches[6*range+3]);
        }
        i+=n;
    }
    load(mask.data(),mask.size()*4);
    if(shared) {
        dc::DistrictInstances models;
        models.read(load,[&](const auto &points,const auto &v,const auto &t){
            // Use a local origin snapped to the same grid as the renderer.
            const float x=points[0].x,z=points[0].z;
            const auto normal=[](float a){return int8_t(round(a*127.f/32767.f));};
            const auto vertex=[&](dc::V3 p) {
                return Vertex{int16_t(round((p.x-x)*512)),int16_t(round(p.y*512)),int16_t(round((p.z-z)*512)),
                    {v.rgb[0],v.rgb[1],v.rgb[2]},normal(v.normal[0]*t.cosine+v.normal[2]*t.sine),
                    normal(v.normal[1]),normal(v.normal[2]*t.cosine-v.normal[0]*t.sine),v.material,0,0,0};
            };
            triangle(vertex(points[0]),vertex(points[1]),vertex(points[2]),x,z);
        });
    }
    if(paged)dc::DistrictPageIndex{}.read(load,int(header[1]));
    if(gzgetc(f)!=-1 || !gzeof(f) || gzclose(f)!=Z_OK)throw runtime_error("Bad mesh");
}
float height(int x,int y){return world[clamp(y,0,H-1)*W+clamp(x,0,W-1)].h;}
// Both treatments consume the same visible fragment at the same
// sample centre. The ground lookup uses the gameplay UV transform
// and bilinear filtering of the actual 2048² RGBA survey texture.
array<float,4> pavement(int x,int y){
    float tx=(.5f*(x*2+1)/scale-halfW)*2+1023.5f;
    float ty=(.5f*(y*2+1)/scale-halfH)*2+1023.5f;
    int u=int(tx),v=int(ty);
    float dx=tx-u,dy=ty-v;
    int i=v*2048+u;
    array<float,4> value;
    for(int k=0;k<4;k++){
        float a=mask[i][k]*(1-dx)+mask[i+1][k]*dx;
        float b=mask[i+2048][k]*(1-dx)+mask[i+2049][k]*dx;
        float t=(a+(b-a)*dy)/255;
        if(k){
            t=clamp((t-.085f)/.845f,0.f,1.f);
            t=t*t*(3-2*t);
        }
        value[k]=t;
    }
    return value;
}
float tone(RGB c){return (.3f*c.r+.58f*c.g+.12f*c.b)/255;}
} // namespace
