#include "district-cull.hpp"
#include "district-pages.hpp"
#include "district-visibility.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
#define CHECK(x) do { if(!(x))throw std::runtime_error(#x); } while(false)

static void openings() {
    using Box=DistrictRanges::Box;
    using Copy=DistrictInstances::Copy;
    DistrictVisibility sight;
    sight.reset(2);
    auto wall=[&](float a,float b,float lo,float hi,float z,int cell=0,int material=12) {
        uint8_t packed[6*16]{};
        int i=0;
        for(const auto &v:std::array<V3,6>{{{a,lo,z},{b,lo,z},{b,hi,z},{b,hi,z},{a,hi,z},{a,lo,z}}}) {
            int16_t p[]={int16_t(v.x*512),int16_t(v.y*512),int16_t(v.z*512)};
            std::memcpy(packed+i,p,6);
            packed[i+12]=uint8_t(material);
            i+=16;
        }
        sight.scan(cell,packed,6,{});
    };
    // Four packed rectangles surround a window. A swaying branch and
    // a wall in an inactive cell must both leave the aperture open.
    wall(-6,-1,-4,4,-4);wall(1,6,-4,4,-4);
    wall(-1,1,-4,-1,-4);wall(-1,1,1,4,-4);
    wall(-1,1,-1,1,-4,0,148);wall(-6,6,-4,4,-6,1);
    CHECK(sight.cells[0].panels.size()==4);
    const auto copy=[](float x,float z){return Copy{{{},1,0,1,0,0},{{x,0,z},{.2f,.2f,.2f}}};};
    const auto centre=copy(0,-8),side=copy(4,-8),edge=copy(2.1f,-8);
    DistrictInstances props;
    props.models.push_back({0,3,{centre,side,edge}});
    sight.buildRooms(props);
    CHECK(sight.facades.size()==2 && sight.facades[0].openings.size()==1);
    const DistrictRanges::Frustum view({},0,1,0,1,0,1,1);
    sight.begin(view);sight.visit(0);sight.end();
    CHECK(!sight.hidden(centre) && !sight.hidden(edge));
    CHECK(sight.hidden(side) && sight.stats.portals==1);
    CHECK(!sight.hidden(copy(1,-3)) && !sight.hidden(copy(4,-4)));
    CHECK(!sight.hidden(Box{{0,0,0},{2,2,2}}));
    CHECK(sight.hidden(side.box) && !sight.hidden(centre.box));
    CHECK(!sight.hidden(Box{{3,0,-8},{1.5f,1,1}}));
    // Occluders are transient. A teleport or a turn must not reuse them.
    sight.begin(view);sight.end();
    CHECK(!sight.hidden(side) && !sight.hidden(side.box));
    sight.begin(view);sight.visit(1);sight.end();
    CHECK(sight.hidden(centre) && sight.stats.rooms==1);
    sight.begin(DistrictRanges::Frustum({0,0,-7},0,1,0,1,0,1,1));
    sight.visit(0);sight.visit(1);sight.end();
    CHECK(!sight.hidden(centre));
    // A gap smaller than a depth pixel and a wall crossing the camera.
    sight.reset(1);
    wall(-4,-.01f,-4,4,-4);wall(.01f,4,-4,4,-4);
    sight.buildRooms(props);
    sight.begin(view);sight.visit(0);sight.end();
    CHECK(!sight.hidden(centre));
    sight.begin(DistrictRanges::Frustum({0,0,-3.99f},0,1,0,1,0,1,1));
    sight.visit(0);sight.end();
    CHECK(!sight.hidden(side));
}

static void cutouts() {
    // Both road and raised plot materials encode the same course in their
    // low five bits. Other surfaces must not inherit those flags.
    for(int m=0;m<256;++m) {
        bool expected=false;
        for(int course:{8,12,13,14,15,18,19})
            expected|=m==160+course || m==192+course;
        CHECK(DistrictRanges::cutout(m)==expected);
    }
    DistrictRanges ranges;
    ranges.reset(1);
    uint8_t packed[9*16]{};
    for(int i=0;i<9;++i) {
        const int16_t x=int16_t(i/3);
        std::memcpy(packed+16*i,&x,sizeof(x));
        packed[16*i+12]=i==4?206:163;
    }
    ranges.append(0,12,9,packed,{},1,1);
    using Runs=std::vector<std::pair<int,int>>;
    Runs runs;
    auto submit=[&](bool middle) {
        runs.clear();
        return ranges.submit(0,[&](const auto &box){return middle || box.centre.x!=1;},
                             [&](int first,int n){runs.emplace_back(first,n);});
    };
    CHECK(submit(true));
    CHECK((runs==Runs{{12,9}}));
    CHECK(!submit(false));
    CHECK((runs==Runs{{12,3},{18,3}}));
    ranges.reset(1);
    CHECK(!submit(true) && runs.empty());
}

