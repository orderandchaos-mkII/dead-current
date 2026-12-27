#include "district-visibility.hpp"
#include <numeric>

namespace dc {
namespace {
using Box=DistrictVisibility::Box;
using Rect=DistrictVisibility::Rect;
float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
float radius(V3 v,V3 half){return std::abs(v.x)*half.x+std::abs(v.y)*half.y+std::abs(v.z)*half.z;}
V3 low(V3 a,V3 b){return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};}
V3 high(V3 a,V3 b){return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};}
constexpr float empty=1.e6f;
}

void DistrictVisibility::reset(size_t n) {
    cells.clear();cells.resize(n);
    facades.clear();rooms.clear();
}

void DistrictVisibility::scan(size_t cell,const uint8_t *bytes,int count,V3 origin) {
    auto &panels=cells[cell].panels;
    const auto point=[&](const uint8_t *v) {
        int16_t p[3];std::memcpy(p,v,6);
        return origin+V3{p[0]/512.f,p[1]/512.f,p[2]/512.f};
    };
    // Frame::quad emits ABC, CDA. Test the two shared vertices, then
    // require a complete parallelogram on the packed millimetre grid.
    // A split across upload blocks or distant cells simply loses a proxy.
    for(int i=0;i+6<=count;i+=3,bytes+=48) {
        int m=bytes[12];
        if(!(m==0 || m==3 || m==12 || m==13 || (m>=54 && m<=59) || m==82 || m==90))continue;
        if(m!=bytes[60] || std::memcmp(bytes,bytes+80,6) || std::memcmp(bytes+32,bytes+48,6))continue;
        V3 a=point(bytes),b=point(bytes+16),c=point(bytes+32),d=point(bytes+64);
        const auto ab=b-a,ad=d-a,cd=c-d;
        if(ab.x!=cd.x || ab.y!=cd.y || ab.z!=cd.z)continue;
        if(a.y==b.y && a.y==c.y) {
            if(std::abs(ab.x*ad.z-ab.z*ad.x)<3.f)continue;
        } else {
            if(a.y!=b.y)std::swap(b,d);
            if(a.y!=b.y || c.y!=d.y || a.x!=d.x || a.z!=d.z || b.x!=c.x || b.z!=c.z)continue;
            const auto u=b-a;
            if(dot(u,u)<.16f || std::abs(a.y-c.y)<.32f || dot(u,u)*(a.y-c.y)*(a.y-c.y)<.36f)continue;
        }
        panels.push_back({a,b,c,d});
        i+=3;bytes+=48;
    }
}

void DistrictVisibility::Depth::clear(const Frustum &view) {
    covered=0;
    pixels.fill(empty);
    eye=view.eye;
    z=(view.planes[0]+view.planes[1])*.5f;
    x=(view.planes[0]-view.planes[1])*(width*.25f);
    y=(view.planes[2]-view.planes[3])*(height*.25f);
}

void DistrictVisibility::Depth::raster(const Panel &panel) {
    // The depth upper bound is the farthest vertex. Reject near-plane
    // crossings rather than projecting a point through the viewer.
    float back=0;
    V3 p[4]={panel.a-eye,panel.b-eye,panel.c-eye,panel.d-eye};
    for(auto &v:p) {
        const float f=dot(v,z);
        if(f<.09f || f>120.f)return;
        back=std::max(back,f);
        v={width*.5f+dot(v,x)/f,height*.5f+dot(v,y)/f,0};
    }
    const V3 lo=low(low(p[0],p[1]),low(p[2],p[3]));
    const V3 hi=high(high(p[0],p[1]),high(p[2],p[3]));
    const int left=std::max(0,int(std::ceil(lo.x))),right=std::min(width,int(std::floor(hi.x)));
    const int bottom=std::max(0,int(std::ceil(lo.y))),top=std::min(height,int(std::floor(hi.y)));
    if(left>=right || bottom>=top)return;

    // Half spaces contracted by half a pixel on both axes. Requiring all
    // four corners to be inside one actual face preserves subpixel slits.
    const float winding=V3::cross(p[1]-p[0],p[2]-p[0]).z;
    if(std::abs(winding)<.001f)return;
    V3 planes[4];
    for(int i=0;i<4;i++) {
        const V3 a=p[i],d=(p[(i+1)%4]-a)*(winding>0?1.f:-1.f);
        const float u=-d.y,v=d.x;
        planes[i]={u,v,u*(.5f-a.x)+v*(.5f-a.y)-.51f*(std::abs(u)+std::abs(v))};
    }
    for(int row=bottom;row<top;row++) {
        float l=float(left),r=float(right-1);
        for(auto n:planes) {
            const float cut=-n.z-n.y*row;
            if(n.x>0)l=std::max(l,cut/n.x);
            else if(n.x<0)r=std::min(r,cut/n.x);
            else if(cut>0){r=-1;break;}
        }
        if(l>r)continue;
        auto *line=pixels.data()+row*width;
        for(int i=int(std::ceil(l));i<=int(r);i++){
            covered+=line[i]==empty;
            line[i]=std::min(line[i],back+.035f);
        }
    }
}

