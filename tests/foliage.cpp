#include "audio.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
namespace leaf=dc::leafSound;
#define CHECK(test) do {if(!(test))throw std::runtime_error(std::to_string(__LINE__)+" " #test);}while(0)

namespace {
void tileBoundary() {
    // An isolated clump on the far side of the origin's eight-metre seam.
    array<uint32_t,128*128+1> start{};
    constexpr int tile=64+128*64;
    std::fill(start.begin()+tile+1,start.end(),1);
    const uint32_t root=(19<<16)|(6<<23)|(leaf::Stems<<28);
    const trial::Planting field{start.data(),&root};
    const Vec a{-.60f,-.11f},b{-.35f,-.11f};
    CHECK(leaf::sweep(field,a,a,0,.2f).level==0);
    CHECK(leaf::sweep(field,b,a,0,.2f).kind==leaf::Stems);
    CHECK(leaf::sweep(field,a,b,0,.2f).level>0);
    CHECK(leaf::sweep(field,a,b,2.8f,.2f).level==0);
    CHECK(leaf::sweep({},a,b,0,.2f).level==0);
}

array<Vec,leaf::Count> survey(int area) {
    const auto &tiles=trial::layout(area).planting;
    CHECK(tiles.starts && tiles.roots && !tiles.starts[0]);
    array<Vec,leaf::Count> examples{};
    array<int,leaf::Count> count{};
    for(int tile=0;tile<128*128;tile++) {
        CHECK(tiles.starts[tile]<=tiles.starts[tile+1]);
        for(auto j=tiles.starts[tile];j<tiles.starts[tile+1];++j) {
            const uint32_t word=tiles.roots[j];
            const auto kind=word>>28;
            CHECK(kind<leaf::Count);
            CHECK(((word>>16)&127)>0 && ((word>>16)&127)<=96);
            const Vec p{float(tile%128*8-512)+((word&255)+.5f)/32,
                        float(tile/128*8-512)+(((word>>8)&255)+.5f)/32};
            const auto lift=(int((word>>23)&31)-6)*.025f;
            auto hit=leaf::sweep(tiles,p,p,lift,.21f);
            CHECK(hit.level>0);
            ++count[kind];
            // A crawl has a broader contact patch. Pick a representative
            // where a neighbouring bush cannot dominate any of the gaits.
            if(lift==0 && hit.kind==kind && examples[kind].len()==0 &&
               leaf::sweep(tiles,p+Vec{0,.1f},p,0,.32f).kind==kind &&
               leaf::sweep(tiles,p+Vec{0,.1f},p,0,.21f).kind==kind)examples[kind]=p;
        }
    }
    std::cout<<mapSize::slug(area);
    for(int k=0;k<leaf::Count;++k) {
        std::cout<<" "<<count[k];
        CHECK(count[k]>0 && examples[k].len()>0);
    }
    std::cout<<" audible plants\n";
    return examples;
}

Event move(Game &g,int id,Vec p,int gait) {
    auto &a=g.a[id];
    a={};a.hp=100;a.pos=p;
    a.pose=gait==leaf::Crawl?2:gait==leaf::Sneak?1:0;
    a.speed=gait==leaf::Run?6.f:gait==leaf::Walk?3.f:1.f;
    auto before=a;
    before.pos.z+=a.speed*tick;
    const auto n=g.events.size();
    g.time+=30;
    g.brushPlants(id,before);
    CHECK(g.events.size()==n+1);
    Event e=g.events.back();
    CHECK(leaf::valid(e) && e.mass==gait && e.who==id);
    ++g.time;
    g.brushPlants(id,before);
    CHECK(g.events.size()==n+1);
    g.time+=32;
    g.brushPlants(id,a);
    CHECK(g.events.size()==n+1);
    a.jump=.48f;
    g.brushPlants(id,before);
    a.jump=0;
    a.deck=3.2f;
    g.brushPlants(id,before);
    a.deck=0;
    before.pos.x+=9;
    g.brushPlants(id,before);
    CHECK(g.events.size()==n+1);
    return e;
}

void throughVerge(int area) {
    // Exercise real movement and event collection on two surveyed strips.
    auto game=std::make_unique<Game>(125);
    auto &g=*game;
    CHECK(g.selectDistrict(area) && g.command(0,{Action::Deploy}));
    g.walking=true;
    const bool city=area==mapSize::highcross;
    auto &a=g.a[0];
    a.pos=city?Vec{24.989f,323.358f}:Vec{-143.999f,304.068f};
    a.yaw=city?3.43062f:5.49150f;
    a.pose=2;
    const auto start=a.pos;
    int contacts=0,previous=-100;
    for(int frame=0;frame<180;++frame) {
        g.events.clear();
        g.input[0]={a.yaw,0,0,int8_t(frame<130),0,0};
        g.step();
        for(const auto &e:g.events)if(e.kind==Sound::Foliage && e.who==0) {
            CHECK(leaf::valid(e) && e.mass==leaf::Crawl);
            CHECK(frame-previous>=13 && frame<140);
            ++contacts;
            previous=frame;
        }
    }
    CHECK(dist(a.pos,start)>2.f && contacts>=3);
}

void throughBush(int area) {
    auto game=std::make_unique<Game>(125);
    auto &g=*game;
    CHECK(g.selectDistrict(area) && g.command(0,{Action::Deploy}));
    g.walking=true;
    auto &a=g.a[0];
    // Use a clear diameter from the actual pack. Traverse it on foot so
    // collision, predicted movement, drag and audible contact agree.
    for(const auto &b:trial::layout(area).bushes)if(b.thicket()) {
        for(int k=0;k<6;++k) {
            a.yaw=k*pi/6;
            const Vec dir=front(a.yaw);
            bool open=true;
            for(int i=-10;i<=10;++i)open&=standingRoom(b+dir*(i*.2f),0,g.bits);
            if(!open)continue;
            a.pos=b-dir*1.8f;
            a.pose=1;
            CHECK(brushPace(a,g.bits,false)==1.f);
            int contacts=0;
            bool inside=false;
            for(int frame=0;frame<160;++frame) {
                g.events.clear();
                g.input[0]={a.yaw,0,0,1,0,0};
                g.step();
                if(dist(a.pos,b)<.2f) {
                    CHECK(brushPace(a,g.bits,false)<.93f && a.pose==1);
                    inside=true;
                }
                for(const auto &e:g.events)if(e.kind==Sound::Foliage && !e.who && e.tone==leaf::Brush) {
                    CHECK(leaf::valid(e) && e.mass==leaf::Sneak);
                    if(dist(a.pos,b)<b.w*.5f)++contacts;
                }
                if(dist(a.pos,b+dir*1.8f)<.06f) {
                    CHECK(inside && contacts>0 && brushPace(a,g.bits,false)==1.f);
                    return;
                }
            }
            CHECK(false);
        }
    }
    CHECK(false);
}

void heardThroughBush(int area) {
    // The 12 m thicket views in the rendering survey have a clear
    // acoustic path. There are no footsteps or visual updates here.
    const bool city=area==mapSize::highcross;
    const Vec centre=city?Vec{37.230f,324.474f}:Vec{-185.662f,239.233f};
    const Vec dir=front(city?1.850329f:.105f);
    constexpr int guard=clients+hollowCount;
    auto game=std::make_unique<Game>(125);
    auto &g=*game;
    CHECK(g.selectDistrict(area));
    g.walking=false;
    for(int source:{0,firstScav,guard+1}) {
        for(auto &v:g.a)v.hp=0;
        auto &ear=g.a[guard];
        ear={};ear.hp=100;ear.faction=1;ear.pos=centre-dir*12.f;
        auto &bot=g.bots[guard];
        bot={};
        auto &v=g.a[source];
        v={};v.hp=100;v.pos=centre;
        v.faction=source==0?0:source==firstScav?scavFaction:1;
        g.leafContact[source]={};
        auto stroke=[&](int pose,float speed) {
            v.pose=pose;v.speed=speed;
            auto before=v;
            before.pos=centre-dir*(speed*tick);
            g.events.clear();
            g.time+=90;
            g.brushPlants(source,before);
            CHECK(g.events.size()==1 && g.events[0].kind==Sound::Foliage);
            CHECK(g.events[0].tone==leaf::Brush);
            return leaf::reach(g.events[0]);
        };
        CHECK(stroke(1,1.f)<12.f && !bot.alert);
        CHECK(stroke(0,6.f)>12.f);
        CHECK(bot.alert==(source!=guard+1));
        if(bot.alert) {
            CHECK(bot.target==-1 && bot.investigating() && bot.heard==g.time);
            CHECK(dist(bot.goal,centre)<1.1f);
        }
    }
}

void exercise(int area,Mixer &m) {
    throughVerge(area);
    throughBush(area);
    heardThroughBush(area);
    auto stems=survey(area);
    auto owner=std::make_unique<Game>(125);
    Game &g=*owner;
    g.bits.district=uint8_t(area);
    g.walking=true;
    const auto rng=g.rng;
    auto &ear=g.a[0];
    m.ambience(ear,g.p[0],0,0,g.bits);
    for(int kind=0;kind<leaf::Count;++kind) {
        array<int,leaf::takes> got{};
        array<float,leaf::Gaits> volumes{},rates{};
        for(int gait=0;gait<leaf::Gaits;++gait) {
            auto e=move(g,0,stems[kind],gait);
            CHECK(e.tone==kind);
            CHECK(relaySound(e,e.pos+Vec{leaf::reach(e)-.1f,0}));
            CHECK(!relaySound(e,e.pos+Vec{leaf::reach(e)+.1f,0}));
            ++got[e.take];
            volumes[gait]=e.volume;
            m.voices={};
            m.sound(e,ear,0,g.bits,g.time);
            const auto &v=m.voices.front();
            CHECK(v.data==&m.leaves[kind*4+e.take] && !v.stepCutoff);
            rates[gait]=v.rate;
            vector<float> pcm(2*16000);
            m.mix(pcm.data(),16000);
            double energy=0;
            for(float x:pcm){CHECK(std::isfinite(x));energy+=x*x;}
            CHECK(energy>.0001);
        }
        CHECK(volumes[leaf::Sneak]<volumes[leaf::Walk] && volumes[leaf::Walk]<volumes[leaf::Run]);
        CHECK(rates[leaf::Crawl]<rates[leaf::Sneak] && rates[leaf::Walk]<rates[leaf::Run]);
        for(int n:got)CHECK(n==1);
    }
    CHECK(g.rng==rng && g.variations[0][0]==0);
    // Same contacts for an AI raider and a militiaman. Turn away after
    // arrival and keep the sound pinned to the original plant.
    for(int id:{firstScav,clients+hollowCount}) {
        auto e=move(g,id,stems[leaf::Brush],leaf::Run);
        ear.pos=e.pos-Vec{.65f,0};
        ear.yaw=0;
        m.voices={};
        m.sound(e,ear,0,g.bits);
        auto &v=m.voices.front();
        CHECK(v.data && v.stepCutoff && v.r>v.l);
        ear.yaw=pi;
        m.ambience(ear,g.p[0],g.time+2,0,g.bits);
        CHECK(v.toL>v.toR);
        e.take=4;
        CHECK(!leaf::valid(e) && !relaySound(e,ear.pos));
        m.voices={};
        m.sound(e,ear,0,g.bits);
        CHECK(!m.voices.front().data);
    }
}
}

int main(int argc,char **argv)try {
    CHECK(argc==2);
    tileBoundary();
    auto mixer=std::make_unique<Mixer>(argv[1],false);
    for(auto &clip:mixer->leaves) {
        CHECK(clip.size()>=4800 && clip.size()<=48000);
        CHECK(clip.front()==0 && clip.back()==0);
        CHECK(*std::max_element(clip.begin(),clip.end())>.09f);
        CHECK(std::count(mixer->leaves.begin(),mixer->leaves.end(),clip)==1);
    }
    mixer->environment=0;
    exercise(mapSize::highcross,*mixer);
    exercise(mapSize::blackpine,*mixer);
} catch(const std::exception &e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
