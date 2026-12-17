#pragma once
#include "image.hpp"

namespace seven {
enum Stock {Field,Action,Card,Porter,Wings,Dark,Title};
struct Cut {
    int at; Stock roll; int id,first;
    float advance=1;
};
// Contact is the first wound or, for the Choir, the grab at frame 20.
// The floor and last two metres of the dive use the same native 30 fps
// studies as animation review. All other cameras shoot at 24 fps.
constexpr Cut edit[]{
    {0,Porter,3,18,1.25f}, {12,Porter,3,243,1.25f}, {22,Porter,3,43,1.25f},
    {40,Field,3,0}, {60,Card,3,0}, {90,Action,3,10}, {115,Field,3,29},
    {120,Field,2,0}, {140,Card,2,0}, {165,Field,2,24}, {172,Action,2,2},
    {200,Field,1,0}, {220,Card,1,0}, {247,Field,1,26}, {253,Action,1,3},
    {280,Field,4,0}, {300,Card,4,0}, {326,Field,4,23}, {334,Action,4,4},
    {360,Field,7,0}, {380,Card,7,0}, {407,Field,7,23}, {419,Action,7,9},
    {440,Field,9,0}, {460,Card,9,0}, {484,Action,9,4}, {507,Action,9,29},
    {520,Field,5,0}, {540,Card,5,0}, {570,Action,5,0},
    {600,Action,3,51}, {610,Field,2,29}, {616,Action,4,34},
    {623,Field,7,19}, {631,Action,9,45,1.54f}, {639,Wings,5,291,1.38f},
    {654,Dark,0,0}, {660,Title,0,0}, {720,Dark,0,0}
};
inline constexpr int cuts=std::size(edit)-1;
inline int cut(int f) {
    int i=0;
    while(i<cuts && edit[i+1].at<=f)i++;
    return i;
}
inline fs::path source(const Cut &c,int age){
    int n=c.first+int(std::round(age*c.advance));
    switch(c.roll) {
    case Field:return raw/(std::to_string(c.id)+"-"+std::to_string(n+100)+".png");
    case Action:return raw/("action-"+std::to_string(c.id)+"-"+std::to_string(n+100)+".png");
    case Porter: case Wings:{
        string kind=c.roll==Porter?"porter":"moth";
        return library/"sequences"/kind/(kind+"-"+std::to_string(n+1000)+".png");
    }
    default:throw std::runtime_error("Bad picture source");
    }
}
} // namespace seven
