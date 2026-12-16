#pragma once
#include "game.hpp"

namespace dc {
// Eight dry-brush stencils. Thickness is also the coverage mask. The
// painter runs once at load, so even the smallest drops cost no particles,
// sorting, texture downloads or additional submissions during play.
struct Spatter {
    static constexpr int edge=256, planes=8;
    enum Layer { Pool=4, Trail, Spray, Tear };
    vector<uint8_t> ink=vector<uint8_t>(edge*edge*planes);
    unsigned state=0x86ca7923;
    float roll() {
        state=1664525u*state+1013904223u;
        return (state>>8)*(1.f/16777216.f);
    }
    // Cylindrical stroke with an independently tapered end. Coordinates
    // run from -1 to 1. Keep a gutter for the smaller mip levels.
    void dab(int id,float x,float y,float dx,float dy,float r,float end) {
        float reach=std::max(r,end);
        auto pixel=[](float p){return clamp(int((p+1)*edge*.5f),2,edge-3);};
        int bottom=pixel(y+std::min(0.f,dy)-reach),top=pixel(y+std::max(0.f,dy)+reach);
        int left=pixel(x+std::min(0.f,dx)-reach),right=pixel(x+std::max(0.f,dx)+reach);
        float inv=1/std::max(dx*dx+dy*dy,1.e-8f);
        for(int j=bottom;j<=top;++j)for(int i=left;i<=right;++i) {
            float u=(2*i+1.f)/edge-1-x,v=(2*j+1.f)/edge-1-y;
            float t=clamp((u*dx+v*dy)*inv,0.f,1.f);
            float w=r+(end-r)*t;
            u-=dx*t;v-=dy*t;
            float d=1-(u*u+v*v)/(w*w);
            if(d<=0)continue;
            auto &p=ink[(id*edge+j)*edge+i];
            p=std::max(p,uint8_t(101+154*d));
        }
    }
    Spatter() {
        for(int k=0;k<6;++k) {
            bool pool=k==Pool,trail=k==Trail;
            float core=pool?.518f:trail?.392f:.203f+.049f*roll();
            float phase=6.28f*roll();
            dab(k,0,0,0,0,core,core);
            for(int i=0;i<46;++i) {
                float t=i*2.4f+.2f*roll();
                float d=core*(.64f+.14f*std::sin(t*3+phase)+.154f*roll());
                float r=core*(.21f+.31f*roll());
                dab(k,d*std::cos(t),d*std::sin(t),0,0,r,r);
            }
            // The liquid breaks into uneven clumps, not a uniform sunburst.
            // Give each clump its own spray direction and satellite drops.
            for(int i=0;i<(trail?4:pool?9:13);++i) {
                float t=phase+roll()*6.283f;
                float cx=std::cos(t),cy=std::sin(t);
                float d=pool?.46f+roll()*.255f:trail?.28f+roll()*.38f:.086f+roll()*.481f;
                float x=cx*d,y=cy*d;
                float size=trail?.066f+.084f*roll():pool?.062f+.109f*roll():.032f+.163f*roll();
                dab(k,x,y,cx*size*.48f,cy*size*.48f,size,size*.74f);
                if(!pool && i%3==0)
                    dab(k,x*.5f,y*.5f,x*.5f,y*.5f,.14f,size*.35f);
                for(int j=0;j<(trail?3:pool?5:10);++j) {
                    float a=t+(roll()-.5f)*1.45f,vx=std::cos(a),vy=std::sin(a);
                    float reach=(.91f-d)*(.09f+.84f*roll());
                    float travel=reach*(.044f+.91f*roll()*roll());
                    float gap=j%4 ? reach-travel : .0f;
                    float start=.009f+.044f*roll()*roll();
                    dab(k,x+vx*gap,y+vy*gap,vx*travel,vy*travel,start,.0041f+.009f*roll());
                    for(int b=0;b<7;b++) {
                        float at=(.927f-d)*roll(),skew=(roll()-.5f)*.149f;
                        float radius=.005f+.041f*roll()*roll(),length=radius*roll()*1.46f;
                        dab(k,x+vx*at-vy*skew,y+vy*at+vx*skew,
                            -vx*length,-vy*length,radius,.47f*radius);
                    }
                }
            }
            for(int i=0;i<118;++i) {
                float x=roll()*1.86f-.93f,y=roll()*1.86f-.93f;
                if(x*x+y*y>.895f) continue;
                float r=.005f+.018f*roll();
                dab(k,x,y,0,0,r,r);
            }
        }
        // The parcel flies towards +Y. Leave broken threads at its tail.
        dab(Tear,0,.31f,0,-1.21f,.54f,.054f);
        for(int i=0;i<24;i++) {
            float x=(roll()-.5f)*.92f;
            dab(Tear,x,.13f+roll()*.52f,-x*.81f,-.38f-.45f*roll(),.064f+roll()*.174f,.021f);
        }
        for(int i=0;i<51;i++) {
            float x=roll()*1.58f-.79f, y=roll()*1.43f-.64f;
            float w=.018f+.127f*roll()*roll();
            dab(Spray,x,y,-x*.59f,-(.1f+roll()*.36f)*(y+.93f),w,w*.11f);
            for(int j=0;j<7;++j) {
                float r=.012f+.039f*roll()*roll();
                dab(Spray,x+.216f*(roll()-.5f),y+.23f*(roll()-.5f),0,0,r,r);
            }
        }
    }
};
} // namespace dc
