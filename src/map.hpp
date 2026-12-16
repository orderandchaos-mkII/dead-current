#pragma once
#include "render.hpp"

namespace dc {
namespace chart {
struct Contour {
    Vec a,b;
    bool major;
};
// Contour the 2 m height grid once per district. In a saddle the NW-SE
// diagonal is continuous, just as in elevation() and the district mesh.
inline vector<Contour> relief(WorldState bits) {
    vector<Contour> result;
    for(float z=-90;z<90;z+=2) for(float x=-90;x<90;x+=2) {
        Vec p[]={{x,z},{x+2,z},{x+2,z+2},{x,z+2}};
        float h[4];
        for(int i=0;i<4;i++) h[i]=elevation(p[i],bits);
        auto range=std::minmax_element(h,h+4);
        constexpr float step=1.5f;
        for(int n=std::max(1,int(*range.first/step)+1);n*step<=*range.second;n++) {
            float y=n*step;
            Vec cut[4];
            int count=0;
            for(int i=0;i<4;i++) {
                int j=(i+1)%4;
                if((h[i]<y)!=(h[j]<y))
                    cut[count++]=p[i]+(p[j]-p[i])*((y-h[i])/(h[j]-h[i]));
            }
            for(int i=0;i<count;i+=2) result.push_back({cut[i],cut[i+1],n%2==0});
        }
    }
    return result;
}
} // namespace chart

inline void districtChart(Ui &ui,WorldState bits,float left,float top,float size) {
    const auto &d=world(bits);
    const float scale=size/180, right=left+size,bottom=top+size;
    const Vec centre{left+size*.5f,top+size*.5f};
    auto at=[&](Vec p){return centre+p*scale;};
    constexpr Color paper{.053f,.109f,.138f}, key{.024f,.042f,.065f};
    constexpr Color asphalt{.54f,.63f,.62f}, path{.9f,.74f,.51f}, timber{.91f,.77f,.56f};
    ui.rect(left,top,size,size,paper);
    if(ui.data.empty())return;
    // Reuse the UI atlas texel for solid ink, including diagonal strokes.
    const Flat solid=ui.data.back();
    auto line=[&](Vec a,Vec b,float w,Color c,float alpha=1,float cap=.2f) {
        float len=dist(a,b);
        if(len<.01f) return;
        Vec along=(b-a)*(1/len),side=Vec{-along.z,along.x}*(w*.5f);
        a=a-along*cap;
        b=b+along*cap;
        for(Vec p:{a+side,b+side,b-side,b-side,a-side,a+side})
            ui.data.push_back({2*p.x/ui.w-1,1-2*p.z/ui.h,solid.u,solid.v,c.x,c.y,c.z,alpha});
    };
    // Flooded ground, the grove canopy and the underlying relief.
    const Vec bank=at({30,0});
    ui.rect(bank.x,bank.z,right-bank.x,bottom-bank.z,{.059f,.19f,.267f});
    for(int i=0;i<23;i++) for(float x=bank.x+6+(i%2)*14;x<right-14;x+=29)
        ui.rect(x,bank.z+5+i*10.6f,12,1,blue,.16f);
    ui.rect(bank.x,bank.z,1,bottom-bank.z,blue,.31f);
    ui.rect(bank.x,bank.z,right-bank.x,1,blue,.31f);
    static const auto contours=[] {
        array<vector<chart::Contour>,districtCount> all;
        for(int i=0;i<districtCount;i++) all[i]=chart::relief(WorldState(0,i));
        return all;
    }();
    for(auto &c:contours[bits.district==1])
        line(at(c.a),at(c.b),c.major?1.14f:1,mint,c.major?.24f:.13f);
    for(auto &b:d.bushes) {
        auto p=at(b);
        ui.rect(p.x-1,p.z-1,2,2,mint,.17f);
    }
    for(auto &b:d.trunks) {
        auto p=at(b);
        ui.rect(p.x-2,p.z,4,2,mint,.23f);
        ui.rect(p.x-1,p.z-2,2,2,mint,.23f);
    }
    for(int i=-9;i<=9;i++) {
        float alpha=i%3?.07f:.19f;
        ui.rect(centre.x+i*10*scale,top,1,size,gray,alpha);
        ui.rect(left,centre.z+i*10*scale,size,1,gray,alpha);
    }
    // Overprinted danger zones.
    for(int i:{1,3}) {
        Vec p=at(d.rooms[i])-Vec{17,17}*scale;
        float span=34*scale;
        ui.rect(p.x,p.z,span,span,orange,.16f);
        for(float t=0;t<span*2;t+=8) {
            float a=std::max(0.f,t-span), b=std::min(t,span);
            line(p+Vec{a,b},p+Vec{b,a},1,orange,.26f);
        }
        ui.rect(p.x,p.z,span,1,orange,.58f);
        ui.rect(p.x,p.z+span,span,1,orange,.58f);
        ui.rect(p.x,p.z,1,span,orange,.58f);
        ui.rect(p.x+span,p.z,1,span,orange,.58f);
    }
    // Keep door openings, low walls and obstacles legible at pocket-map size.
    for(auto &r:d.rooms) {
        Vec p=at(r);
        ui.rect(p.x-r.w*scale*.5f,p.z-r.d*scale*.5f,r.w*scale,r.d*scale,gray,.14f);
    }
    for(auto &b:d.blocks) {
        if(b.y || std::max(b.w,b.d)<1.8f) continue;
        Vec p=at(b);
        float w=std::max(1.4f,b.w*scale),h=std::max(1.4f,b.d*scale);
        bool wall=std::min(b.w,b.d)<.6f;
        ui.rect(p.x-w*.5f,p.z-h*.5f,w,h,wall?white:gray,wall?.72f:.39f);
    }
    enum {Roadway=1, Trail, Boardwalk, Pavement};
    // Ink every casing first. Neighbouring lanes meet without seams at a fork.
    auto road=[&](Vec a,Vec b,int kind,float r,bool outline) {
        float width=kind==Roadway?r*2.25f:kind==Pavement?2.7f:kind==Trail?1.9f:4.5f;
        if(outline) {
            line(a,b,width+2,key,1,width*.47f+.85f);
        } else if(kind==Roadway || kind==Pavement) {
            line(a,b,width,kind==Roadway?asphalt:gray,1,width*.47f);
        } else {
            float len=dist(a,b);
            if(len<.01f)return;
            Vec along=(b-a)*(1/len);
            int n=std::max(1,int(std::round(len/(kind==Trail?7.f:3.6f))));
            for(int j=0;j<n;j++) {
                Vec p=a+along*((j+.5f)*len/n);
                Vec tick=kind==Trail?along*(.27f*len/n):Vec{along.z,-along.x}*(width*.5f);
                line(p-tick,p+tick,kind==Trail?width:2,kind==Trail?path:timber,.92f);
            }
        }
    };
    for(bool outline:{true,false}) for(auto &p:d.paths)
        road(at(p),at({p.endX,p.endZ}),p.kind,p.r,outline);
    for(int i=0;i<int(d.rooms.size());i++) {
        auto &r=d.rooms[i];
        Vec p=at(r);
        // Reserve room around every job marker, even before accepting it.
        for(auto &job:jobs) if(job.district==bits.district && job.building==i) {
            float dy=(d.sites[job.site].z-r.z)*scale;
            p.z+=(dy<0?1:-1)*std::max(0.f,17-std::abs(dy));
        }
        float tw=ui.measure(r.name,12);
        ui.rect(p.x-tw*.5f-4,p.z-8,tw+8,16,key,.96f);
        ui.text(p.x,p.z-6,r.name,12,white,.5f);
    }
    if(!bits.district) {
        Vec p=at(kioskArea);
        ui.rect(p.x-18,p.z-9,36,18,key,.95f);
        ui.rect(p.x-18,p.z+8,36,1,orange,.95f);
        ui.text(p.x,p.z-6,"FUEL",12,orange,.5f);
    }
    // Scale, compass and a small route key on the outer margin.
    for(int i=0;i<=18;i++) {
        float n=i%3?3:7;
        ui.rect(left+i*10*scale,top,1,n,gray,.65f);
        ui.rect(left+i*10*scale,bottom-n,1,n,gray,.65f);
        ui.rect(left,top+i*10*scale,n,1,gray,.65f);
        ui.rect(right-n,top+i*10*scale,n,1,gray,.65f);
    }
    ui.rect(left+8,top+8,26,44,key,.92f);
    ui.text(left+21,top+11,"N",14,mint,.5f);
    Vec tip{left+21,top+27};
    line(tip,tip+Vec{-6,15},2,mint);
    line(tip,tip+Vec{6,15},2,mint);
    line(tip,tip+Vec{0,12},1,mint);
    float bar=20*scale;
    ui.rect(right-52-bar,top+8,44+bar,18,key,.93f);
    ui.text(right-42,top+11,"20 M",11,white);
    ui.rect(right-46-bar,top+17,bar,2,white);
    for(int i=0;i<=2;i++)ui.rect(right-46-bar+i*bar/2,top+14,1,5,white);
    float x=centre.x-117,z=bottom-16;
    ui.rect(x-7,z-9,234,18,key,.96f);
    for(int i:{Roadway,Trail,Boardwalk}) {
        for(bool outline:{true,false}) road({x,z},{x+22,z},i,1.85f,outline);
        ui.text(x+29,z-5,i==Roadway?"ROAD":i==Trail?"TRAIL":"TIMBER",11,white);
        x+=73;
    }
}
} // namespace dc
