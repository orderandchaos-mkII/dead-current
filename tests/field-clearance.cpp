// Cover the whole floor, including areas with no rewards. Walk a widest-path
// tree from an open threshold or stair landing using exported collision. The
// grid follows the local room axes even when game solids are cut diagonally.
#include "navigation.hpp"
#include <cstdio>
#include <queue>
#include <string_view>
using namespace dc;
namespace {
constexpr int samples=20;
constexpr float step=3.f/samples;
constexpr float player=.36f;
constexpr float target=.45f;
struct Stats {
    int buildings=0, floors=0, bays=0, failures=0, tight=0, generous=0;
    float narrowest=100;
    void fail(const char *what,int id,int level,Vec p) {
        ++failures;
        if(failures<65)std::fprintf(stderr,"%s #%d L%d at %.3f %.3f\n",what,id,level+1,p.x,p.z);
    }
};
struct Node {
    Vec at;
    float room=0, reach=0;
    bool settled=false;
};
struct WalkGrid {
    const trial::Interior &h;
    WorldState state;
    const trial::Stair *stair;
    int level;
    int rows=int(h.finishes.size()/h.columns);
    int width=int(h.columns)*samples;
    int depth=rows*samples;
    float y=level?stair->height(level):0.f;
    Vec east{h.s,-h.c},south{h.c,h.s};
    vector<Node> grid=vector<Node>(width*depth);
    Vec point(float i,float j) const {
        return h.centre+east*((i+.5f-width*.5f)*step)+south*((j+.5f-depth*.5f)*step);
    }
    // The collision solver uses a world-aligned square. Measure distance to
    // the same faces, leaving the controller to check stairs, gates and decks.
    float space(Vec at) const {
        float available=1.5f;
        for(auto *b:spatial(state).get(at).solid) {
            if(!level) {
                if(!b->stopsWalk())continue;
            }else{
                if(b->deck() || b->stair())continue;
                float base=elevation(*b,state)+b->y;
                if(base+b->h<=y+.02f || base>=y+1.88f)continue;
            }
            float room=std::max(std::abs(at.x-b->x)-b->w*.5f,std::abs(at.z-b->z)-b->d*.5f);
            if(room<player)return 0;
            available=std::min(available,room);
        }
        return available;
    }
    bool walk(Vec from,Vec to) const {
        Actor a{};
        a.hp=maxHealth;
        a.pos=from;
        if(level)a.deck=y-elevation(a.pos,state);
        const int n=std::max(1,int(std::ceil(dist(from,to)/.073f)));
        const Vec delta=(to-from)*(1.f/n);
        for(int i=0;i<n;++i) {
            auto move=delta;
            walkPlayer(a,move,state);
            if(dist(a.pos,from+delta*float(i+1))>.001f ||
                (level && std::abs(a.floor(state)-y)>.01f) || (!level && a.deck>.01f))return false;
        }
        return true;
    }
    bool occupied(int i,int j) const {
        const int cell=j*int(h.columns)+i;
        return (level?h.upper[(level-1)*h.finishes.size()+cell]:h.finishes[cell])!=0;
    }
    // A field note for each entrance, including wide openings where an
    // overhead beam or a counter matters more than the width of the door.
    void reportDoors() const {
        const auto &openings=trial::layout(state.district).thresholds;
        constexpr const char *forms[]={"Rasp","Venin","Halo","Canker"};
        static_assert(std::size(forms)==std::size(nav::hollowBodies));
        for(int j=h.first;j<h.first+h.doors;++j) {
            const auto &d=openings[j];
            const auto from=d.at+d.out*1.36f,to=d.at-d.out*1.36f;
            std::printf("D %.4f %.4f %.3f %d %d",d.at.x,d.at.z,d.width,d.gate,
                        int(nav::walkable(from,to,state,player)));
            auto pass=[&](const char *name,nav::Hull body) {
                if(nav::horrorWalk(from,to,state,body))std::printf("\t%s",name);
            };
            for(int i=0;i<=Canker;++i)pass(forms[i],nav::hollowBodies[i]);
            for(int i=0;i<visitorCount;++i)pass(species[i].name,nav::visitorBodies[i]);
            pass("Choir",nav::choirBody);
            pass("Undertide",nav::tideBody);
            std::putchar('\n');
        }
    }
    // Optional offline floor-guide overlay. Export runs of actual reachable
    // player centres, excluding the adjacent stair flight. World coordinates
    // identify the building independently of generator or atlas ordering.
    void report(Vec start) const {
        Vec v=start-h.centre;
        std::printf("F %d %.4f %.4f %d %d %d %.3f %.3f\n",int(state.district),h.centre.x,h.centre.z,
            level,width,depth,v.x*east.x+v.z*east.z+width*.5f*step,v.x*south.x+v.z*south.z+depth*.5f*step);
        if(!level)reportDoors();
        for(int j=0;j<depth;++j) {
            bool on=false, first=true;
            for(int i=0;i<=width;++i){
                bool open=i<width && grid[j*width+i].reach>=player;
                if(open==on)continue;
                if(first)std::printf("R %d",j);
                std::printf(" %d",i);
                on=open;
                first=false;
            }
            if(!first)std::putchar('\n');
        }
    }
    void test(Stats &stats,int id,bool overlay) {
        const auto &door=trial::layout(state.district).thresholds[h.first];
        Vec start=level?stair->arrival():door.at-door.out*.86f;
        ++stats.floors;
        const auto &sites=trial::layout(state.district).sites;
        if(std::none_of(sites.begin(),sites.end(),[&](const Site &site){
            return int(site.level)==level && h.contains(site);
        })) stats.fail("Floor without supplies",id,level,h.centre);
        using Entry=std::pair<float,int>;
        std::priority_queue<Entry> todo;
        const float seed=space(start);
        for(int j=0;j<depth;++j) for(int i=0;i<width;++i) {
            if(!occupied(i/samples,j/samples))continue;
            int k=j*width+i;
            auto &q=grid[k];
            q.at=point(i,j);
            if(stair && stair->inOpening(q.at))continue;
            q.room=space(q.at);
            if(q.room<player || dist(q.at,start)>.302f || !walk(start,q.at))continue;
            q.reach=std::min(seed,q.room);
            if(q.reach>=player)todo.emplace(q.reach,k);
        }
        if(todo.empty()){stats.fail("No entrance",id,level,start);return;}
        while(!todo.empty()){
            const int k=todo.top().second;
            todo.pop();
            auto &p=grid[k];
            if(p.settled)continue;
            p.settled=true;
            for(int dir:{-1,1,-width,width}) {
                int t=k+dir;
                if(t<0 || t>=int(grid.size()) || (std::abs(dir)==1 && k/width!=t/width))continue;
                auto &q=grid[t];
                float next=std::min(p.reach,q.room);
                if(q.settled || next<=q.reach || !walk(p.at,q.at))continue;
                q.reach=next;
                todo.emplace(next,t);
            }
        }
        if(overlay)report(start);
        for(int j=0;j<rows;++j) for(int i=0;i<int(h.columns);++i){
            if(!occupied(i,j))continue;
            Vec c=point((i+.5f)*samples-.5f,(j+.5f)*samples-.5f);
            if(stair && stair->inOpening(c,.01f))continue; // separate stair test
            ++stats.bays;
            int area=0;
            float radius=0;
            for(int z=3;z<samples-3;++z)for(int x=3;x<samples-3;++x) {
                auto &q=grid[(j*samples+z)*width+i*samples+x];
                if(q.reach>=player)++area;
                radius=std::max(radius,q.reach);
            }
            if(overlay)std::printf("B %d %d %.4f\n",i,j,radius*2);
            if(radius>=.55f)++stats.generous;
            stats.narrowest=std::min(stats.narrowest,radius);
            if(radius<player || area<6)stats.fail("No walking space",id,level,c);
            else if(radius<target) {
                ++stats.tight;
                if(stats.tight<=60)std::fprintf(stderr,"Tight #%d L%d at %.3f %.3f r%.3f (%d)\n",id,level+1,c.x,c.z,radius,area);
            }
        }
        // The open landing is the link between this sweep and field-stairs.
        if(stair && level+1<stair->levels) {
            Vec landing=stair->departure();
            bool seen=false;
            for(auto &q:grid) if(q.reach>=player && dist(q.at,landing)<.26f && walk(q.at,landing)){seen=true;break;}
            if(!seen)stats.fail("Stranded landing",id,level,landing);
        }
    }
};
}
int main(int argc,char **argv){
    const bool overlay=argc==2 && std::string_view(argv[1])=="--walks";
    if(argc>1 && !overlay)return 2;
    int failures=0;
    for(int area:dc::mapSize::rotation){
        WorldState state(0x3fff,area);
        state.liftTravel=44;
        const auto &m=trial::layout(area);
        Stats stats;
        std::fprintf(stderr,"District %d\n",area);
        for(const auto &h:m.interiors){
            int id=++stats.buildings;
            if(!h.columns || h.finishes.empty() || h.doors<2) {stats.fail("Incomplete plan",id,0,h.centre);continue;}
            const trial::Stair *stairs=nullptr;
            for(const auto &s:m.stairs)if(h.contains(s.at))stairs=&s;
            const int levels=1+int(h.upper.size()/h.finishes.size());
            if(levels>1 && (!stairs || stairs->levels!=levels)){stats.fail("Missing stairs",id,0,h.centre);continue;}
            for(int level=0;level<levels;++level) WalkGrid{h,state,stairs,level}.test(stats,id,overlay);
        }
        std::fprintf(overlay ? stderr : stdout,"%d lots / %d floors / %d bays / %d wide / %d tight / %.3fm min width / %d failures\n",
            stats.buildings,stats.floors,stats.bays,stats.generous,stats.tight,stats.narrowest*2,stats.failures);
        failures+=stats.failures+stats.tight;
    }
    return failures>0;
}
