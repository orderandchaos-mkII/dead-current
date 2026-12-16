// Original title lettering in 100-unit cap heights. Counter contours use
// even/odd fill. The little broken corners survive a small video preview.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace film {
struct Point { float x,y; };
using Stroke=std::vector<Point>;
struct Letter {
    float advance;
    std::vector<Stroke> path;
};
inline Letter letter(char c){
    switch(c){
        case 'D': return {71,{
            {{0,0},{45,0},{59,6},{69,18},{71,32},{71,70},{67,84},{58,94},{45,100},{0,100}},
            {{23,20},{23,80},{39,80},{46,76},{48,69},{48,30},{45,23},{39,20}}}};
        case 'E': return {61,{{
            {0,0},{61,0},{61,20},{23,20},{23,39},{53,39},{53,59},{23,59},{23,80},{61,80},{61,100},{0,100}}}};
        case 'A': return {78,{
            {{0,100},{23,0},{56,0},{78,100},{54,100},{51,82},{27,82},{23,100}},
            {{30,63},{48,63},{39,20}}}};
        case 'C': return {71,{{
            {71,34},{48,34},{48,28},{46,22},{41,19},{29,19},{24,23},{23,30},{23,71},{25,78},{30,81},
            {41,81},{47,77},{48,71},{48,65},{71,65},{71,78},{67,89},{57,98},{46,101},{25,101},{13,97},
            {3,87},{0,74},{0,26},{4,13},{14,3},{25,-1},{46,-1},{58,3},{68,13},{71,25}}}};
        case 'U': return {71,{{
            {0,0},{23,0},{23,71},{25,78},{30,81},{41,81},{46,78},{48,71},{48,0},{71,0},{71,75},{68,87},
            {58,97},{46,101},{25,101},{13,97},{3,87},{0,75}}}};
        case 'R': return {74,{
            {{0,0},{49,0},{61,4},{70,15},{70,44},{64,54},{54,60},{74,100},{48,100},
             {32,64},{23,64},{23,100},{0,100}},
            {{23,20},{23,44},{41,44},{47,40},{47,24},{42,20}}}};
        case 'N': return {74,{{
            {0,0},{22,0},{52,56},{52,0},{74,0},{74,100},{52,100},{22,44},{22,100},{0,100}}}};
        case 'T': return {66,{{
            {0,0},{66,0},{66,21},{45,21},{45,100},{21,100},{21,21},{0,21}}}};
        case ' ': return {29,{}};
        default: throw std::runtime_error("Missing logo letter");
    }
}

struct Type {
    static constexpr int width=1920, height=300, y0=474, samples=4;
    std::vector<float> coverage;
    Type():coverage(width*height){
        std::vector<Stroke> contours;
        float at=0;
        for(char c:std::string("DEAD CURRENT")){
            Letter g=letter(c);
            if(c=='T')at-=1;
            for(auto &path:g.path){
                for(auto &p:path)p.x+=at;
                contours.push_back(path);
            }
            at+=g.advance+9;
        }
        for(auto &path:contours)
            for(auto &p:path){
                p.x=(p.x-(at-9)*.5f+.139f*(50-p.y))*1.70f+width*.5f;
                p.y=(p.y-50)*1.84f+height*.5f;
            }
        std::vector<float> intersections;
        for(int row=0;row<height*samples;row++){
            float y=(row+.5f)/samples;
            intersections.clear();
            for(const auto &path:contours){
                Point a=path.back();
                for(auto b:path){
                    if((a.y<=y && y<b.y) || (b.y<=y && y<a.y))
                        intersections.push_back(a.x+(b.x-a.x)*(y-a.y)/(b.y-a.y));
                    a=b;
                }
            }
            std::sort(intersections.begin(),intersections.end());
            for(size_t i=1;i<intersections.size();i+=2){
                const int from=std::lround(samples*intersections[i-1]);
                const int to=std::lround(samples*intersections[i]);
                for(int x=std::max(0,from);x<std::min(to,width*samples);++x)
                    coverage[row/samples*width+x/samples]+=1.f/(samples*samples);
            }
        }
    }
    float operator()(int x,int y)const{
        y-=y0;
        if(unsigned(x)>=width || unsigned(y)>=height)return 0;
        return coverage[y*width+x];
    }
};
} // namespace film
