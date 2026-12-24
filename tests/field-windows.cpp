// Exercise the real district collision, authority, network state and mixer.
// Clear windows are sightlines. The sash still stops a walking actor.
#include "audio.hpp"
#include "net.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
#define CHECK(x) do { if(!(x))throw std::runtime_error(std::to_string(__LINE__)+" " #x); } while(false)
static void windows(Game &g,Game &other,int area,Mixer &mix) {
    g.bits.district=uint8_t(area);
    g.reset();
    const auto &panes=trial::layout(area).panes;
    CHECK(!panes.empty() && panes.size()<=Glazing::capacity);
    int up=0;
    for(size_t i=0;i<panes.size();++i) {
        const auto &p=panes[i];
        CHECK(!g.glazing.broken(i));
        const float height=p.sill+.48f*p.height;
        if(height>elevation(p.pos,g.bits)+2.67f)++up;
        CHECK(blocked(p.pos,g.bits));
        auto fire=[&](float side,float dx,float y) {
            const Vec mid=p.pos+p.axis()*dx;
            const Vec d=p.normal*(side*.232f);
            Ray r{mid+d,mid-d,y,y};
            return g.sweep(side>0?0:clients,r,{},g.bits,Game::NoTarget);
        };
        // Both directions, head-on and at the sides of the clear span.
        for(float sign:{-1.f,1.f}){
            CHECK(fire(sign,0,height).loss==0);
            if(fire(sign,p.width*.37f*sign,height).loss>0){
                std::cerr<<"Blocked pane "<<i<<" at "<<p.pos.x<<","<<p.pos.z<<" / "<<height<<" side "<<sign<<"\n";
                throw std::runtime_error("Obstructed window");
            }
            for(const auto &blocked:{fire(sign,0,p.sill-.21f),
                                     fire(sign,0,p.sill+p.height+.21f),
                                     fire(sign,(p.width*.5f+.179f)*sign,height)}) {
                CHECK(blocked.loss>0);
                CHECK(!g.shatter(blocked.trail));
            }
        }
        CHECK(!g.glazing.broken(i));
        // Alternate the human and NPC side of the exchange.
        auto shot=fire(i%2?1.f:-1.f,0,height).trail;
        const bool fist=(i%5)==0;
        g.effects.clear();
        CHECK(g.shatter(shot,fist));
        CHECK(g.glazing.broken(i));
        CHECK(!g.shatter(shot) && g.effects.size()==1);
        CHECK(fire(-1,0,height).loss==0);
        const Strike &s=g.effects.front();
        CHECK(s.valid() && s.kind==Fx::Glass && s.index==int(i));
        CHECK(dist(s.to,p.pos)<.003f && std::abs(s.h-height)<.003f);
        Strike event{};
        CHECK(decodeStrike(encodeStrike(s),event));
        CHECK(event.index==s.index && event.seed==s.seed && event.owner==s.owner);
        if(i==0) {
            Actor ear{};
            ear.pos=p.pos+p.normal*1.35f;
            mix.voices={};
            mix.impactsFor(g,ear,0);
            CHECK(std::any_of(mix.voices.begin(),mix.voices.end(),[&](auto &v){return v.data==&mix.windowBreak;}));
        }
    }
    CHECK(up>0);
    // The last break event can be lost. Late clients reconstruct every bit
    // without replaying the contact sounds or particle bursts.
    Snapshot snap;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),snap));
    applySnapshot(snap,other,0);
    CHECK(other.glazing.words==g.glazing.words);
    g.reset();
    for(auto word:g.glazing.words)CHECK(word==0);
    CHECK(decodeSnapshot(encodeSnapshot(g,0),snap));
    applySnapshot(snap,other,0);
    CHECK(other.glazing.words==g.glazing.words);
    if(panes.size()<Glazing::capacity) {
        g.glazing.breakPane(panes.size());
        CHECK(!decodeSnapshot(encodeSnapshot(g,0),snap));
    }
    std::cout<<area<<" / "<<panes.size()<<" panes, "<<up<<" upstairs\n";
}
int main(int argc,char **argv)try{
    if(argc!=2)return 1;
    auto mix=std::make_unique<Mixer>(argv[1]);
    CHECK(mix->windowBreak.size()>Mixer::hz);
    CHECK(*std::max_element(mix->windowBreak.begin(),mix->windowBreak.end())>.32f);
    auto g=std::make_unique<Game>(),other=std::make_unique<Game>();
    for(int area=0;area<districtCount;area++)windows(*g,*other,area,*mix);
    return 0;
}catch(const std::exception &e){
    std::cerr<<e.what()<<"\n";
    return 1;
}
