#pragma once
#include "game.hpp"
#include <deque>

// An independent walk over the exported collider slices. This uses the
// same foot support as the character controller, including oblique walls,
// instead of trusting the Studio furniture plan or a straight-line radius.
namespace dc::upperRoute {
struct Route {
    const trial::Stair *stair=nullptr;
    std::vector<Vec> stops;
    int level;
};

inline Route path(const Site &site,WorldState bits,float clearance) {
    const float y=site.standY();
    auto onSlab=[&](Vec pos) {
        for(auto *s:spatial(bits).get(pos).stairs)if(s->onTread(pos))return false;
        Actor a{};
        a.hp=maxHealth;
        a.pos=pos;
        a.deck=y-elevation(pos,bits);
        Vec step{.002f,0};
        walkPlayer(a,step,bits);
        if(a.pos.x-pos.x<=.001f || std::abs(a.floor(bits)-y)>.01f)return false;
        // Swing wide at turns. Movement enters the next segment a few
        // centimetres before the exact waypoint, especially with a limp.
        for(auto *b:spatial(bits).get(pos).solid) {
            if(!b->deck() && !b->stair() && inside(pos,*b,clearance)){
                float bottom=elevation(*b,bits)+b->y;
                if(bottom+b->h>y+.02f && bottom<y+1.88f)return false;
            }
        }
        return true;
    };
    if(!onSlab(site))return {};
    auto line=[&](Vec a, Vec b) {
        int n=std::max(1,int(std::ceil(dist(a,b)/.091f)));
        for(int i=1;i<=n;++i)
            if(!onSlab(a+(b-a)*(float(i)/n)))return false;
        return true;
    };
    for(const auto &stair:trial::layout(bits.district).stairs) {
        const Vec start=stair.arrival();
        if(site.level>=stair.levels || std::abs(stair.height(site.level)-y)>.01f ||
            dist(start,site)>40 || !onSlab(start))continue;
        if(line(start,site))return {&stair,{start,site},site.level};
        constexpr int radius=210,width=2*radius+1,root=width*radius+radius;
        auto point=[&](int cell){
            return start+stair.side()*((cell%width-radius)*.20f)+stair.axis*((cell/width-radius)*.20f);
        };
        std::vector<int> from(width*width,-1);
        std::deque<int> queue{root};
        from[root]=root;
        while(!queue.empty()) {
            const int at=queue.front();
            queue.pop_front();
            const Vec here=point(at);
            if(dist(here,site)<.54f && line(here,site)) {
                std::vector<Vec> reverse{site};
                for(int v=at;v!=root;v=from[v])reverse.push_back(point(v));
                Route result{&stair,{start},site.level};
                // Walk the longest visible segment at a time, including
                // diagonal cuts, then retrace it to the stair.
                int cursor=int(reverse.size())-1;
                while(cursor>=0) {
                    int next=0;
                    while(next<cursor && !line(result.stops.back(),reverse[next]))++next;
                    result.stops.push_back(reverse[next]);
                    cursor=next-1;
                }
                return result;
            }
            for(int next:{at+1,at-1,at+width,at-width}){
                if(next<0 || next>=int(from.size()) || from[next]>=0 ||
                    std::abs(at%width-next%width)>1)continue;
                auto q=point(next);
                if(!onSlab(q)){from[next]=next;continue;}
                if(!line(here,q))continue;
                from[next]=at;
                queue.push_back(next);
            }
        }
    }
    return {};
}
inline Route find(const Site &site,WorldState bits) {
    // Prefer room to round a turn at walking speed.
    for(float r:{.51f,.455f,.405f}) {
        Route q=path(site,bits,r);
        if(q.stair)return q;
    }
    return {};
}
} // namespace dc::upperRoute