void DistrictVisibility::Depth::reduce() {
    for(int row=0;row<height;row+=tile)for(int col=0;col<width;col+=tile) {
        float f=0;
        for(int j=0;j<tile && f<empty;j++) {
            auto p=pixels.data()+(row+j)*width+col;
            for(int k=0;k<tile;k++)f=std::max(f,p[k]);
        }
        farthest[(row/tile)*(width/tile)+col/tile]=f;
    }
}

bool DistrictVisibility::Depth::hides(const Box &box) const {
    const auto v=box.centre-eye,h=box.half;
    const float centre=dot(v,z),extent=radius(z,h);
    const float front=centre-extent,back=centre+extent;
    if(front<.1f)return false;
    // Bound the full perspective projection, including the far corners
    // when the entire box is on one side of the centre of the screen.
    const auto bounds=[&](V3 axis,int size,int &lo,int &hi) {
        const float c=dot(v,axis),r=radius(axis,h);
        lo=std::max(0,int(std::floor(size*.5f+(c-r)/(c-r<0?front:back)-.02f)));
        hi=std::min(size-1,int(std::floor(size*.5f+(c+r)/(c+r>0?front:back)+.02f)));
    };
    int x0,x1,y0,y1;
    bounds(x,width,x0,x1);bounds(y,height,y0,y1);
    if(x1<x0 || y1<y0 || pixels[y0*width+x0]>=front || pixels[y1*width+x1]>=front)return false;
    for(int ty=y0/tile;ty<=y1/tile;ty++)for(int tx=x0/tile;tx<=x1/tile;tx++){
        if(farthest[ty*(width/tile)+tx]<front)continue;
        const int right=std::min((tx+1)*tile-1,x1),bottom=std::min((ty+1)*tile-1,y1);
        for(int j=std::max(ty*tile,y0);j<=bottom;j++)
            for(int i=std::max(tx*tile,x0);i<=right;i++)if(pixels[j*width+i]>=front)return false;
    }
    return true;
}

namespace {
// The section of the projected box that lies between two wall strips
// remains visible, however narrow the gap or how distant the room.
std::vector<Rect> gaps(std::vector<Rect> &panels,Rect outer) {
    std::vector<float> edges;
    for(auto p:panels){edges.push_back(p.left);edges.push_back(p.right);}
    // Keep the comparator local. The freestanding browser build doesn't
    // link libc++'s out-of-line specialization for a float pointer.
    std::sort(edges.begin(),edges.end(),[](float a,float b){return a<b;});
    std::sort(panels.begin(),panels.end(),[](auto a,auto b){return a.bottom<b.bottom;});
    std::vector<Rect> openings;
    for(size_t i=1;i<edges.size();i++) {
        const float a=edges[i-1],b=edges[i];
        if(a==b)continue;
        float y=outer.bottom;
        for(auto p:panels)if(p.left<=a && p.right>=b) {
            if(y<p.bottom)openings.push_back({a,b,y,p.bottom});
            y=std::max(y,p.top);
        }
        if(y<outer.top)openings.push_back({a,b,y,outer.top});
    }
    return openings;
}

struct Wall {
    // The integer line equation avoids combining almost-coplanar walls
    // across narrow gaps, even at a rotated corner of a building.
    int x,z;
    int64_t plane;
    const DistrictVisibility::Panel *panel;
    bool operator<(const Wall &w) const {
        return x!=w.x ? x<w.x : z!=w.z ? z<w.z : plane<w.plane;
    }
};
}

