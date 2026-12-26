#include "district-cull.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
#define CHECK(x) do { if(!(x))throw std::runtime_error(#x); } while(false)

int main() try {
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
