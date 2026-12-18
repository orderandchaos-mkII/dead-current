#include "render.hpp"
#include "field-lanes.hpp"
#include "net.hpp"
#include "foley.hpp"
#include <stdexcept>
#include <iostream>
using namespace dc;
#define REQUIRE(x) do{if(!(x))throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" "+#x);}while(0)
namespace {
using Gait=HollowRagdoll::Gait;
using P=HollowRagdoll::Point;
float len(P x){return std::sqrt(x.x*x.x+x.y*x.y+x.z*x.z);}
void lids() {
    float prev=1;
    for (int j=1;j<=6;j++) {
        float gap=blinkDelay(j)-blinkDelay(j-1);
        REQUIRE(gap>0 && gap<prev);
        prev=gap;
    }
    std::bitset<12> leads;
    std::bitset<60> lengths;
    float fastest=10,slowest=0;
    for (int cycle=0;cycle<18;++cycle) {
        std::array<int,12> start{},end{};
        int maxClosed=0;
        for (int tick=0;tick<925;++tick) {
            float time=3.85f*cycle+tick/240.f;
            int closed=0;
            for(int eye=0;eye<12;eye++) {
                float lid=eyeOpen(time,eye,12,0);
                REQUIRE(lid>=0 && lid<=1);
                if (lid<.08f) {
                    closed++;
                    if (!start[eye]) start[eye]=tick;
                } else if (start[eye] && !end[eye]) end[eye]=tick;
            }
            maxClosed=std::max(closed,maxClosed);
        }
        REQUIRE(maxClosed>=2 && maxClosed<=7);
        int first=int(std::min_element(start.begin(),start.end())-start.begin());
        leads.set(first);
        for(int i=0;i<12;i++) {
            REQUIRE(start[i]>0 && end[i]>start[i]);
            lengths.set(end[i]-start[i]);
            if(i==first) continue;
            int around=(12+i-first)%12;
            int adjacent=(12+i+(around>6?1:-1))%12;
            // The final fronts may share a sample. The last lid can start
            // closing before a slower neighbour has fully sealed.
            REQUIRE(start[i]>=start[adjacent]-2);
        }
        float duration=(*std::max_element(start.begin(),start.end())-start[first])/240.f;
        slowest=std::max(duration,slowest);
        fastest=std::min(duration,fastest);
    }
    REQUIRE(leads.count()>=7 && lengths.count()>=5 && slowest-fastest>.09f);
    std::cout<<"Blink waves start on "<<leads.count()<<" eyes, with "<<lengths.count()
             <<" different closure lengths. Range "<<fastest<<" to "<<slowest<<" seconds\n";
}
void plants() {
    float worst=0;
    for(int kind=0;kind<4;++kind) for(int leg=0;leg<6;leg++) {
        Actor a{};
        a.look=uint8_t(kind<<4); a.faction=2; a.yaw=.76f;
        a.speed=gaitTable[kind].chase;
        float stride=gaitTable[kind].stride;
        P anchor{};
        for (int i=0;i<64;i++) {
            int shift=((leg+leg/2)%2)*32;
            a.stride=uint8_t((i+shift)%64);
            a.pos=front(a.yaw)*(stride*i/64);
            Gait gait(a, 3.45f+stride*i/(a.speed*64));
            auto chain=gait.limb(leg);
            P toe=gait.frame.place(chain.back());
            if(i==0) anchor=toe;
            if(i<=37) REQUIRE(len(toe-anchor)<.0001f);
            REQUIRE(toe.y>.018f && toe.y<.354f);
            float tier=leg/2==1?0.f:1.f;
            const float rest[]{.615f+.083f*tier,.583f+.041f*tier,.592f+.047f*tier,
                               std::sqrt(.156f*.156f+.14f*.14f+.075f*.075f)};
            for(int n=0;n<4;++n) worst=std::max(worst,std::abs(len(chain[n+1]-chain[n])-rest[n]));
            auto lash=gait.feeler(leg%4);
            for(int k=1;k<=gait.links;k++)
                REQUIRE(std::abs(len(lash[k]-lash[k-1])-(leg%2?1.29f:1.48f)/gait.links)<.00001f);
        }
    }
    std::cout<<"Worst bone length variation / "<<worst<<" m\n";
    REQUIRE(worst<.003f);
}
void gestures(int form) {
    Game g(1835);
    REQUIRE(g.command(0,{Action::Deploy}));
    for (int id=clients;id<actors;id++) {g.a[id]={}; g.bots[id]={};}
    auto &v=g.a[clients];
    auto &b=g.bots[clients];
    v.hp=100; v.faction=2; v.look=uint8_t(form<<4);
    v.pos=b.home=b.goal=field::yard+Vec{0,4}; v.yaw=pi*.64f;
    g.a[0].pos=field::yard-Vec{0,1.2f};
    REQUIRE(clear(v.pos,g.a[0].pos,g.bits));
    g.rummage(0,1);
    g.a[0].pos={-70,80};
    Vec goal=b.goal;
    Vec before=v.pos;
    g.step();
    REQUIRE(v.action()==Gesture::Listen && v.glance<0 && b.target<0);
    REQUIRE(std::abs(v.yaw-pi*.64f)<=.16f && v.speed>0);
    for(int i=0;i<13;i++) g.step();
    REQUIRE(dist(before,v.pos)>.32f && dist(goal,b.goal)<.001f);
    g.a[0].pos=field::yard+Vec{1,-1.44f}; g.a[0].pose=1;
    float maxHeight=0;
    bool locked=false,charge=false,released=false,landed=false;
    int signal[17]{};
    for (int sample=0;sample<175;++sample) {
        for (auto &cue:g.events) if (cue.kind==Sound::Scrape && cue.tone<17) ++signal[cue.tone];
        g.events.clear();
        g.step();
        if (v.action()==Gesture::Challenge) {
            locked=true;
            REQUIRE(b.target==0 && (v.look&quarrySeen) && v.focusHeight<0);
        }
        charge|=v.action()==Gesture::Coil;
        released|=v.action()==Gesture::Strike;
        landed|=v.action()==Gesture::Land;
        maxHeight=std::max(v.jump,maxHeight);
        Snapshot copy{};
        REQUIRE(decodeSnapshot(encodeSnapshot(g,0),copy));
        auto &replica=copy.a[clients];
        REQUIRE(replica.look==v.look && replica.stride==v.stride && replica.glance==v.glance);
        REQUIRE(replica.focusHeight==v.focusHeight && replica.rhythm==v.rhythm && replica.gesture==v.gesture);
        REQUIRE(replica.pitch==0 && replica.lean==0);
        if (sample%17==0) {
            Strike fall{};
            fall.kind=Fx::Fall;
            fall.owner=clients;
            fall.to=v.pos;
            fall.body=v;
            auto raw=encodeStrike(fall);
            REQUIRE(raw.size<=64 && decodeStrike(raw,fall));
            REQUIRE(fall.body.gesture==v.gesture && fall.body.stride==v.stride && fall.body.glance==v.glance);
        }
    }
    REQUIRE(locked && charge && released && v.jump==0);
    REQUIRE(signal[4+form]==1 && signal[8+form]==1 && signal[12+form]>=1);
    if (form==Rasp) {
        std::cout<<"Rasp apex "<<maxHeight<<", recoveries "<<landed<<", contacts "<<signal[16]<<"\n";
        // The faster Rasp may finish two complete lunges in this window.
        // Every release must have exactly one landing.
        REQUIRE(maxHeight>.15f && landed && signal[16]==signal[12]);
    }
}
void mesh(const string &path) {
    Renderer r;
    r.anatomy.read(path);
    size_t bytes=0;
    for (const auto &pair:r.anatomy.pieces) {
        REQUIRE(pair[1].faces.size()>pair[0].faces.size());
        for(const auto &mesh:pair) {
            REQUIRE(!mesh.points.empty() && mesh.points.size()<=Anatomy::maxPoints);
            REQUIRE(mesh.points.size()<mesh.faces.size()*3);
            bytes+=mesh.points.size()*sizeof(Anatomy::Point)+mesh.faces.size()*sizeof(Anatomy::Face);
        }
    }
    // Both detail levels of the shared creature library, once loaded.
    // Changes to the on-disk compression should not mask a memory regression.
    std::cout<<"Anatomy point and face data "<<bytes<<" bytes\n";
    REQUIRE(bytes<=384*1024);
    for (int j=0;j<4;j++) {
        Actor a{}; a.faction=2; a.hp=100; a.look=uint8_t(j<<4);
        size_t high=0,med=0,low=0;
        for (int i=0;i<64;++i) {
            a.stride=i;
            a.speed=gaitTable[j].roam;
            a.animate(Gesture(i%8),i/63.f);
            for(float distance:{7.f,22.f,38.f}) {
                r.data.clear();
                r.actor(a,i*.093f,{distance,0});
                REQUIRE(!r.data.empty() && r.data.size()%3==0);
                size_t &peak=distance<15?high:distance<30?med:low;
                peak=std::max(peak,r.data.size()/3);
                for(auto &v:r.data)
                    REQUIRE(std::isfinite(v.p.x+v.p.y+v.p.z+v.n.x+v.n.y+v.n.z));
            }
        }
        std::cout<<"Form "<<j<<" triangles "<<high<<" / "<<med<<" / "<<low<<"\n";
        REQUIRE(high<=5500 && med<=2400 && low<=300 && high>med && med>low);
    }
}
}
int main(int argc,char **argv) try {
    REQUIRE(argc==2);
    lids();
    plants();
    mesh(argv[1]);
    for (int k=0;k<4;k++) gestures(k);
} catch (const std::exception &e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
