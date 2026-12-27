#include "atmosphere/bank.hpp"
#include "atmosphere/litter.hpp"
#include "atmosphere/vapour.hpp"
#include "atmosphere/visor.hpp"
#include "audio.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
using namespace dc::atmosphere;
#define CHECK(x) do { if(!(x)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" " #x); } while(false)

namespace {
constexpr Vec lane{-40.23f,356.21f}, parcel{-110.64f,-8};
constexpr WorldState pine{0,4,24},city{0,3,62};

void tornPrints(){
    Stream ink;
    for(unsigned n=1;n<=256;n++){
        auto cut=Scraps::section(Scraps::Flyer,n,n);
        auto scrap=Scraps::section(Scraps::Flyer,n+200,n);
        CHECK(cut.source>0 && cut.source<=24 && cut.source==scrap.source);
        CHECK(cut.layer>=36 && cut.layer<40);
        CHECK(cut.lower.x!=scrap.lower.x || cut.lower.z!=scrap.lower.z);
        ink.solids.clear();
        Scraps::scrap(ink,Scraps::Flyer,n,n,{},0,0,1);
        CHECK(ink.solids.size()>60 && ink.solids.size()%3==0);
        for(const auto &v:ink.solids){
            CHECK(std::abs(v.p.z)<.106f && std::abs(v.p.x)<.072f);
            CHECK(v.material==153 && v.paint.z==cut.code());
            CHECK(v.c.x>=0 && v.c.x<=1 && v.c.y>=0 && v.c.y<=1);
            CHECK(v.n.y>0 && std::isfinite(v.p.y));
        }
        Stream flipped;
        Scraps::scrap(flipped,Scraps::Flyer,n,n,{},n*.5f,.29f,1);
        CHECK(flipped.solids.size()==ink.solids.size());
        for(unsigned i=0;i<ink.solids.size();i++){
            auto &a=ink.solids[i],&b=flipped.solids[i];
            auto square=[](V3 p){return p.x*p.x+p.y*p.y+p.z*p.z;};
            CHECK(std::abs(square(a.p)-square(b.p))<.000001f);
            CHECK(a.c.x==b.c.x && a.c.y==b.c.y);
        }
    }
}

void streets(){
    for(Vec p:{parcel,Vec{-56.15f,389.15f},lane,Vec{-89.82f,4.78f}}){
        auto bits=p.x==parcel.x?city:pine;
        Scatter pool;
        pool.locate(p,bits,384);
        auto before=pool.pieces;
        pool.locate(p+Vec{1,0},bits,384);
        pool.locate(p,bits,384);
        int leaves=0,live=0,moving=0;
        for(int i=0;i<pool.budget;i++){
            auto &s=pool.pieces[i];
            CHECK(s.seed==before[i].seed && s.bed==before[i].bed && s.live==before[i].live);
            if(!s.live)continue;
            auto &second=pool.neighbours[i];
            if(second.live){
                CHECK(!(s.bed&2u) && second.sheet==s.seed);
                CHECK(second.seed==s.neighbour(1) && dist(second.at,s.around(second.seed))==0);
            }
            ++live;
            if(s.organic())++leaves;
            CHECK(Scatter::legal(s.at,bits));
            for(int j=0;s.bed>>j;j++)
                if(s.bed&(1u<<j))CHECK(Scatter::legal(s.around(s.neighbour(j)),bits,.052f));
            LitterPool::disturb(s,{1,0},.04f,0,bits,tick,0);
            CHECK(!s.h && !s.vel.len() && dist(s.at,s.origin)==0);
            LitterPool::disturb(s,{1,0},1,0,bits,0,.2f);
            CHECK(!s.vy && !s.h && !s.vel.len());
            bool travels=false;
            for(int j=0;j<300;j++){
                const auto previous=s;
                LitterPool::disturb(s,{1,0},j<60?.96f:.03f,0,bits,tick,j*tick);
                travels|=s.h>.02f;
                CHECK(s.h>=0 && dist(previous.at,s.at)<.08f);
                CHECK(Scatter::legal(s.at,bits,.095f));
                if(previous.h>.1f && s.h>.1f){
                    CHECK(s.flip!=previous.flip);
                    if(previous.vel.len()>.6f)CHECK(s.vel.len()>.01f);
                }
            }
            if(travels)++moving;
            CHECK(s.h==0 && s.vel.len()==0);
        }
        CHECK(live>=60 && moving>0 && moving<live);
        if(p.z>380)CHECK(leaves>live/2);
    }
}

void windTail(){
    // Put a leaf and a ticket just inside the old travel limit, already
    // aloft. Cut the wind completely as they cross it in open ground.
    Scatter::Piece leaf;
    leaf.at=lane;leaf.origin=lane-Vec{3.35f,0};leaf.vel={2.7f,0};
    leaf.seed=1066143703;leaf.y=elevation(lane,pine);
    leaf.h=1.4f;leaf.vy=.8f;leaf.weight=.17f;leaf.live=true;
    auto ticket=leaf;
    ticket.kind=Scatter::Ticket;ticket.weight=.52f;
    auto coarse=leaf;
    int leafDown=0,ticketDown=0;
    float skid=0,bank=0;
    for(int frame=1;frame<=180;frame++){
        const float t=frame*tick;
        LitterPool::disturb(leaf,{1,0},0,0,pine,tick,t);
        LitterPool::disturb(ticket,{1,0},0,1,pine,tick,t);
        CHECK(!leaf.stuck && !ticket.stuck);
        if(frame==1){
            CHECK(dist(leaf.at,leaf.origin)>3.36f && leaf.vel.x>2.5f);
            CHECK(leaf.h>1.4f && leaf.vy>0 && leaf.flip!=0);
        }
        if(frame==30)CHECK(leaf.h>.6f && leaf.at.x>lane.x+.85f);
        if(!ticketDown && !ticket.h)ticketDown=frame;
        if(!leafDown && !leaf.h){leafDown=frame;skid=leaf.at.x;}
        if(leaf.h>0)bank=std::max(bank,std::abs(leaf.at.z-lane.z));
        if(frame%6==0){
            LitterPool::disturb(coarse,{1,0},0,0,pine,.1f,t);
            CHECK(dist(coarse.at,leaf.at)<.002f && std::abs(coarse.h-leaf.h)<.002f);
        }
    }
    CHECK(ticketDown>0 && leafDown>ticketDown+12);
    CHECK(bank>.04f && !leaf.h && !leaf.vel.len());
    CHECK(skid>lane.x && leaf.at.x>skid+.01f);
    CHECK(Scatter::sourceFade(12.5f)==1 && Scatter::sourceFade(15)==0);
}

void visor(){
    auto lens=std::make_unique<Lens>();
    for(int i=0;i<100;i++)lens->draw(false,true,1,1.f/30);
    CHECK(!lens->wet);
    for(int i=0;i<100;i++)lens->draw(true,false,1,1.f/30);
    CHECK(!lens->wet);
    for(int i=0;i<100;i++)lens->draw(true,true,1,1.f/30);
    CHECK(lens->wet);
    lens->draw(true,false,1,.033f);
    CHECK(lens->wet); // shelter doesn't magically dry the glass
    lens->draw(false,true,1,tick);
    CHECK(!lens->wet);

    // A head turn can bend a rivulet. It cannot drag a tiny pinned drop
    // sideways. Two touching drops can pool and then release under gravity.
    lens->hit(81,207,1.1f);
    lens->hit(654,345,2.14f);
    lens->hit(655,346,1.96f);
    auto &still=lens->drops[0],&runner=lens->drops[1];
    runner.wait=tick*2;
    runner.pin=2.32f;
    lens->step(false,0,tick,1);
    CHECK(runner.y==345 && runner.speed==0);
    lens->step(false,0,tick,1);
    CHECK(runner.r>2.8f && !lens->drops[2].active());
    for(int i=0;i<60;i++)lens->step(false,0,tick,1);
    CHECK(still.x==81 && still.y==207 && still.active());
    CHECK(runner.y<328 && runner.speed>1);
    CHECK(lens->trace>10 && lens->trace<2*(346-runner.y));
    const auto &trail=lens->trails[lens->trace-1];
    CHECK(trail.life>0 && trail.w<runner.r && trail.y>runner.y);

    // Match the worst legal frame step against one upload per tick.
    // Protect the sightline at impact and bound the glass coverage in
    // sustained rain. The film shader fades runners crossing the centre.
    lens->clear();
    auto slow=std::make_unique<Lens>();
    slow->seed=lens->seed=1851;
    for(int i=0;i<150;i++){
        slow->draw(true,true,1,.1f,-.5f);
        for(int j=0;j<6;j++){
            lens->draw(true,true,1,tick,-.5f);
            if(i>=5)CHECK(lens->wet);
        }
    }
    CHECK(slow->trace==lens->trace && slow->cursor==lens->cursor);
    CHECK(slow->film==lens->film);
    size_t covered=0;
    for(auto pixel:lens->film)covered+=pixel>4;
    CHECK(covered>1000 && covered<lens->film.size()/40);
    for(const auto &d:lens->drops)if(d.active()){
        CHECK(d.r<=3.54f);
        if(d.age<=tick){
            const float dx=d.x/Lens::w-.5f,dy=d.y/Lens::h-.5f;
            CHECK(dx*dx+dy*dy>.012f);
        }
    }
    // Two identical wet visors. One walks under cover in the storm,
    // the other stays outdoors as the rain stops. Both keep the same
    // water, and the smaller beads disappear before the last one dries.
    const auto arrivals=lens->cursor;
    for(int i=0;i<440;i++){
        lens->draw(true,false,1,.1f);
        slow->draw(true,true,0,.1f);
        CHECK(lens->cursor==arrivals && slow->cursor==arrivals);
        CHECK(lens->wet==slow->wet && lens->film==slow->film);
        if(i==49){
            size_t remaining=0;
            for(auto pixel:lens->film)remaining+=pixel>4;
            CHECK(remaining>0 && remaining<covered);
        }
    }
    CHECK(!lens->wet && !slow->wet);
}

void streetWind(){
    // With the same route the front should appear downwind one
    // second later. In clear air the background breeze is below .2.
    storm::Cell dry{storm::Sky::Clear,storm::Sky::Clear,412,647,0,60*600,0};
    int quiet=0,dust=0,strong=0;
    for(int i=0;i<60*480;i+=4){
        auto w=storm::sample(dry,i,lane);
        quiet+=w.gust<.2f;
        dust+=w.gust>.42f;
        if(w.gust>.77f) {
            strong++;
            auto there=storm::sample(dry,i+60,lane+w.wind*14);
            CHECK(std::abs(w.gust-there.gust)<.0001f);
        }
    }
    CHECK(quiet>4800 && dust>250 && strong>2);
}

void bank(){
    auto b=std::make_unique<Bank>();
    b->locate(lane,pine);
    constexpr int x=Bank::side/2,z=Bank::side/2;
    const auto p=b->centre(x,z);
    auto read=[&](int col){return b->grid[Bank::index(col,z)];};
    CHECK(read(x).exposed);
    b->stamp(p,.77f,.7f,read(x).y);
    CHECK(read(x).density<-.75f);
    float centre=read(x).density;
    b->locate(lane+Vec{1,0},pine);
    CHECK(read(x-4).density==centre);
    for(int i=0;i<120;i++)b->advect({},1.f/30);
    CHECK(std::abs(read(x-4).density)<.03f);
    b->locate({-85.5f,19},pine);
    CHECK(!read(x).exposed);
    b->stamp(b->centre(x,z),.77f,.8f,read(x).y);
    CHECK(!read(x).density && !read(x).lift);
}

void thresholds(){
    auto field=std::make_unique<Bank>();
    // Dispatch has a three-metre overhang and a pair of sliding leaves.
    WorldState bits=pine;
    const auto &map=acoustic::plan(bits);
    const auto &door=map.portals[32];
    CHECK(door.gate==0);
    auto at=[&](float metres,float side=0.f){
        return door.at-door.outward*metres+Vec{-door.outward.z,door.outward.x}*side;
    };
    auto air=[&](float metres,float side=0.f){
        Vec offset=(at(metres,side)-field->lower)*(1.f/Bank::cell);
        return field->grid[Bank::index(int(offset.x),int(offset.z))].exposed;
    };
    int frame=0;
    auto flow=[&](float force,int count){
        for(int i=0;i<count;i++){
            field->locate(door.at,bits);
            field->feed(door.outward*(-force),frame++/30.f,1.f/30);
            CHECK(air(2.85f)==0 && air(-1.25f)==1);
            CHECK(air(.25f,1.5f)==0); // pier between the two bays
        }
    };
    CHECK(sheltered(at(-1.25f),bits) && acoustic::roomAt(at(-1.25f),bits)<0);
    flow(1,30);
    CHECK(air(.25f)==0 && air(.25f,3.f)>.4f); // neighbouring bay stays open
    bits.reverse(door.gate);
    bits.position(door.gate,17);
    flow(1,6);
    CHECK(air(.125f)>.02f && air(.125f,.78f)==0 && air(.8f)==0);
    bits.position(door.gate,0);
    flow(1,60);
    float inside=air(1.25f);
    CHECK(inside>.11f && air(.25f)>inside);
    field->locate(door.at+Vec{1,0},bits);
    CHECK(air(1.25f)==inside);
    flow(-1,75);
    CHECK(air(1.25f)<.01f);
    flow(1,60);
    bits.doors=0;
    float left=air(.36f);
    flow(1,4);
    CHECK(air(.36f)>0 && air(.36f)<left);
    flow(1,84);
    CHECK(air(.36f)==0);
}

void weapons(){
    Kit::Sockets sockets{};
    const float bare=Plume::mouth(Shrike,sockets);
    CHECK(bare>1.38f && Plume::mouth(Vesper,sockets)>1.2f);
    sockets[2]=Hush;
    CHECK(Plume::mouth(Shrike,sockets)>bare);
    Plume fumes;
    for(unsigned i=0;i<90;i++){
        fumes.start(Plume::Wisp,true,0,{},{0,0,-1},{1,0,0},{},1,bare,0,i);
        fumes.start(Plume::Jet,false,3,{},{0,0,1},{1,0,0},{},1,bare,0,i);
    }
    for(unsigned i=0;i<fumes.sheets.size();++i){
        const auto &s=fumes.sheets[i];
        CHECK(s.owner==(i<16?0:3) && s.life>0 && s.life<.8f);
        CHECK(s.born==1 && s.opacity>0 && s.feeding==(i<16));
    }
}

void tin(const string &assets){
    auto mixer=std::make_unique<Mixer>(assets,false);
    CHECK(mixer->tinClink.size()==9120 && mixer->tinRoll.size()==71520);
    CHECK(mixer->tinRoll.front()==0 && mixer->tinRoll.back()==0);
    Actor ear{};
    ear.pos=lane;
    CanSound can{};
    can.can=lane+Vec{.91f,0};
    can.rollSpeed=1.4f;
    can.impact=.83f;
    mixer->debris(ear,pine,can);
    auto &spin=mixer->local[Mixer::canLoop],&strike=mixer->local[Mixer::canHit];
    CHECK(!can.impact && spin.looping && spin.background && !strike.looping && strike.background);
    CHECK(spin.data==&mixer->tinRoll && strike.data==&mixer->tinClink);
    CHECK(spin.toR>spin.toL);
    for(const auto &v:mixer->voices)CHECK(!v.data);
    array<float,1600> block;
    mixer->mix(block.data(),800);
    auto cursor=strike.cursor;
    ear.yaw=pi;
    mixer->debris(ear,pine,can);
    CHECK(spin.toL>spin.toR && strike.cursor==cursor);
    can.rollSpeed=0;
    mixer->debris(ear,pine,can);
    for(int i=0;i<60;i++)mixer->mix(block.data(),800);
    CHECK(!strike.data && !spin.data);
    can.rollSpeed=1;
    mixer->debris(ear,pine,can);
    CHECK(spin.data);
    mixer->stopLocal();
    CHECK(!spin.data);
}
}

int main(int argc,char **argv) try {
    CHECK(argc==2);
    tornPrints();
    streets();
    windTail();
    streetWind();
    visor();
    bank();
    thresholds();
    weapons();
    tin(argv[1]);
    std::cout<<"Street litter, wind, visor, wakes, muzzle gas and spatial tin passed\n";
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
