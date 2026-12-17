#pragma once
#include "../seven/block.hpp"

// Send the same cut-metal wordmark as the reel to the native UI stream.
// The block alphabet consists of straight edges. Split at each change in
// edge order so the counters in e.g. B, O and A remain open.
namespace dc::turntable {
inline void plateType(Ui &ui,string text,float left,float y,float size,Color c) {
    struct Edge {
        float x,y,u,v;
        float at(float k)const{return x+(k-y)*(u-x)/(v-y);}
    };
    constexpr ::seven::Glyph mark{112,
        "M0 92L26 8L48 0L34 48L50 48L66 0L86 0L72 42L86 42L96 8L112 4L86 88L62 100L74 60L60 60L48 100L26 100L40 64L26 64L18 90Z"};
    const float scale=size*.01f;
    for(char ch:text) {
        const auto glyph=ch=='#'?mark: ::seven::block(ch);
        const char *p=glyph.strokes;
        vector<float> lines;
        vector<Edge> edges;
        float x=0,h=0,x0=0,h0=0;
        while(*p) {
            char cmd=*p++;
            auto read=[&] {
                char *next=nullptr;
                float value=std::strtof(p,&next);
                if(next==p)throw std::runtime_error("Invalid block letter");
                p=next;
                return value;
            };
            float u=cmd=='Z'?x0:read(),v=cmd=='Z'?h0:read();
            if(cmd=='M') {x0=u;h0=v;}
            else if(cmd!='Z' && cmd!='L')throw std::runtime_error("Nonlinear block letter");
            else if(v!=h)edges.push_back({x,h,u,v});
            lines.push_back(v);
            x=u;h=v;
        }
        std::sort(lines.begin(),lines.end());
        for(size_t i=1;i<lines.size();++i) {
            const float lo=lines[i-1],hi=lines[i],k=.5f*(hi+lo);
            if(lo==hi)continue;
            vector<Edge> active;
            for(auto e:edges)if((e.y<k)!=(e.v<k))active.push_back(e);
            std::sort(active.begin(),active.end(),[=](Edge a,Edge b){return a.at(k)<b.at(k);});
            if(active.size()%2)throw std::runtime_error("Open type contour");
            for(size_t j=0;j<active.size();j+=2){
                // A short forward rake gives the same cut as the title card.
                auto point=[&](int edge,float row) {
                    float dx=active[j+edge].at(row)+.078f*(100-row);
                    ui.data.push_back({(left+dx*scale)*2/ui.w-1,1-(y+row*scale)*2/ui.h,
                        8.f/1024,484.f/uiAtlasHeight,c.x,c.y,c.z,1});
                };
                point(0,lo);point(1,lo);point(1,hi);
                point(1,hi);point(0,hi);point(0,lo);
            }
        }
        left+=scale*(glyph.width+7.5f);
    }
}
} // namespace dc::turntable
