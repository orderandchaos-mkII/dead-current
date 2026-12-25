#pragma once
#include "render.hpp"

// Test the renderer's actual triangles in millimetres. Separate meshes
// can come from one continuous draw range or a collection of seams.
namespace dc::meshcheck {
inline float dot3(V3 a,V3 b) {return a.x*b.x+a.y*b.y+a.z*b.z;}
struct Box {
    V3 lo{1e6,1e6,1e6}, hi{-1e6,-1e6,-1e6};
    void add(V3 p) {
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    float distanceSq(Box b) const {
        const auto a=lo-b.hi,c=b.lo-hi;
        const V3 d{std::max({0.f,a.x,c.x}),std::max({0.f,a.y,c.y}),std::max({0.f,a.z,c.z})};
        return dot3(d,d);
    }
    bool meets(Box b) const {
        return lo.x<=b.hi.x && lo.y<=b.hi.y && lo.z<=b.hi.z &&
               hi.x>=b.lo.x && hi.y>=b.lo.y && hi.z>=b.lo.z;
    }
};
struct Face {
    V3 v[3];
    Box bounds;
    // An edge must cross a face, not just rest on it. Two flush mating
    // faces and coplanar decal edges are intentional contacts.
    bool hit(V3 p,V3 q,V3 &where) const {
        const auto a=v[1]-v[0],b=v[2]-v[0],d=q-p;
        const auto c=V3::cross(d,b);
        const float det=dot3(a,c);
        if(std::abs(det)<.0001f)return false;
        const auto delta=p-v[0];
        const float u=dot3(delta,c)/det;
        if(u<0 || u>1)return false;
        const auto h=V3::cross(delta,a);
        const float w=dot3(d,h)/det;
        if(w<0 || u+w>1)return false;
        const float t=dot3(b,h)/det;
        if(t<=.0001f || t>=.9999f)return false;
        where=p+d*t;
        return true;
    }
    bool edges(const Face &other,V3 &where) const {
        for(int i=0;i<3;++i)if(other.hit(v[i],v[(i+1)%3],where))return true;
        return false;
    }
};
struct Shape {
    Box bounds;
    vector<Face> faces;
    void clear() {
        bounds=Box{};
        faces.clear();
    }
    void append(const Renderer &r,size_t first,size_t last) {
        for(size_t i=first;i<last;) {
            auto &f=faces.emplace_back();
            for(auto &v:f.v) {
                v=r.data.at(i++).p*1000;
                f.bounds.add(v);
                bounds.add(v);
            }
        }
    }
    bool intersects(const Shape &other,V3 &where) const {
        const auto gap=bounds.lo-other.bounds.hi,back=other.bounds.lo-bounds.hi;
        if(std::max({gap.x,gap.y,gap.z,back.x,back.y,back.z})>=-.02f)return false;
        for(auto &f:faces) {
            if(!f.bounds.meets(other.bounds))continue;
            for(auto &g:other.faces) {
                if(f.bounds.meets(g.bounds) && (f.edges(g,where)||g.edges(f,where)))return true;
            }
        }
        return false;
    }
    // Using each face's enclosing box gives a conservative lower bound.
    // A pass guarantees the gap, including along the sides of broad faces.
    float clearance(const Shape &other,float limit,V3 &nearest) const {
        float d=limit*limit;
        if(bounds.distanceSq(other.bounds)>=d)return limit;
        for(const auto &f:faces) {
            if(f.bounds.distanceSq(other.bounds)>=d)continue;
            for(const auto &g:other.faces) {
                const float gap=f.bounds.distanceSq(g.bounds);
                if(gap>=d)continue;
                d=gap;
                nearest=(f.bounds.lo+f.bounds.hi)*.5f;
            }
        }
        return std::sqrt(d);
    }
    bool blocks(V3 from,V3 to) const {
        V3 where;
        for(const auto &face:faces)if(face.hit(from,to,where))return true;
        return false;
    }
};
} // namespace dc::meshcheck
