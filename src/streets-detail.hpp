#pragma once
#include "sculpt.hpp"

namespace dc {
namespace street {
using Wall=StreetIndex::Wall;
constexpr V3 up{0,1,0};
inline float dot(V3 a,V3 b) {return a.x*b.x+a.y*b.y+a.z*b.z;}
inline float fade(float d,float limit) {
    const float t=clamp((limit-d)*5/limit,0.f,1.f);
    return t*t*(3-2*t);
}

// Test the entire service envelope against the finished district, including
// shop lettering, shutters, projecting lintels, pipes and ornamental tiles.
// The 4 m cover bins use a coarser grid than the actual wall anchor.
inline bool space(const Renderer &r,const Wall &w,float half,float top) {
    constexpr int count=mapSize::half/2;
    if(r.cover.size()!=count*count)return false;
    auto cell=[](float v){return clamp(int((v+mapSize::half)*.25f),0,count-1);};
    constexpr float q=1.f/mapSize::units;
    const float reach=half+.26f;
    for(int z=cell(w.at.z-reach);z<=cell(w.at.z+reach);++z)
    for(int x=cell(w.at.x-reach);x<=cell(w.at.x+reach);++x) {
        auto range=r.cover[size_t(x+z*count)];
        for(unsigned i=range.begin;i<range.begin+range.count;++i) {
            auto &p=r.coverData[i].p;
            if(std::max({p[1],p[4],p[7]})*q<w.at.y+.19f || std::min({p[1],p[4],p[7]})*q>w.at.y+top)continue;
            auto local=[&](int j){
                float a=p[j]*q-w.at.x,b=p[j+2]*q-w.at.z;
                return Vec{a*w.normal.z-b*w.normal.x,a*w.normal.x+b*w.normal.z};
            };
            Vec a=local(0),b=local(3),c=local(6);
            if(std::max({a.z,b.z,c.z})<.012f || std::min({a.z,b.z,c.z})>.245f ||
               std::max({a.x,b.x,c.x})<-half || std::min({a.x,b.x,c.x})>half)continue;
            return false;
        }
    }
    return true;
}

inline int mount(const Renderer &r,const Wall &w) {
    const uint32_t hash=StreetIndex::seed(w.at);
    bool wide=w.width>2.f;
    if(hash%5>=(wide?3u:2u))return -1;
    // Give each bank of services its own stretch of frontage. A complete
    // bay takes precedence over a narrow return. Resolve ties in facade
    // space so nothing moves when the camera approaches from the other end.
    for(auto &other:r.streetIndex.walls) {
        V3 u=other.at-w.at;
        if(std::abs(u.x)>5.f || std::abs(u.z)>5.f || &w==&other ||
           w.normal.x*other.normal.x+w.normal.z*other.normal.z<.99f)continue;
        bool full=other.width>2.f;
        if(StreetIndex::seed(other.at)%5>=(full?3u:2u))continue;
        float along=u.x*w.normal.z-u.z*w.normal.x;
        if(std::abs(along)<4.75f && std::abs(u.x*w.normal.x+u.z*w.normal.z)<.05f &&
           (wide==full?along<0:full))return -1;
    }
    // A powered gate slides along its piers. Leave both pockets bare.
    for(const auto &door:world({0,uint8_t(r.streetIndex.district)}).doors)
        if(dist(door,{w.at.x,w.at.z})<door.width+1.2f)return -1;
    if(wide && space(r,w,1.29f,2.71f))return 2;
    if(space(r,w,.145f,2.1f))return 1;
    return -1;
}

constexpr Color tar{.078f,.104f,.135f},zinc{.51f,.576f,.59f},paper{.86f,.787f,.59f};
struct Services {
    Sculpt mesh;
    V3 origin,along,out;
    int level;
    V3 p(float x,float y,float z)const {return origin+along*x+up*y+out*z;}
    void line(V3 a,V3 b,float radius,Color c,int caps=0) {
        mesh.section(a,b,radius,radius,1,c,level+4,caps,3);
    }
    // Folded enclosures. Dark returns wrap onto the top and edge, leaving
    // the back open where the panel enters the masonry.
    void panel(float x,float y,float z,float w,float h,float d,Color c) {
        V3 centre=p(x,y,z),a=along*(w*.5f),b=up*(h*.5f),back=out*d;
        V3 points[]={centre-a-b,centre+a-b,centre+a+b,centre-a+b};
        mesh.strip(points[0],points[1],points[2],points[3],out,c,3);
        V3 normals[]={up*(-1),along,up,along*(-1)};
        for(int i=0;i<4;++i) {
            V3 l=points[i],r=points[(i+1)%4];
            mesh.strip(l-back,r-back,r,l,normals[i],c*(i==2?1.24f:i==0?.46f:.69f),3);
        }
    }
    void disc(float x,float y,float z,float r,float depth,Color c,int sides,float material=3) {
        mesh.section(p(x,y,z-depth),p(x,y,z),r,r,1,c,sides,2,material);
    }
    void gauge(float x,float y,float z,float radius,uint32_t seed) {
        int n=6+level*3;
        disc(x,y,z,radius,.038f,tar,n);
        disc(x,y,z+.007f,radius*.84f,.009f,paper,n,0);
        V3 hub=p(x,y,z+.011f);
        if(level>=2)for(int i=0;i<7;++i) {
            float a=4.2f*i/6.f-2.1f;
            V3 tip=along*std::sin(a)+up*std::cos(a),side=V3::cross(tip,out)*(.052f*radius);
            mesh.face(hub+tip*(.55f*radius),hub+tip*(.78f*radius)-side,
                      hub+tip*(.78f*radius)+side,out,i==6?rust:ink);
        }
        V3 needle=V3::unit(up+along*((seed%5)*.73f-1.45f));
        mesh.face(hub+needle*(.68f*radius)+out*.002f,hub+along*(radius*.11f),hub-along*(radius*.11f),out,ink);
        if(level>=2)disc(x,y,z+.016f,radius*.12f,.009f,ink,6);
    }
    void riser(float x,float y,float end,float r,Color enamel) {
        const float z=r+.032f;
        line(p(x,y,z),p(x,end,z),r,enamel);
        for(float h:{y,end}) {
            line(p(x,h,-.005f),p(x,h,z),r,tar);
            line(p(x,h-.044f,z),p(x,h+.044f,z),r*1.21f,steel,3);
        }
        for(float t:{.19f,.84f}) {
            const float h=y+t*(end-y);
            panel(x,h,z,.21f,.044f,z+.003f,tar);
            line(p(x,h-.024f,z),p(x,h+.024f,z),r+.008f,zinc,3);
            if(level>=2)for(float u:{-.084f,.084f})disc(x+u,h,z+.012f,.013f,.014f,zinc,6);
        }
        if(level==3)for(int i=0;i<2;++i) {
            float h=y+.177f+.029f*i;
            line(p(x,h,z),p(x,h+.018f,z),r+.003f,paper,3);
        }
    }
    // A pair of glands sits above the instrument panel. Loose wire follows
    // the shallow sag between them. The narrow uprights support one riser.
    void feeder(float x,float to,float y,Color paint) {
        const float z=.153f;
        for(float a:{x,to}) {
            panel(a,y,.126f,.174f,.21f,.131f,tar);
            disc(a,y,.165f,.067f,.045f,zinc,8);
            disc(a,y,.182f,.041f,.021f,ink,6);
        }
        const int steps=4+level*2;
        for(int k=0;k<level;++k) {
            auto point=[&](float f) {
                return p(x+(to-x)*f,y-4*f*(1-f)*(.147f+.104f*k),z+.026f*f*(1-f));
            };
            for(int i=0;i<steps;++i) {
                V3 a=point(float(i)/steps),b=point(float(i+1)/steps);
                const V3 lap=V3::unit(b-a)*.003f;
                line(a-lap,b+lap,k?.012f:.021f,k==1?paint:ink);
            }
        }
    }
    void extractor(float y,Color paint) {
        // A swept blade and guard behind the lip of a cast fan cowling.
        disc(0,y,.158f,.299f,.015f,zinc,12+level*3);
        disc(0,y,.163f,.27f,.009f,ink,12+level*3,0);
        V3 centre=p(0,y,.168f);
        for(int i=0;i<6;++i) {
            float a=pi*i/3.f;
            V3 u=up*std::cos(a)+along*std::sin(a),v=V3::cross(u,out);
            mesh.strip(centre+u*.034f,centre+u*.213f-v*.069f,centre+u*.245f+v*.068f,
                       centre+u*.051f+v*.043f,out,zinc*(i%2?.79f:.62f),3);
        }
        if(level>=2)for(float sign:{-1.f,1.f})
            line(p(-.207f,y-sign*.207f,.181f),p(.207f,y+sign*.207f,.181f),.012f,tar,3);
        disc(0,y,.198f,.067f,.038f,paint,9);
        if(level==3)disc(0,y,.204f,.026f,.009f,zinc,6);
    }
    void draw(const Wall &w,bool works) {
        uint32_t key=StreetIndex::seed(w.at);
        constexpr Color city[]={{.122f,.39f,.396f},{.174f,.292f,.457f},{.606f,.26f,.155f}};
        constexpr Color plant[]={{.557f,.255f,.114f},{.52f,.137f,.116f},{.273f,.36f,.267f}};
        Color paint=(works?plant:city)[(key>>6)%3];
        if(w.clearance==1) {
            riser(0,.282f,2.012f,.044f,paint);
            const float h=1.26f+(key%8)*.035f;
            panel(0,h,.132f,.205f,.286f,.138f,tar);
            gauge(0,h,.156f,.086f,key);
            return;
        }
        const float side=(key&0x100)?1.f:-1.f;
        const float x=-.84f*side,to=.935f*side;
        const float y=1.43f+.041f*(key%7);
        riser(x,.295f,2.397f,.062f,paint);
        feeder(x,to,2.49f,paint);
        line(p(to,2.49f,.065f),p(to,1.33f,.065f),.028f,steel);
        line(p(to,1.33f,.065f),p(.28f*side,1.33f,.065f),.028f,steel);
        panel(to,1.33f,.105f,.101f,.097f,.109f,tar);
        panel(to,1.963f,.107f,.164f,.047f,.113f,zinc);
        // Box lip, separate enamel door and an inset reveal.
        panel(0,y,.124f,.712f,.763f,.13f,tar);
        panel(0,y,.149f,.656f,.703f,.031f,paint);
        panel(0,y+.374f,.186f,.762f,.051f,.191f,zinc);
        if((key>>6)%3==(works?0:1))extractor(y,paint);
        else {
            panel(0,y-.2f,.157f,.516f,.161f,.016f,ink);
            for(int n=0;n<(level==1?2:4);++n)
                panel(0,y-.145f-n*(level==1?.09f:.036f),.184f,.489f,.021f,.03f,zinc*.79f);
            gauge(-.118f,y+.106f,.18f,.126f,key);
            panel(.155f,y+.105f,.158f,.176f,.212f,.012f,tar);
            for(int i=0;i<3;++i)panel(.155f,y+.167f-.058f*i,.169f,.121f,.031f,.012f,i?zinc:gold);
        }
        if(level>=2) {
            for(float sign:{-1.f,1.f}) {
                panel(.323f*side,y+.235f*sign,.177f,.043f,.103f,.051f,steel);
                disc(-.29f*side,y+.299f*sign,.166f,.022f,.021f,zinc,6);
            }
            // A second, smaller supply line clipped to the same wall.
            riser(x+.186f*side,.298f,2.155f,.024f,tar);
        }
    }
};
struct Nearby {
    static constexpr size_t N=12;
    struct Item {float d;Wall *object;};
    array<Item,N> items;
    size_t count=0;
    void add(float d,Wall &object) {
        if(count==N && d>=items.back().d)return;
        size_t i=count;
        if(i==N)--i; else ++count;
        while(i && d<items[i-1].d) {
            items[i]=items[i-1];
            --i;
        }
        items[i]={d,&object};
    }
};

inline void draw(Renderer &r,WorldState bits,const View &v,V3 camera,float focal) {
    auto &index=r.streetIndex;
    int tier=r.detailTier;
    if(!tier || v.menu || !index.active() || index.district!=bits.district)return;
    const float reach=12+6*tier;
    const float lens=focal*.82f;
    DistrictRanges::Frustum visible(camera,std::sin(v.yaw),std::cos(v.yaw),
                                    std::sin(v.pitch),std::cos(v.pitch),0,lens/r.displayAspect(),lens);
    Nearby services;
    for(auto &wall:index.walls) {
        V3 centre=wall.at+up*1.47f;
        V3 delta=camera-centre;
        if(wall.clearance<0 || std::abs(delta.x)>reach || std::abs(delta.z)>reach ||
           delta.x*wall.normal.x+delta.z*wall.normal.z<-.1f)continue;
        float d=dot(delta,delta);
        if(d>=reach*reach || !visible({centre,{1.3f,1.45f,1.3f}}))continue;
        if(!wall.clearance)wall.clearance=mount(r,wall);
        if(wall.clearance>0)services.add(d,wall);
    }
    // Keep the outermost fittings within the thickness of the wall as
    // they recede. A distant panel can never appear on the interior.
    for(size_t i=0;i<std::min(services.count,size_t(2+2*tier));++i) {
        const Wall &wall=*services.items[i].object;
        const float d=std::sqrt(services.items[i].d);
        const V3 n{wall.normal.x,0,wall.normal.z};
        const int detail=d>reach*.57f ? 1 : tier;
        Services model{{r},wall.at-n*(.21f*(1-fade(d,reach))),V3::cross(up,n),n,detail};
        model.draw(wall,index.district==mapSize::blackpine);
    }
}
} // namespace street
inline void streetDetails(Renderer &r,const Game &g,const View &v,V3 camera,float focal) {
    street::draw(r,g.bits,v,camera,focal);
}
} // namespace dc