static void residency() {
    DistrictPages p;
    constexpr auto size=DistrictPages::vertices;
    p.init(3*size+3,2);
    CHECK(p.active() && p.table.size()==4 && p.capacity()==2*size && size%3==0);
    CHECK(p.place(2)==0 && p.place(1)==1 && p.place(2)==0);
    CHECK(p.place(0)==1 && p.table[1].slot==-1 && p.evictions==1);
    p.rank(0,0);p.want(2*size-3,6,1);p.prioritise();
    CHECK(p.table[1].wanted && !p.table[0].wanted);
    CHECK(p.place(1)==0 && p.place(3)==1 && p.table[1].slot==0);
    DistrictPages small;
    small.init(size,2);
    CHECK(!small.active() && small.capacity()==size);
}

int main() try {
    openings();
    cutouts();
    residency();
    using F=DistrictRanges::Frustum;
    using Box=DistrictRanges::Box;
    const F north({0,0,0},0,1,0,1,0,1,2);
    CHECK(north(Box{{0,0,-4},{}}));
    CHECK(!north(Box{{0,0,4},{}}));
    CHECK(north(Box{{4.5f,0,-4},{.6f,0,0}}));
    CHECK(!north(Box{{4.5f,0,-4},{.4f,0,0}}));
    CHECK(!north(Box{{0,3,-4},{}}));
    // Verify against the actual clip inequalities at several poses.
    const V3 eye{.7f,1.6f,-2.2f};
    for(float yaw:{-.43f,1.9f})for(float pitch:{-1.45f,0.f,.82f})for(float roll:{0.f,-.28f}) {
        float sy=std::sin(yaw),cy=std::cos(yaw),sp=std::sin(pitch),cp=std::cos(pitch);
        F frustum(eye,sy,cy,sp,cp,roll,1.13f,1.85f);
        for(int x=-12;x<=12;x+=2)for(int y=-8;y<=8;y+=2)for(int z=-12;z<=12;z+=2) {
            const V3 v{float(x),float(y),float(z)};
            float f=v.x*sy-v.z*cy,r=v.x*cy+v.z*sy,u=v.y*cp-f*sp;
            float forward=f*cp+v.y*sp;
            float side=std::abs(r*std::cos(roll)-u*std::sin(roll))*1.13f;
            float up=std::abs(r*std::sin(roll)+u*std::cos(roll))*1.85f;
            if(forward>std::max(side,up)+.001f)CHECK(frustum(Box{eye+v,{}}));
            if(forward<std::max(side,up)-.001f)CHECK(!frustum(Box{eye+v,{}}));
        }
    }
    // The same cell can straddle two GPU uploads. Preserve indices so
    // the packed creases and animated lid ranges keep their meaning.
    DistrictRanges ranges;
    ranges.reset(1);
    auto add=[&](int start,int16_t z) {
        uint8_t packed[3*16]{};
        for(int i=0;i<3;++i)std::memcpy(packed+i*16+4,&z,2);
        ranges.append(0,start,3,packed,{0,0,-4},1.f/512);
    };
    add(12,0);add(15,-512);add(18,4096);add(21,-512);
    int calls=0;
    ranges.submit(0,north,[&](int start,int n) {
        CHECK((calls==0 && start==12 && n==6) || (calls==1 && start==21 && n==3));
        ++calls;
    });
    CHECK(calls==2);
    ranges.reset(1);
    CHECK(ranges.cells.front().empty());
    // A trunk and the rest of its crown can arrive in separate uploads.
    // Timber stacks, shrubs, props, and trees behind the camera stay out.
    auto tree=[&](int first,int material,int finish,int z) {
        uint8_t packed[3*16]{};
        for(int i=0;i<3;++i){
            packed[i*16+12]=uint8_t(material);
            packed[i*16+15]=uint8_t(finish);
        }
        ranges.append(0,first,3,packed,{0,0,float(z)},1.f/512);
    };
    tree(0,135,0,-20); tree(3,13,6,-20);
    tree(6,135,0,-20); tree(9,148,0,-20);
    tree(12,13,2,-20); tree(15,13,0x3a,-60);
    tree(18,0,0,-20); tree(21,148,0,25);
    tree(24,0,0,-20); tree(27,148,0,-155);
    tree(30,0,0,-20); tree(33,135,0,-20);
    // A clipped run can begin or end inside a crown. Each triangle must
    // reach one program in the original order, even across upload blocks.
    for(int first=0;first<36;first+=3)for(int end=first;end<=36;end+=3){
        int cursor=first;
        ranges.splitPines(0,first,end-first,[&](int start,int n,bool needles){
            CHECK(start==cursor && n>0 && n%3==0);
            for(;cursor<start+n;cursor+=3)
                CHECK(needles==(cursor==6 || cursor==9 || cursor==21 || cursor==27));
        });
        CHECK(cursor==end);
    }
    CHECK(ranges.cells[0][3].box.half.x>.57f);
    calls=0;
    ranges.silhouettes(0,north,100,[&](int start,int n){
        CHECK((calls==0 && start==6 && n==6) || (calls==1 && start==15 && n==3));
        ++calls;
    });
    CHECK(calls==2);
    ranges.reset(1);
    CHECK(ranges.trees.front().empty());
    std::cout<<"District camera and packed ranges passed.\n";
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
