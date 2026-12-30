#include "render.hpp"

namespace dc {
namespace {
constexpr float unit=1.f/mapSize::units;
constexpr int obstruction=-1;
// Use the same four-metre cell boundaries as the opaque scenery index.
constexpr int coverSide=mapSize::half/2;
int bucket(float u) {return clamp(int((u+mapSize::half)*.25f),0,coverSide-1);}
}

int BreachSurface::cell(Vec p) const {
    const int x=int(std::round((p.x-anchor.x)*scale))+side/2;
    const int z=int(std::round((p.z-anchor.z)*scale))+side/2;
    return x>=0 && z>=0 && x<side && z<side ? x+z*side : -1;
}
void BreachSurface::survey(const Renderer &renderer,Vec at,int district,float radius) {
    anchor=at;
    area=district;
    ready=false;
    const WorldState bits{0,uint8_t(area)};
    const int half=int(std::ceil(radius*scale));
    side=2*half+1;
    course.assign(side*side,0);
    seats.clear();
    if(renderer.cover.empty())return;
    // Project just the nearby triangles. Ignore distant roof panels, the
    // buried undersides of kerbs, and floating detail over a walkable floor.
    const auto &grid=renderer.cover;
    const auto &data=renderer.coverData;
    const float centreY=elevation(at,bits);
    for(int z=bucket(at.z-radius);z<=bucket(at.z+radius);++z)
    for(int x=bucket(at.x-radius);x<=bucket(at.x+radius);++x) {
        auto range=grid[z*coverSide+x];
        for(unsigned i=range.begin;i<range.begin+range.count;++i) {
            const auto &p=data[i].p;
            auto corner=[&](int j){return V3{unit*p[j],unit*p[j+1],unit*p[j+2]};};
            V3 a=corner(0),b=corner(3),c=corner(6);
            float minX=std::min({a.x,b.x,c.x}),maxX=std::max({a.x,b.x,c.x});
            float minZ=std::min({a.z,b.z,c.z}),maxZ=std::max({a.z,b.z,c.z});
            if(minX>at.x+radius || minZ>at.z+radius || maxX<at.x-radius || maxZ<at.z-radius ||
               std::min({a.y,b.y,c.y})>centreY+radius*.8f+.56f ||
               std::max({a.y,b.y,c.y})<centreY-radius*.8f-.05f)continue;
            // Do not rasterise triangles spanning several buckets twice.
            if (x!=bucket(std::max(at.x-radius,minX)) || z!=bucket(std::max(at.z-radius,minZ)))continue;
            const V3 u=b-a,v=c-a;
            const float det=u.x*v.z-u.z*v.x;
            // A wall, post or furniture leg may project to a line. The
            // movement collision index handles the structural walls too.
            if(std::abs(det)<.00001f) {
                if(std::max({a.y,b.y,c.y})-std::min({a.y,b.y,c.y})<.15f)continue;
                Vec mid{(a.x+b.x+c.x)/3,(a.z+b.z+c.z)/3};
                float grade=elevation(mid,bits);
                if(std::min({a.y,b.y,c.y})>grade+.27f || std::max({a.y,b.y,c.y})<grade+.19f)continue;
                Vec first{a.x,a.z},last{b.x,b.z},end{c.x,c.z};
                if(dist(first,end)>dist(first,last))last=end;
                const int n=1+int(dist(first,last)*scale*1.5f);
                for(int k=0;k<=n;++k) {
                    int j=cell(first+(last-first)*(k/float(n)));
                    if(j>=0)course[j]=obstruction;
                }
                continue;
            }
            int x0=std::max(0,half+int(std::floor((minX-at.x)*scale)));
            int x1=std::min(side-1,half+int(std::ceil((maxX-at.x)*scale)));
            int z0=std::max(0,half+int(std::floor((minZ-at.z)*scale)));
            int z1=std::min(side-1,half+int(std::ceil((maxZ-at.z)*scale)));
            for(int l=z0;l<=z1;++l) for(int k=x0;k<=x1;++k) {
                auto &step=course[l*side+k];
                if(step==obstruction)continue;
                Vec q{at.x+(k-half)/float(scale),at.z+(l-half)/float(scale)};
                const float dx=q.x-a.x,dz=q.z-a.z;
                const float s=(dx*v.z-dz*v.x)/det,t=(dz*u.x-dx*u.z)/det;
                if(s<-.0001f || t<-.0001f || s+t>1.0001f)continue;
                const float rise=a.y+u.y*s+v.y*t-elevation(q,bits);
                if(rise>.17f && rise<.53f)step=obstruction;
                else if(rise>step*unit && rise<=.17f)step=int8_t(std::round(rise/unit));
            }
        }
    }
}

// Bake safe centres on this piece of paving. A seam can move a few
// centimetres between approaches, but never balance on top of a kerb.
void BreachSurface::prepare(float reach) {
    const int reachCells=int(reach*scale);
    const WorldState bits{65535,uint8_t(area)};
    const int source=cell(anchor);
    if(source<0)return;
    const int base=std::max(0,int(course[source]));
    constexpr int radius=7;
    for(int x=-reachCells;x<=reachCells;++x)for(int z=-reachCells;z<=reachCells;++z) {
        if(x*x+z*z>reachCells*reachCells)continue;
        const int root=source+z*side+x;
        const int here=course[root];
        if(here<0 || std::abs(here-base)>16)continue;
        bool safe=true;
        for(int i=-radius;safe && i<=radius;++i)for(int j=-radius;j<=radius;++j) {
            if(i*i+j*j>radius*radius)continue;
            const int slot=root+i*side+j;
            if(slot<0 || slot>=int(course.size()) || course[slot]<0 ||
                std::abs(course[slot]-here)>16) {safe=false;break;}
        }
        Vec point=anchor+Vec{x/float(scale),z/float(scale)};
        if(safe && !blocked(point,bits,.405f) && clear(anchor,point,bits))seats.push_back(point);
    }
}
void BreachSurface::fit(Vec origin,WorldState bits) {
    if(ready && origin.x==requested.x && origin.z==requested.z && bits.doors==previous.doors &&
       bits.rails==previous.rails && bits.district==previous.district)return;
    requested=origin;previous=bits;ready=true;
    float best=1e6f;
    for(Vec p:seats) {
        float score=dist(p,requested)+.115f*dist(anchor,p);
        if(score>=best || blocked(p,bits,.32f))continue;
        best=score;origin=p;
    }
    centre=origin;
    const float maxRadius=(side/2-1)/float(scale)-dist(anchor,origin);
    const auto &doors=world(bits).barriers();
    // Clip each ray at the first large step or scenery boundary. Reserve
    // space along that edge for ribbons, projecting stones and shadow ink.
    const auto start=cell(origin);
    nearest=maxRadius;
    for(int i=0;i<directions;++i) {
        const float theta=i*2*pi/directions;
        const Vec d{std::cos(theta),std::sin(theta)};
        float edge=maxRadius;
        const Vec end=origin+d*maxRadius;
        auto stop=[&](Block b) {
            if(b.y>.23f || b.h<.15f)return;
            b.w+=.105f;b.d+=.105f;
            float lo,hi;b.y=0;
            if(Ray{origin,end,.05f,.05f}.intersect(b,lo,hi))edge=std::min(edge,lo*maxRadius);
        };
        spatial(bits).visitSolids(origin,end,stop);
        for(int j=0;j<int(doors.size());++j) {
            if(dist(doors[j],origin)>maxRadius+1.9f)continue;
            gateContact(bits,j,doors[j],[&](const Block &b){stop(b);return false;});
        }
        int prev=start>=0?std::max(0,int(course[start])):0;
        for(float t=.03125f;t<edge;t+=.03125f) {
            const Vec q=origin+d*t;
            const int j=cell(q);
            if(j<0 || !inDistrict(q,-.03f,bits.district) ||
               course[j]==obstruction || std::abs(course[j]-prev)>16) {
                edge=std::max(.0f,t-.056f);
                break;
            }
            prev=course[j];
        }
        extent[i]=edge;
        nearest=std::min(nearest,edge);
    }
}
float BreachSurface::height(Vec q)const {
    int j=cell(q);
    float base=elevation(q,{0,uint8_t(area)});
    return base+(j>=0?std::max(0,int(course[j]))*unit:0.f);
}
float BreachSurface::limit(Vec d,float margin)const {
    float a=std::atan2(d.z,d.x)*(directions/(2*pi));
    int i=int(std::floor(a))+directions;
    // The more restrictive neighbour owns a corner. This prevents a
    // diagonal chord slipping between a lamp post and the wall behind it.
    return std::max(0.f,std::min(extent[i%directions],extent[(i+1)%directions])-margin);
}
Vec BreachSurface::trim(Vec p,float margin)const {
    const Vec v=p-centre;
    float length=v.len();
    if(length<.0001f || length+margin<=nearest)return p;
    float cap=limit(v,margin);
    return length<=cap?p:centre+v*(cap/length);
}
// Clip moving material to the actual two-metre triangular terrain. Most
// triangles are entirely in a plane. A triangle straddling a crest must
// retain the interpolated effect coordinates and the lift over the grade.
void BreachSurface::facet(Renderer &out,const Vertex &a,const Vertex &b,const Vertex &c) const {
    auto axis=[](V3 v,int i){return i==0?v.x:i==1?v.z:v.x-v.z;};
    auto edge=[&](const Vertex &p,const Vertex &q,float weight) {
        auto blend=[&](V3 u,V3 v){return u+(v-u)*weight;};
        V3 m=blend(p.p,q.p);
        float h=height({p.p.x,p.p.z}),j=height({q.p.x,q.p.z});
        m.y+=height({m.x,m.z})-(h+(j-h)*weight);
        return Vertex{m,blend(p.c,q.c),blend(p.n,q.n),p.material,blend(p.paint,q.paint)};
    };
    // Each cut reduces the number of grid boundaries still intersecting
    // the triangle. A small tolerance rejects splits on an existing edge.
    auto draw=[&](auto &&self,const Vertex &p,const Vertex &q,const Vertex &s,int start,int depth)->void {
        for(int i=start;i<3 && depth<12;++i) {
            float f=axis(p.p,i),g=axis(q.p,i),h=axis(s.p,i);
            float plane=2*std::ceil((std::min({f,g,h})+.0001f)*.5f);
            if(plane>=std::max({f,g,h})-.0001f)continue;
            f-=plane;g-=plane;h-=plane;
            auto cut=[&](const Vertex &a,const Vertex &b,const Vertex &c,float u,float v,float w) {
                Vertex l=edge(a,b,u/(u-v)),r=edge(a,c,u/(u-w));
                if(std::abs(u)>.0001f)self(self,a,l,r,i,depth+1);
                if(std::abs(v)>.0001f)self(self,l,b,c,i,depth+1);
                if(std::abs(w)>.0001f)self(self,c,r,l,i,depth+1);
            };
            if((g<0)==(h<0))cut(p,q,s,f,g,h);
            else if((f<0)==(h<0))cut(q,s,p,g,h,f);
            else cut(s,p,q,h,f,g);
            return;
        }
        out.data.push_back(p);out.data.push_back(q);out.data.push_back(s);
    };
    draw(draw,a,b,c,0,0);
}
const BreachSurface &Renderer::breachSurface(Vec origin,WorldState bits,int site) {
    if(site>=0) for(auto &f:ruptures) if(f.site==site && f.floor.area==bits.district) {
        f.floor.fit(origin,bits);
        return f.floor;
    }
    auto &patch=site>=0?unplaced:waterCut;
    if(patch.area!=bits.district || dist(patch.anchor,origin)>.01f) {
        patch.survey(*this,origin,bits.district,site>=0?3.875f:5.75f);
        patch.prepare(.5f);
    }
    patch.fit(origin,bits);
    return patch;
}
} // namespace dc
