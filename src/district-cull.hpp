#pragma once
#include "vec3.hpp"
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

namespace dc {
// A 32 m district cell can contain an entire block of shops. Keep the
// original draw order and packed vertex indices, but skip contiguous runs
// hidden beyond a side of the view or the shadow projection.
struct DistrictRanges {
    struct Box { V3 centre,half; };
    struct Range { int start,count; Box box; bool cutouts=false; };
    std::vector<std::vector<Range>> cells;

    // Trees can still cover the sky after the street has disappeared into
    // the fog. Keep only spans into the original VBO, including any trunk
    // that runs straight into a crown. A span may straddle upload blocks.
    struct Stand {
        int start,count;
        V3 lo,hi;
        bool foliage,needles;
        bool timber() const { return !foliage && hi.y-lo.y<3.f; }
        Box bounds() const {
            return {(lo+hi)*.5f,(hi-lo)*.5f+V3{.7f,.7f,.7f}};
        }
    };
    std::vector<std::vector<Stand>> trees;

    static bool crown(int material,int finish) {
        return material==148 || (material==13 && (finish&15)==10);
    }
    // Keep this list in step with the plot courses excluded from the
    // opaque prepass in scene.vert. A mixed range needs the complete shader.
    static constexpr bool cutout(int material) {
        const int course=material&31;
        return material>=161 && material<=215 &&
               (course==8 || (course>=12 && course<=15) || course==18 || course==19);
    }
    void reset(size_t n) {
        cells.clear();
        cells.resize(n);
        trees.clear();
        trees.resize(n);
    }
    // Visit each packed vertex just once, before its upload block is freed.
    void append(size_t cell,int start,int count,const uint8_t *bytes,V3 origin,float scale,int triangles=1024) {
        const int step=std::clamp(triangles,1,65536)*3;
        auto &stands=trees[cell];
        for(int offset=0;offset<count;offset+=step) {
            const int n=std::min(step,count-offset);
            int16_t lo[3]={32767,32767,32767},hi[3]={-32768,-32768,-32768};
            bool grass=false,cutouts=false;
            for(int j=0;j<n;j++,bytes+=16) {
                int16_t p[3];
                std::memcpy(p,bytes,sizeof(p));
                for(int k=0;k<3;k++) {
                    lo[k]=std::min(lo[k],p[k]);
                    hi[k]=std::max(hi[k],p[k]);
                }
                const int material=bytes[12];
                cutouts|=cutout(material);
                grass|=material==4 || material==148;
                const bool leaves=crown(material,bytes[15]);
                if(leaves || material==135) {
                    const int index=start+offset+j;
                    const V3 v=origin+V3{p[0]*scale,p[1]*scale,p[2]*scale};
                    if(stands.empty() || stands.back().start+stands.back().count!=index) {
                        // Blackpine also uses bark for stacks of cut logs.
                        if(!stands.empty() && stands.back().timber())stands.pop_back();
                        stands.push_back({index,0,v,v,false,false});
                    }
                    Stand &s=stands.back();
                    ++s.count;
                    s.foliage|=leaves;
                    s.needles|=material==148;
                    s.lo={std::min(s.lo.x,v.x),std::min(s.lo.y,v.y),std::min(s.lo.z,v.z)};
                    s.hi={std::max(s.hi.x,v.x),std::max(s.hi.y,v.y),std::max(s.hi.z,v.z)};
                }
            }
            V3 a{lo[0]*scale,lo[1]*scale,lo[2]*scale};
            V3 b{hi[0]*scale,hi[1]*scale,hi[2]*scale};
            // Leave room for wind and flattened tufts, and for the
            // camera-facing width of distant wires.
            if(grass)a.y-=1.6f;
            const float pad=grass?.7f:.32f;
            cells[cell].push_back({start+offset,n,{origin+(b+a)*.5f,(b-a)*.5f+V3{pad,pad,pad}},cutouts});
        }
    }
    // Split a visible run in place. A crown and its adjoining trunk may
    // span several upload blocks or start outside the visible range.
    // Preserve the exact triangle order for coplanar ink and early depth.
    template<class Draw>
    void splitPines(size_t index,int first,int count,const Draw &draw) const {
        if(count<=0)return;
        const int end=first+count;
        for(const auto &s:trees[index]){
            if(s.start>=end)break;
            if(!s.needles || s.start+s.count<=first)continue;
            if(s.start>first)draw(first,s.start-first,false);
            const int from=std::max(first,s.start),to=std::min(end,s.start+s.count);
            draw(from,to-from,true);
            first=to;
        }
        if(first<end)draw(first,end-first,false);
    }
    struct Frustum {
        V3 eye;
        std::array<V3,4> planes;
        Frustum(V3 eye,float sy,float cy,float sp,float cp,float roll,float lensX,float lensY):eye(eye) {
            // Same yaw, pitch and roll as scene.vert, including falls.
            const V3 forward{sy*cp,sp,-cy*cp},right{cy,0,sy},up{-sy*sp,cp,cy*sp};
            const float c=std::cos(roll),s=std::sin(roll);
            const V3 x=(right*c-up*s)*lensX,y=(right*s+up*c)*lensY;
            planes={forward+x,forward-x,forward+y,forward-y};
        }
        bool operator()(const Box &b) const {
            V3 v=b.centre-eye,h=b.half;
            for(V3 n:planes) {
                const float radius=std::abs(n.x)*h.x+std::abs(n.y)*h.y+std::abs(n.z)*h.z;
                if(v.x*n.x+v.y*n.y+v.z*n.z < -radius)return false;
            }
            return true;
        }
    };
    template<class Draw,class Hidden>
    void silhouettes(size_t index,const Frustum &view,float reach,const Draw &draw,const Hidden &hidden) const {
        for(const auto &s:trees[index]) {
            if(s.timber())continue;
            const auto box=s.bounds();
            const V3 delta=box.centre-view.eye;
            const float x=std::max(0.f,std::abs(delta.x)-box.half.x);
            const float z=std::max(0.f,std::abs(delta.z)-box.half.z);
            if(x*x+z*z<reach*reach && view(box) && !hidden(box))draw(s.start,s.count);
        }
    }
    template<class Draw>
    void silhouettes(size_t index,const Frustum &view,float reach,const Draw &draw) const {
        silhouettes(index,view,reach,draw,[](const Box &){return false;});
    }
    template<class Inside,class Draw>
    bool submit(size_t index,const Inside &inside,const Draw &draw) const {
        int start=0,count=0;
        bool cutouts=false;
        for(const Range &r:cells[index]) {
            if(inside(r.box)) {
                cutouts|=r.cutouts;
                if(!count)start=r.start;
                count+=r.count;
            } else if(count) {
                draw(start,count);
                count=0;
            }
        }
        if(count)draw(start,count);
        return cutouts;
    }
};
} // namespace dc