void DistrictVisibility::buildRooms(const DistrictInstances &props) {
    facades.clear();rooms.clear();
    for(const auto &model:props.models)for(const auto &copy:model.copies) {
        const int index=int(copy.transform.room);
        if(index<0)continue;
        if(index>=int(rooms.size()))rooms.resize(index+1);
        auto &room=rooms[index];
        auto &b=room.box;
        const auto &v=copy.box;
        if(!room.occupied)b=v;
        else {
            const V3 a=low(b.centre-b.half,v.centre-v.half),c=high(b.centre+b.half,v.centre+v.half);
            b={(a+c)*.5f,(c-a)*.5f};
        }
        room.occupied=true;
    }
    if(rooms.empty())return;
    std::vector<Wall> walls;
    std::vector<Rect> pieces;
    for(int cell=0;cell<int(cells.size());cell++) {
        walls.clear();
        for(const auto &q:cells[cell].panels)if(q.vertical()) {
            int x=int((q.b.x-q.a.x)*512),z=int((q.b.z-q.a.z)*512);
            const int unit=std::gcd(x,z);
            if(!unit)continue;
            if(x<0 || (x==0 && z<0)){x=-x;z=-z;}
            x/=unit;z/=unit;
            const int64_t d=int64_t(q.a.z*512)*x-int64_t(q.a.x*512)*z;
            walls.push_back({x,z,d,&q});
        }
        std::sort(walls.begin(),walls.end());
        for(size_t i=0;i<walls.size();) {
            const auto &line=walls[i];
            const V3 u=V3::unit({float(line.x),0,float(line.z)}),n{-u.z,0,u.x};
            Rect limits{empty,-empty,empty,-empty};
            pieces.clear();
            do {
                const auto &q=*walls[i++].panel;
                const float a=dot(u,q.a),b=dot(u,q.b);
                const Rect r{std::min(a,b),std::max(a,b),std::min(q.a.y,q.c.y),std::max(q.a.y,q.c.y)};
                pieces.push_back(r);
                limits={std::min(limits.left,r.left),std::max(limits.right,r.right),
                        std::min(limits.bottom,r.bottom),std::max(limits.top,r.top)};
            }while(i<walls.size() && !(line<walls[i]));
            if(limits.right-limits.left<1.5f || limits.top-limits.bottom<1.1f || pieces.size()>256)continue;
            facades.push_back({cell,u,dot(n,line.panel->a),limits,gaps(pieces,limits)});
        }
    }
    for(auto &room:rooms)if(room.occupied) {
        const auto &b=room.box;
        for(int i=0;i<int(facades.size());i++) {
            const auto &f=facades[i];
            const V3 u=f.axis,n{-u.z,0,u.x};
            const float along=dot(u,b.centre),r=radius(u,b.half);
            if(std::abs(dot(n,b.centre)-f.plane)>radius(n,b.half)+12 ||
               along+r+8<f.limits.left || along-r-8>f.limits.right ||
               b.centre.y+b.half.y+2<f.limits.bottom || b.centre.y-b.half.y-2>f.limits.top)continue;
            room.sides.push_back(i);
        }
    }
}

bool DistrictVisibility::Facade::hides(V3 eye,const Box &box) const {
    const V3 normal{-axis.z,0,axis.x};
    const float distance=plane-dot(eye,normal);
    if(std::abs(distance)<.25f)return false;
    const V3 n=normal*(distance<0?-1.f:1.f),v=box.centre-eye;
    const float d=std::abs(distance),mid=dot(n,v),r=radius(n,box.half);
    const float near=mid-r,far=mid+r;
    if(near<=d+.02f)return false;
    // Bound all eight projected corners. If a footprint runs outside
    // the facade or touches even one portal, leave it for the GPU.
    const float a=dot(axis,v),h=radius(axis,box.half),x=dot(axis,eye);
    const auto lo=[&](float k){return d*k/(k<0?near:far)-.012f;};
    const auto hi=[&](float k){return d*k/(k>0?near:far)+.012f;};
    const Rect p{x+lo(a-h),x+hi(a+h),eye.y+lo(v.y-box.half.y),eye.y+hi(v.y+box.half.y)};
    if(p.left<=limits.left || p.right>=limits.right || p.bottom<=limits.bottom || p.top>=limits.top)return false;
    for(auto gap:openings)
        if(p.right>=gap.left && p.left<=gap.right && p.top>=gap.bottom && p.bottom<=gap.top)return false;
    return true;
}

void DistrictVisibility::begin(const Frustum &view) {
    eye=view.eye;
    ready=false;
    stats={};
    if(hierarchical)depth.clear(view);
    if(portals) {
        for(auto &c:cells)c.visible=false;
        for(auto &room:rooms)room.state=0;
    }
}

void DistrictVisibility::visit(size_t index,float distance) {
    auto &cell=cells[index];
    cell.visible=true;
    if(!hierarchical || (adaptive && distance>24))return;
    for(const auto &panel:cell.panels) {
        // At a coarse resolution most distant wall fragments cover
        // less than a full pixel. Prioritise substantial nearby panels.
        if(adaptive) {
            const auto delta=(panel.a+panel.c)*.5f-eye,diag=panel.c-panel.a;
            const float d2=dot(delta,delta),size2=dot(diag,diag);
            if(d2>size2*14 || d2>800+size2 || dot(delta,depth.z)<0)continue;
        }
        depth.raster(panel);
        ++stats.panels;
    }
}

void DistrictVisibility::end() {
    ready=hierarchical && (!adaptive || depth.covered>Depth::width*Depth::height/20);
    if(ready)depth.reduce();
}

bool DistrictVisibility::hidden(const Box &bounds) {
    if(!ready || !depth.hides(bounds))return false;
    ++stats.hidden;
    return true;
}

bool DistrictVisibility::hidden(const DistrictInstances::Copy &copy) {
    if(portals && copy.transform.room>=0) {
        auto &room=rooms[int(copy.transform.room)];
        const auto behind=[&](const Box &box) {
            for(int i:room.sides) {
                const auto &f=facades[i];
                if(cells[f.cell].visible && f.hides(eye,box))return true;
            }
            return false;
        };
        if(!room.state) {
            room.state=behind(room.box)?-1:1;
            if(room.state<0)++stats.rooms;
        }
        if(room.state<0 || behind(copy.box)){++stats.portals;return true;}
    }
    return hidden(copy.box);
}
} // namespace dc
