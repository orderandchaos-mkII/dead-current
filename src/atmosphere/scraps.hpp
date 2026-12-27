#pragma once
#include "scatter.hpp"

namespace dc::atmosphere {
// One site can shed several pieces of a single print. Preserve the
// registration through wind and settling. A scrap has its own crop and
// a separate grain and tear pattern, all fixed in its local coordinates.
struct Scraps : Scatter {
    struct Stock {float halfLength,halfWidth,crease;int layer;};
    static constexpr Stock stock[]={
        {.077f,.033f,.023f,0}, {.091f,.005f,.008f,4}, {.048f,.013f,.01f,0},
        {.072f,.019f,.012f,4}, {.121f,.042f,.024f,8}, {.074f,.041f,.008f,12},
        {.10f,.058f,.034f,16}, {.071f,.048f,.013f,20}, {.168f,.012f,.024f,24},
        {.163f,.118f,.039f,28}
    };
    struct Cut {
        int layer,source;
        Vec lower,span;
        V3 uv(float x,float y,float shade) const {
            return {lower.x+x*span.x,lower.z+y*span.z,shade};
        }
        float code() const {return float(layer+source*64);}
    };
    static Cut section(Kind k,unsigned seed,unsigned sheet){
        int face=stock[k].layer+int(storm::mix(sheet+71)%4);
        // An unbroken ticket or wrapper can still carry the full mark.
        if(k<Slip || k==Strap || (k!=Flyer && unit01(seed+53)<.57f))
            return {face,0,{0,0},{1,1}};
        constexpr int posters[]={0,1,2,4,5,10,11,12,13,14,15,16,18,19,20};
        const int source=k==Flyer?1+posters[storm::mix(sheet+25)%std::size(posters)]:25+face;
        const float area=seed==sheet?1.f:.74f;
        const float sx=(.26f+.53f*unit01(seed+41))*area;
        const float sy=(.21f+.49f*unit01(seed+43))*area;
        const float x=unit01(seed+45)*(1-sx),y=unit01(seed+47)*(1-sy);
        return {36+int(storm::mix(seed+57)%4),source,{x,y},{sx,sy}};
    }
    static void scrap(Stream &pen,Kind k,unsigned seed,unsigned sheet,V3 centre,float turn,float h,
                      float opacity,float scale=1){
        if(opacity<=.002f)return;
        const auto &s=stock[k];
        const auto cut=section(k,seed,sheet);
        const float phase=unit01(seed+19),shade=unit01(seed+32);
        scale*=(.96f+.52f*phase)*std::sqrt(opacity);
        if(cut.source && k!=Flyer)
            scale*=std::min({.74f,.071f/s.halfLength,.048f/s.halfWidth});
        // Use a rigid local frame. Adding vertical offsets to horizontal
        // axes would stretch the printed image as the scrap turns over.
        V3 length=mist::point(front(turn),0),width={-length.z,0,length.x};
        V3 normal{0,1,0};
        if(h>0){
            float lift=std::min(1.f,h/(scale*(.52f*s.halfLength+1.49f*s.halfWidth)));
            float pitch=.47f*lift*std::sin(turn*1.43f);
            float roll=1.75f*lift*std::sin(turn*1.16f+phase*2*pi);
            const auto c=std::cos(pitch),sine=std::sin(pitch);
            const auto n=normal*c-length*sine;
            length=length*c+normal*sine;
            normal=n*std::cos(roll)-width*std::sin(roll);
            width=width*std::cos(roll)+n*std::sin(roll);
        }
        const auto along=length*(s.halfLength*scale),across=width*(s.halfWidth*scale);
        const auto up=normal*(s.crease*(.46f+.81f*shade)*scale);
        auto &mesh=pen.solids;
        if(k==Needles){
            for(int j=-1;j<=1;j++){
                const float a=j*(.18f+.57f*phase);
                V3 dx=(length*std::cos(a)+width*std::sin(a))*(.09f*scale);
                const V3 p=centre+up;
                const V3 n=V3::unit(V3::cross(dx,across)*-1.f);
                const V3 dye=V3{.37f,.249f,.113f}*(1+j*.27f);
                for(auto q:{p-across,p+across,p+dx})mesh.push_back({q,dye,n,0});
            }
            return;
        }
        if(h>.052f)pen.quad(centre-V3{0,h,0},{along.x*1.21f,0,along.z*1.21f},
                    {across.x*1.43f,0,across.z*1.43f},{.012f,.017f,.033f},opacity*.39f/(1+h*3.1f),2);
        const bool leaf=k==Leaf || k==Seed;
        const V3 tip=centre+along+up*(k==Sack?1.72f:1.21f);
        const V3 tail=centre-along+up*.65f;
        const float inset=leaf?.36f:k==Bark?.76f:.79f+.16f*phase;
        for(int j:{-1,1}){
            const float skew=(phase-.5f)*.28f*j;
            const float side=float(j);
            V3 outer=centre+across*side;
            V3 a=outer-along*std::min(1.f,inset-skew)+up*(k==Wrap?.22f:.02f);
            V3 b=outer+along*std::min(1.f,inset+skew)+up*(k==Strap?.79f*shade:.26f*shade);
            V3 normal=V3::unit(V3::cross(across-up*side,along));
            if(normal.y<0)normal=normal*-1;
            const float tone=(leaf?1.29f+.38f*shade:.89f+.31f*shade)*(j<0?.82f:1.f);
            auto vertex=[&](V3 p,float u,float v){
                float x=v*.5f+.5f,y=u*.5f+.5f;
                return dc::Vertex{p,cut.uv(x,y,tone),normal,153,{x,y,cut.code()}};
            };
            const auto start=vertex(tail,-1,0),end=vertex(tip,1,0);
            const auto left=vertex(a,-inset,side),right=vertex(b,inset,side);
            if(k>=Slip && k!=Strap){
                // Fit the silhouette to the sheet. Torn corners and rips
                // really break the outline, with no alpha test in the
                // opaque shader or rectangular holes in the depth buffer.
                const unsigned key=storm::mix(seed+unsigned(j+1)*171u);
                const bool torn=cut.source>0;
                const int steps=torn?12:6;
                const int slit=1+int(key%unsigned(steps-1));
                const auto mid=vertex((tail+tip)*.5f+across*(side*.33f)-up*.27f,0,side*.33f);
                auto previous=start;
                auto edge=[&](const dc::Vertex &next){
                    mesh.push_back(mid);
                    mesh.push_back(previous);
                    mesh.push_back(next);
                    previous=next;
                };
                const float curl=unit01(key+54)*.36f;
                const float corner=unit01(key+82)*.27f;
                edge(vertex((tail+a)*.5f+up*curl+along*corner,-.92f+corner,side*.5f));
                edge(left);
                for(int i=1;i<steps;i++){
                    float t=float(i)/steps;
                    float bite=unit01(key+i)*(torn?.174f:.074f);
                    if(i==slit)bite+=torn?.28f:.075f;
                    const float pleat=unit01(key+i+36)*.30f;
                    auto outside=vertex(a+(b-a)*t+(up-across*side)*bite+up*pleat,
                                        (2*t-1)*inset,side*(1-bite));
                    // Exposed paper appears bright on one side of a fold.
                    outside.c.z*=.67f+1.63f*pleat;
                    edge(outside);
                }
                edge(right);
                edge(vertex((tip+b)*.5f+up*.36f-along*curl,.92f-curl,side*.5f));
                edge(end);
                edge(start);
            }else{
                for(auto v:{start,left,right, start,right,end})mesh.push_back(v);
            }
        }
    }
    static void draw(Stream &pen,const Piece &s,float sourceDistance,float opacity,WorldState bits) {
        // The light leaf at the top can leave its island. The other
        // shapes lie in the hollow even at the height of a gust.
        const unsigned n=s.seed;
        if(s.bed){
            const float near=1-storm::ease(7.9f,11.6f,sourceDistance);
            if(near>.01f){
                for(int j=0;s.bed>>j;j++){
                    if(!(s.bed&(1u<<j)))continue;
                    unsigned m=s.neighbour(j);
                    Vec p=s.around(m);
                    Kind k=s.organic()?pick(m%100,true,false,false,false):s.kind;
                    const float y=elevation(p,bits)+.012f+.006f*(j%3);
                    float size=(s.organic()?.73f:.36f)+.45f*unit01(m+7);
                    scrap(pen,k,m,n,mist::point(p,y),unit01(m+4)*2*pi,0,
                          near*.96f,size);
                }
            }
        }
        scrap(pen,s.kind,n,s.sheet,mist::point(s.at,s.y+s.h+.018f),s.flip,s.h,opacity,s.size);
    }
};
}
