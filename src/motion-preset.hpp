#pragma once
#include <array>
#include <cstdint>
#include <initializer_list>

namespace dc::wire {
// A fixed zlib preset for crowded raids. These are short, recurring byte
// strings in the wire format. There is no previous frame, player profile
// or local struct padding in the dictionary. Keep it identical on every
// platform, and change the protocol version if any of the strings change.
inline constexpr auto motionDictionary=[] {
    std::array<uint8_t,1280> bytes{};
    size_t i=0;
    auto run=[&](uint8_t b,int n){while(n-- > 0)bytes[i++]=b;};
    auto put=[&](std::initializer_list<uint8_t> list){for(auto b:list)bytes[i++]=b;};
    // Inactive encounter clocks, empty slots and standard issue.
    put({241,216,255,255,241,216,255,255});
    run(0,28);put({255});run(0,11);
    for(bool equipped : {true,false}) {
        const size_t start=i;
        for(int slot=0;slot<3;++slot){run(255,11);put({0,255,0});}
        run(255,40);
        if(equipped){
            bytes[start]=41; bytes[start+11]=8;
            bytes[start+14]=39; bytes[start+25]=12;
            i=start+42;put({35,37,34,31,255,255,21,2,0,1,50,52});
            // Loose supplies use 16-bit counts minus one. The first six
            // cells are the full pockets and the two standard ammo stacks.
            i=start+82;put({3,0,1,0,1,0,2,0,23,0,31,0});
        }
        i=start+186;put({21,2,0,1,255,255,255});
        i=start+224;put({1});
    }
    // Stationary player, uninjured limbs, closed inventory and exit bits.
    run(0,53);put({200,66});run(0,16);put({255,0,0,0,0,60,140,90,70,70,85,85});
    run(0,31);put({64,0,0,0,0,240,216,255,255});run(0,28);
    put({255,255,11,0,0,0,0,0,0,0,12,0,0,0,0,1});
    run(0,8);put({255,255,18,0,0,0,0,0,0,0,3,0,0,0,0,1});
    run(0,12);put({64,128,63,8,0});run(255,10);put({0,255,255,46});
    run(255,8);put({223,255,63,127,0,0});
    // Guard and raider health columns with gaps, actor flags, uniforms,
    // common gait speeds and the players' weapon and stance records.
    run(65,32);run(72,7);run(0,17);
    for(int count : {1,4,2,7,8,11}){run(65,count);put({0});}
    put({0,0,1,0,1,1,1,1,1,0,0,0,0,0,0});
    put({1,2,1,2,2,1,1,2,1,1,2,2,1,1,1,1,2,6,2,2,2,6,2,2,6,2,2});
    run(1,34);put({9,1,1,9,1,1,1,9,1,1,1,1,1,9,1,1,1,1,1,1,1,1});
    put({2,2,6,6,2,6,6,2,2,2,6,2,2,6,2,2});run(3,7);run(7,7);
    put({0,0,32,16,32,33,0,48,32,0,16,32,0,0,16,0,32,16,0,48,0,32,0,0,16,32});
    put({32,16,192,16,32,144,32,192,16,32,0,16,0,208,224,192,16,32,0,208,16,224,192,16,32});
    run(0,34);run(23,6);put({0,23,23,30,23,23,23,30,23,30});run(30,10);run(0,56);
    for(int j=0;j<6;++j)put({88,2,12,128,1});
    return bytes;
}();
} // namespace dc::wire
