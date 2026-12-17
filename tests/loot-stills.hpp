#pragma once
#include "stills.hpp"
#include <filesystem>
namespace dc {
// Side-by-side proof with the actual game lighting, UVs and turntable.
// A common camera and scale per row makes the silhouette comparison fair.
inline void containerSheets(App &app,const string &folder,int target,bool distant=false) {
    auto &r=app.scene;
    auto &ui=app.ui;
    constexpr int width=2160,height=1800;
    Sheet frame(width,height);
    if (target!=width) throw std::runtime_error("Unexpected sheet resolution");
    ui.w=width;ui.h=ui.clipBottom=height;ui.clipTop=0;
    r.displayWidth=width;r.displayHeight=height;r.outline=1;
    r.resize(1056,768);
    FindArt alternate;
    const string studies=folder+"../containers-local.bin.gz";
    const bool compareLocal=std::filesystem::is_regular_file(studies);
    if(compareLocal)alternate.read(studies,true);
    const string suffix=distant?"-distant":"";
    const string tier=distant?"DISTANT":"NATIVE RENDER";
    auto name=[](int id) {
        if (id<surfaceItems) return string(items[id].name);
        for (const Site &s:sites) if (id==surfaceItems+int(s.pool))return string(s.name);
        throw std::runtime_error("Unplaced container "+std::to_string(id));
    };
    auto clear=[&](string title,string detail) {
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        glViewport(0,0,width,height);
        glDisable(GL_DEPTH_TEST);
        glClearColor(.049f,.058f,.098f,1);
        glClear(GL_COLOR_BUFFER_BIT);
        ui.rect(54,42,8,44,pink);
        ui.text(82,43,"DEAD CURRENT    /    "+title,36,white);
        ui.text(width-54,53,detail,22,mint,1);
    };
    constexpr Color pale{.96f,.882f,.729f};
    struct Pane {
        int x,y,w,h;
        vector<Vertex> verts;
        V3 span;
    };
    auto tile=[&](const FindArt &art,int id,bool opened,int x,int y,int w,int h,float tilt,float yaw) {
        Pane pane{x,y,w,h,art.models[id][opened].detail[distant],{}};
        float a=std::cos(yaw),b=std::sin(yaw),c=std::cos(tilt),d=std::sin(tilt);
        auto rot=[&](V3 p) {
            float z=b*p.x+a*p.z;
            return V3{a*p.x-b*p.z,c*p.y-d*z,d*p.y+c*z};
        };
        V3 lo{99,99,99},hi{-99,-99,-99};
        for (auto &v:pane.verts) {
            v.p=rot(v.p);v.n=rot(v.n);
            lo={std::min(lo.x,v.p.x),std::min(lo.y,v.p.y),std::min(lo.z,v.p.z)};
            hi={std::max(hi.x,v.p.x),std::max(hi.y,v.p.y),std::max(hi.z,v.p.z)};
        }
        V3 mid=(lo+hi)*.5f;
        pane.span=hi+lo*(-1);
        for (auto &v:pane.verts)v.p=v.p+mid*(-1);
        ui.rect(x,y,w,h,{.107f,.13f,.185f});
        return pane;
    };
    auto panels=[&](vector<Pane> &panes) {
        ui.flush();
        float gain=1000;
        for (auto &p:panes)gain=std::min({gain,1.99f*p.w/p.h/p.span.x,1.97f/p.span.y,3.84f/p.span.z});
        for (auto &p:panes) {
            for (auto &v:p.verts)v.p=v.p*gain+V3{0,1.125f,0};
            r.data.swap(p.verts);
            r.previewMesh(p.x*.4f,p.y*.4f,p.w*.4f,p.h*.4f);
        }
    };
    for (int page=compareLocal?0:1;page<3;++page) {
        const bool compare=page==0;
        clear(compare ? "MODEL STUDY" : "CONTAINER INDEX   0"+std::to_string(page),
              compare?"FAL + BLENDER    /    LOCAL BLENDER":"FRESH    /    SEARCHED      +      "+tier);
        for (int j=0;j<4;j++) {
            string method=compare?(j<2?"FAL     /     ":"LOCAL     /     "):"";
            ui.text(57+(j%2)*508+(j/2)*1044,117,method+(j%2?"SEARCHED":"SEALED"),21,j%2?mint:pale);
        }
        for (int row=0;row<5;row++) {
            vector<Pane> panes;
            for (int side=0;side<2;side++) {
                int kind=compare ? row+1 : (page-1)*10+row*2+side+1;
                int id=surfaceItems+kind;
                auto &art=compare && side ? alternate : r.finds;
                for (int s=0;s<2;s++) {
                    int x=54+1044*side+s*508, y=159+322*row;
                    auto model=tile(art,id,s,x,y,497,258,.395f,.484f);
                    if (!s) ui.text(x+4,y+268,name(id),23,pale);
                    ui.text(x+493,y+270,std::to_string(model.verts.size()/3)+" TRI",18,gray,1);
                    panes.push_back(std::move(model));
                }
                if (!compare) {panels(panes); panes.clear();}
            }
            if (compare)panels(panes);
        }
        ui.flush();
        frame.take(0,0,width,height);
        frame.save(folder+(compare?"container-comparison":"container-index-"+std::to_string(page))+suffix);
    }
    int count=0;
    for(int id=0;id<surfaceItems;++id)if(isSurfaceItem(Item(id)))++count;
    clear("LOOSE FINDS",std::to_string(count)+" OBJECTS    /    "+tier);
    const int rowHeight=1614/((count+5)/6);
    int n=0;
    for (int id=0;id<surfaceItems;++id) if (isSurfaceItem(Item(id))) {
        int x=52+n%6*345,y=137+n/6*rowHeight;
        vector<Pane> part{tile(r.finds,id,0,x,y,326,rowHeight-58,.474f,.519f)};
        ui.text(x+6,y+rowHeight-48,name(id),21,pale);
        panels(part);
        ++n;
    }
    frame.take(0,0,width,height);
    frame.save(folder+"loose-finds"+suffix);
}
} // namespace dc
