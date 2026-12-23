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
    struct Range { int start,count; Box box; };
    std::vector<std::vector<Range>> cells;

    void reset(size_t n) {
        cells.clear();
        cells.resize(n);
    }
    // Visit each packed vertex just once, before its upload block is freed.
    void append(size_t cell,int start,int count,const uint8_t *bytes,V3 origin,float scale) {
        constexpr int step=1024*3;
        for(int offset=0;offset<count;offset+=step) {
            const int n=std::min(step,count-offset);
            int16_t lo[3]={32767,32767,32767},hi[3]={-32768,-32768,-32768};
            bool grass=false;
            for(int j=0;j<n;j++,bytes+=16) {
                int16_t p[3];
                std::memcpy(p,bytes,sizeof(p));
                for(int k=0;k<3;k++) {
                    lo[k]=std::min(lo[k],p[k]);
                    hi[k]=std::max(hi[k],p[k]);
                }
                grass|=bytes[12]==4;
            }
            V3 a{lo[0]*scale,lo[1]*scale,lo[2]*scale};
            V3 b{hi[0]*scale,hi[1]*scale,hi[2]*scale};
            // Leave room for wind and flattened tufts, and for the
            // camera-facing width of distant wires.
            if(grass)a.y-=1.6f;
            const float pad=grass?.7f:.32f;
            cells[cell].push_back({start+offset,n,{origin+(b+a)*.5f,(b-a)*.5f+V3{pad,pad,pad}}});
        }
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
    template<class Inside,class Draw>
    void submit(size_t index,const Inside &inside,const Draw &draw) const {
        int start=0,count=0;
        for(const Range &r:cells[index]) {
            if(inside(r.box)) {
                if(!count)start=r.start;
                count+=r.count;
            } else if(count) {
                draw(start,count);
                count=0;
            }
        }
        if(count)draw(start,count);
    }
};
} // namespace dc
