#pragma once
#include "render.hpp"

namespace dc {
// The projector positions match the Return Array in transit.rs. The
// server supplies charge, not a single animation clock for the whole map.
struct ReturnField {
    Portal pulse{};
    Vec centre{};
    float floor=0,range=0;
    bool lift=false, sideways=false;
    float phase() const {
        return pulse.collapse ? -pulse.collapse/float(Portal::duration) : pulse.fraction();
    }
    Color colour() const {
        return pulse.open()?Color{.085f,1.f,.785f}:Color{1.f,.093f,.052f};
    }
    bool luminous() const {return pulse.ticks || pulse.collapse;}
};
struct ReturnArrays {
    array<ReturnField,Portal::count> fields{};
    ReturnArrays(const Game &g,int id,Vec view){
        for(int k=0;k<Portal::count;k++){
            auto &f=fields[k];
            f.centre=g.aperture(k);
            f.range=dist(f.centre,view);
            f.lift=k==Portal::lift;
            f.sideways=!f.lift && world(g.bits).exits[k].sideways();
            if(f.range<60) {
                f.floor=elevation(f.centre,g.bits);
                f.pulse=g.field(k,id);
            }
        }
    }
    void fittings(Renderer &r,const Game &g,int id) const {
        if constexpr(!mapSize::full)return;
        for(int k=0;k<Portal::count;k++){
            const auto &f=fields[k];
            if(f.range>47)continue;
            const auto [x,z]=f.centre;
            const float y=f.floor;
            const float level=std::abs(f.phase());
            const auto c=f.colour();
            if(f.lift){
                if(f.luminous()) for(float side:{-1.f,1.f}){
                    r.box(x+1.094f*side,y+.374f,z,.05f,2.25f*level,.199f,c,1);
                }
                continue;
            }
            const bool live=g.p[id].exits&(1<<k);
            const bool call=g.bonuses()&(1<<k);
            if(!f.luminous() && !live && !call)continue;
            for(float side:{-1.f,1.f}) for(float sign:{-1.f,1.f}){
                const float u=x+side*2.755f;
                const Color idle=live?Color{.137f,.465f,.43f}:Color{.549f,.271f,.088f};
                r.box(u,y+1.268f,z+sign*.532f,.061f,1.843f,.036f,idle,1);
                if(f.luminous()){
                    r.box(u,y+1.266f,z+sign*.558f,.115f,1.847f*level,.032f,c,1);
                    r.box(u,y+1.266f,z+sign*.579f,.048f,1.847f*level,.019f,white,1);
                }
                if(f.range>=18)continue;
                const auto paint=f.luminous()?c:idle;
                // Meter pointer, then the charge windows on the console.
                const float a=(1.-level)*pi;
                V3 pivot{u,y+.817f,z+sign*1.016f};
                r.beam(pivot,pivot+V3{std::cos(a)*.154f*sign,.154f*std::sin(a),0},.009f,paint,1);
                for(int n=0;n<=int(10*level);n++)
                    r.box(u+sign*(n-5)*.041f,y+.758f,z+sign*1.013f,.026f,.029f,.021f,paint,1);
            }
        }
    }

    // Scene translucency pass. Draw the pool against the actual grade,
    // then the upright, two-sided aperture. Actors and cover write depth
    // first, so a portal behind a wall cannot shine through its silhouette.
    void draw(Renderer &r,const Game &g,float time,bool detailed) const {
        for(const auto &f:fields){
            if(!f.luminous())continue;
            const float x=f.centre.x,z=f.centre.z;
            const float phase=f.phase(),size=Portal::danger(f.pulse.station);
            const float w=Portal::width(f.pulse.station),h=f.lift?1.147f:1.273f;
            const V3 base{x,f.floor+(f.lift?1.34f:1.445f),z};
            auto quad=[&](Vertex a,Vertex b,Vertex c,Vertex d){
                r.data.insert(r.data.end(),{a,b,c,c,d,a});
            };
            const float extent=f.lift?1.139f:3.373f;
            const int n=f.range<13 && !f.lift?8:4;
            auto plate=[&](int i,int j){
                const float u=(2.f*i/n-1)*extent,v=(2.f*j/n-1)*extent;
                Vec p{x+u,z+v};
                const float y=elevation(p,g.bits)+(f.lift?.059f:.097f);
                return Vertex{{p.x,y,p.z},f.colour(),{u/size,v/size,phase},104};
            };
            for(int i=0;i<n;i++)for(int j=0;j<n;j++)
                quad(plate(i,j),plate(i,j+1),plate(i+1,j+1),plate(i+1,j));
            auto veil=[&](float a,float b){
                return Vertex{base+(f.sideways?V3{0,b*h,a*w}:V3{a*w,b*h,0}),f.colour(),{a,b,phase},103,base};
            };
            const float u=f.lift?1.363f:2.076f;
            quad(veil(-u,-1.12f),veil(u,-1.12f),veil(u,1.112f),veil(-u,1.112f));
            if(f.range>=26)continue;
            // Embers orbit on both sides of the plane. During a collapse
            // they leave tangentially and continue fading after charge = 0.
            int count=detailed?88:34;
            const bool open=f.pulse.open();
            const bool fade=phase<0;
            for(int j=0;j<count;j++){
                float seed=j*.618034f;
                float t=std::fmod(seed+time*(.416f+.07f*(j%8)),1.f);
                float a=j*2.39996f+time*(open?.61f:-.92f);
                float size=fade?.68f+(1+phase)*.79f:1.038f+.24f*t;
                float strength=std::sin(t*pi)*clamp(std::abs(phase)*3.f,.0f,1.f);
                if(strength<.12f)continue;
                V3 offset{w*std::cos(a)*size*(open?1:.312f+.69f*std::abs(phase)),
                          h*std::sin(a)*size*.84f,.341f*std::sin(a*3+seed)};
                V3 axis{.013f*std::cos(seed),.023f+.047f*t,.014f};
                if(fade)axis=offset*.062f;
                r.beam(base+offset,base+offset+axis,.002f+.008f*strength,
                       f.colour()*std::min(1.f,strength*1.42f),1);
            }
        }
    }
};
} // namespace dc
