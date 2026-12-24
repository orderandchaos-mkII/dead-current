// Reproducible field checks. Timings use authority ticks and unmodified map geometry.
#include "dialogue.hpp"
#include <cstdio>
#include <chrono>
#include <cstdlib>
using namespace dc;
namespace {
auto bank=dialogue::readLibrary("assets/cast.dcv",true);
void stage(Game &g) {
    g.command(0,{Action::Deploy});
    g.cast=bank;
    g.events.clear(); g.effects.clear();
    for(int i=clients;i<actors;++i) {g.a[i]={};g.bots[i]={};}
    g.a[0].pos={0,70};
}
// Sample actual streets, yards and interiors. The same layout, approaches and
// seed are reused for each size of encounter. Neither side gets a target ID.
constexpr int team=3;
int street(Game &g,int seed,int size,bool rival) {
    const int runner=firstScav+(seed/2)%scavCount;
    g.selectDistrict(seed%2);
    stage(g);
    g.time=180;
    std::mt19937 gen(12347+seed);
    for(int pass=0;pass<2000;pass++) {
        const Vec centre=world(g.bits).rooms[(seed/8)%7];
        Vec from=centre+front(float(gen()%628)*.01f)*(4.f+(gen()%140)*.1f);
        Vec dir=front(float(gen()%628)*.01f), across={-dir.z,dir.x};
        Vec mark=from+dir*(9.f+(seed/7)%17);
        if(blocked(mark,g.bits,.56f))continue;
        bool ok=true;
        for(int j=0;j<team;j++) {
            Vec at=from+across*(j==0?0.f:j==1?-2.35f:2.35f)+dir*(j==1?-.68f:0.f);
            if(blocked(at,g.bits,.51f) || !clear(at,mark,g.bits)){ok=false;break;}
            auto &v=g.a[clients+j];
            auto &b=g.bots[clients+j];
            v.pos=at;v.faction=1;v.hp=65;v.look=uint8_t(((seed+j)%3)<<4);
            v.yaw=std::atan2(dir.x,-dir.z);
            b.post=0;b.sentry=j==0;b.home=b.goal=b.station=at;b.patrol=at;
            b.watchYaw=v.yaw;
            b.issued.frame=(seed+j)%2?Vesper:Lumen;
        }
        if(!ok)continue;
        if(rival) {
            g.a[0].hp=0;
            g.enterScav(runner-firstScav,mark);
            g.a[runner].yaw=std::atan2(-dir.x,dir.z);
        } else g.a[0].pos=mark;
        const int who=rival?runner:0;
        for(int j=0;j<team;j++) if(!g.sight(clients+j,who))ok=false;
        if(!ok)continue;
        for(int j=size;j<team;j++)g.a[clients+j].hp=0;
        g.rng.seed(seed);
        return who;
    }
    std::abort();
}
void patrol(int count) {
    // Hold a sightline for eight seconds. A non-lethal impact to each
    // guard at the two second mark tests reactions independently of aim.
    int exposed=0,still=0,stuck=0,shot=0,reacted=0,steps=0,hidden=0,returned=0;
    float distance=0,width=0;
    for(int seed=0;seed<count;seed++) {
        Game g(seed);
        street(g,seed,team,false);
        g.p[0].gear.worn[Head-Head]=Visor;
        array<int,team> frozen{},hide{};
        array<Vec,team> hurtAt{};
        array<bool,team> moved{},seenAgain{};
        float widest=0;
        for(int k=1;k<=480;k++){
            g.time++;
            for(int j=0;j<team;j++) {
                int id=clients+j;
                auto &v=g.a[id];
                auto &b=g.bots[id];
                const Vec old=v.pos;
                if(k==120) {
                    hurtAt[j]=v.pos;
                    g.damage(id,8,0,Zone::LeftArm);
                }
                g.a[0].hp=100;
                g.p[0].health={};
                g.p[0].gear.wornLoss={};
                g.think(id);
                const float travel=dist(old,v.pos);
                distance+=travel;
                if(k>=120 && k<=153 && dist(v.pos,hurtAt[j])>.4f)moved[j]=true;
                if(k<=30)continue;
                ++steps;
                const bool visible=g.sight(id,0);
                if(visible && b.target==0) {
                    ++exposed;
                    if(hide[j]>=12)seenAgain[j]=true;
                    if(travel<.001f) {
                        ++still;
                        if(++frozen[j]==90)++stuck;
                    }else frozen[j]=0;
                }else frozen[j]=0;
                if(!visible && b.seen>0) { ++hidden;++hide[j]; }
            }
            for(int i=0;i<team;i++)for(int j=0;j<i;j++)
                widest=std::max(widest,dist(g.a[clients+i].pos,g.a[clients+j].pos));
            for(const auto &e:g.events) if(e.kind==Sound::Pulse)++shot;
            g.events.clear();g.effects.clear();
        }
        width+=widest;
        for(int j=0;j<team;j++){reacted+=moved[j];returned+=seenAgain[j];}
    }
    float n=count*team;
    printf("%d posts / 8s, mean %.2fm, widest span %.2fm, %.2f shots per guard\n",count,distance/n,width/count,shot/n);
    printf("Visible still %.1f%%, %d spells >=1.5s, moving by .55s after hit %.1f%%, obscured %.1f%%, regained contact %.1f%%\n",
           100.f*still/std::max(1,exposed),stuck,100*reacted/n,100.f*hidden/steps,100*returned/n);
}
void skirmish(int size,int count) {
    int wins=0,lost=0,left=0,kills=0,shots=0,hits=0,attacks=0,seconds=0;
    array<int,scavCount> byKit{};
    for(int seed=0;seed<count;seed++) {
        Game g(seed);
        int id=street(g,seed,size,true);
        for(int k=1;k<=25*60;k++) {
            g.time++;
            ++seconds;
            int alive=0;
            for(int j=clients;j<clients+size;j++)g.think(j);
            float before=0,after=0;
            for(int j=clients;j<clients+size;j++)before+=g.a[j].hp;
            g.think(id);
            for(int j=clients;j<clients+size;j++){
                after+=g.a[j].hp;
                alive+=g.a[j].hp>0;
            }
            for(auto &e:g.events) if(e.kind==Sound::Pulse){
                if(e.who==id)++shots;else ++attacks;
            }
            hits+=after<before;
            g.events.clear();g.effects.clear();
            if(!alive || g.a[id].hp<=0 || k==25*60) {
                kills+=size-alive;
                if(!alive){++wins;++byKit[id-firstScav];}
                if(g.scavs[id-firstScav].escaped)++left;
                else if(g.a[id].hp<=0)++lost;
                break;
            }
        }
    }
    printf("Rival vs %d, %d fights / 25s, cleared %d (%.1f%%), died %d, escaped %d, unresolved %d, %.2f kills, %.2fs, %d/%d hits, %d replies, wins by loadout %d %d %d %d\n",
          size,count,wins,100.f*wins/count,lost,left,count-wins-lost-left,float(kills)/count,seconds*tick/count,
          hits,shots,attacks,byKit[0],byKit[1],byKit[2],byKit[3]);
}
void bench(float range,bool scoped) {
    const int id=clients;
    Game base;
    stage(base);
    auto &v=base.a[id];
    v.faction=1; v.hp=65;
    base.bots[id].issued.frame=Lumen;
    if (scoped) base.bots[id].issued.parts[0]=Prism;
    bool found=false;
    for(int z=74;z>=-75 && !found;z-=2) for(int x=-74;x<=74 && !found;x+=2)
    for (Vec dir: {Vec{1,0},Vec{0,-1},Vec{.8f,-.6f}}) {
        Vec from{float(x),float(z)},to=from+dir*range;
        if(std::abs(to.x)>75 || std::abs(to.z)>75 || !clear(from,to,base.bits))continue;
        bool ok=true;
        for(float i=0;i<=range;i+=.4f) {
            Vec p=from+dir*i;
            if(blocked(p,base.bits)) {ok=false;break;}
            for(auto b:spatial(base.bits).get(p).brush) if(inside(p,*b))ok=false;
        }
        if(!ok)continue;
        v.pos=from; v.yaw=std::atan2(dir.x,-dir.z);
        base.a[0].pos=to; base.bots[id].goal=base.bots[id].home=from;
        found=true;break;
    }
    if (!found) {
        if (!scoped)printf("No clear lane at %.0fm in the sampled grid.\n",range);
        return;
    }
    vector<int> first;
    int shots=0,hits=0;
    for(int trial=0;trial<80;++trial) {
        bool fired=false;
        auto g=base;
        g.rng.seed(trial);
        for(int j=1;j<=8*60;++j) {
            g.time=j;
            const float hp=g.a[0].hp;
            g.think(id);
            for(const auto &e:g.events) if(e.who==id && e.kind==Sound::Pulse) {
                if(!fired) {first.push_back(j);fired=true;}
                ++shots;
                hits+=hp>g.a[0].hp;
            }
            g.events.clear(); g.effects.clear();
            if (!g.live())break;
        }
    }
    // An eight-second trial with no response is censored, not a response
    // at time zero. Always show the denominator alongside the latency.
    std::sort(first.begin(),first.end());
    printf("%s %3.0fm (%g,%g)->(%g,%g)    %zu/80 fired",scoped?"Prism":"plain",range,v.pos.x,v.pos.z,
           base.a[0].pos.x,base.a[0].pos.z,first.size());
    if(!first.empty()) printf(", first p50/p90 %.2f/%.2f s",first[first.size()/2]*tick,first[first.size()*9/10]*tick);
    printf("    %d shots, %d connects (%.1f%%)\n",shots,hits,100.f*hits/std::max(1,shots));
}
// A stationary listener in a crowded post. Count the union of all audible
// intervals. The distance gate precedes room attenuation, so this is an upper bound.
void speech(bool noisy) {
    constexpr int duration=60*60;
    int total=0,on=0,overlap=0;
    for(int trial=0;trial<16;trial++) {
        Game g(trial);
        stage(g);
        for(int j=clients;j<clients+5;j++) {
            auto &v=g.a[j];
            v.pos={float(j-clients)-2,75}; v.hp=65; v.faction=1; v.look=uint8_t(j%3<<4);
            g.bots[j].post=1;
        }
        int end=0;
        for(int t=1;t<=duration;t++) {
            g.time=t;
            if(noisy && t%330==5)g.hear(g.a[0].pos,14,0,false,Game::Noise::Gear);
            for(int j=clients;j<clients+5;j++) {
                auto &b=g.bots[j];
                if(t>b.searchUntil){b.alert=false;b.response=Bot::Response::None;}
            }
            g.conversation();
            for(const auto &e:g.events)if(e.kind==Sound::Dialogue && dist(e.pos,g.a[0].pos)<dialogue::carry(e.tone)) {
                ++total;
                if(t<end) ++overlap;
                end=std::max(end,g.chatter[e.who].until);
            }
            g.events.clear();
            on+=t<end;
        }
    }
    printf("%s / 5 guards, 16 runs    %.1f lines/min    %.1f%% occupied    %d overlaps\n",
           noisy?"Noise every 5.5s":"Idle",total/16.f,100.f*on/(duration*16),overlap);
}
// A stable mix of short, long, axis-aligned, diagonal and cell-edge traces.
void curves() {
    struct Probe {Ray ray;PulseProfile profile;WorldState bits;};
    std::mt19937 gen(22);
    auto random=[&](){return float(gen()%5001)/5000;};
    Game g;
    g.command(0,{Action::Deploy});
    vector<Probe> probes;
    for(int j=0;j<36000;j++) {
        WorldState b{uint16_t(gen()),uint8_t(gen()&1)};
        Vec a={random()*170-85,random()*170-85};
        if(blocked(a,b)){j--;continue;}
        Vec next={random()*170-85,random()*170-85};
        if(j%8==0) next=a+front(6*random())*9;
        if(j%8==1) a.x=std::floor(a.x/8)*8;
        if(j%4==0) next.z=a.z;
        if(j%4==2) next.x=a.x;
        auto k=Kit{Item(Lumen+gen()%3)};
        if(gen()&1)k.choose(k.alternate());
        const auto h=elevation(a,b)+1.62f;
        probes.push_back({{a,next,h,h+6*random()-2},j%6?k.pulse():PulseProfile{},b});
    }
    using Clock=std::chrono::steady_clock;
    for(int pass=1;pass<=3;pass++) {
        double checksum=0;
        const auto begin=Clock::now();
        for(auto &p:probes) {
            const auto shot=g.sweep(0,p.ray,p.profile,p.bits);
            checksum+=shot.loss+shot.trail.to.x+shot.trail.to.z;
        }
        const auto elapsed=std::chrono::duration<double,std::micro>(Clock::now()-begin);
        printf("%zu traces, pass %d, %.3f us/trace, checksum %.8f\n",
               probes.size(),pass,elapsed.count()/probes.size(),checksum);
    }
}
// Both maps, all starts, alternating day/night. Report exposed starts
// instead of giving them invulnerability or moving an existing patrol.
void starts(int district,int count) {
    array<int,6> total{},hurt{},lost{};
    for (int run=0;run<count;run++) {
        const int seed=run==count-1 && count<=1986 ? 1986 : run;
        Game g(seed);
        g.cast=bank;
        g.night=run%2;
        g.selectDistrict(district);
        if (!g.command(0,{Action::Deploy})) std::abort();
        const int start=g.p[0].spawn;
        ++total.at(start);
        bool hit=false;
        for (int j=0;j<900 && g.live();j++) {
            g.step();
            if (!hit && g.a[0].hp<100) {
                ++hurt.at(start); hit=true;
                printf("District %d seed %d start %d first loss %.2f s\n",district,
                       seed,start,g.time*tick);
            }
            g.events.clear();
            g.effects.clear();
        }
        if (!g.live()) ++lost.at(start);
    }
    for (int i=0;i<int(total.size());i++)
        printf("District %d start %d injured %d/%d lost %d\n",district,i,hurt[i],total[i],lost[i]);
}
}
int main(int argc,char **argv) {
    if(argc==3 && (string(argv[1])=="--patrol" || string(argv[1])=="--fights")) {
        int count=std::atoi(argv[2]);
        if (count<1 || count>10000) return 2;
        if(string(argv[1])=="--patrol")patrol(count);
        else for(int n=1;n<=team;n++) skirmish(n,count);
        return 0;
    }
    if(argc==2 && string(argv[1])=="--curves") {
        curves();
        return 0;
    }
    if(argc==3 && string(argv[1])=="--spawns") {
        int count=std::atoi(argv[2]);
        if (count<1 || count>10000) return 2;
        for (int d=0;d<districtCount;d++) starts(d,count);
        return 0;
    }
    if(argc>1)bank=dialogue::readLibrary(argv[1],true);
    printf("Voice bank: %zu\n",bank?bank->entries.size():std::size(dialogue::takes));
    for (float m:{8,14,20,32,45,60,80,100,120})for (bool scope:{false,true})bench(m,scope);
    speech(false);speech(true);
}
