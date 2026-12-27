// Exercise the native prediction, movement and inventory codecs without sockets.
// The scheduler below injects loss and reordering, it does not simulate ENet congestion.
#include "net.hpp"
#include <iostream>
#include <map>
using namespace dc;
#define CHECK(test) do{ if(!(test))throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" "+#test); }while(false)
namespace {
using A=Action;
using P=Place;
struct Link {
    std::multimap<int,Packet> upstream, downstream;
    Replication tx;
    StorageSync rx;
    Prediction prediction;
    Game replica;
    int reliable=0;
    ControlStream stream;
};
struct Stats {
    vector<float> corrections;
    int links=0, stale=0, lost=0, updates=0;
    size_t bytes=0;
};
void controls() {
    for(int fps:{30,60,75,90,120,144,165,240}) {
        Prediction client;
        client.valid=true;
        client.actor.pos={-4,60};
        int sends=0;
        for (int i=0;i<10*fps;i++)
            sends+=client.sample({},0,1.f/fps);
        CHECK(sends>=10*std::min(fps,60)-1 && sends<=10*std::min(fps,60));
        CHECK(client.serial>=599 && client.serial<=600);
        CHECK(client.pending.size()==32);
        Snapshot end;
        client.reconcile(end,0);
        CHECK(!client.valid && client.pending.empty() && !client.elapsed);
    }
    ControlStream stream;
    Input before{},held{};
    held.x=held.z=held.lean=held.sprint=held.ads=held.fire=1;
    held.yaw=1.75f;held.pitch=-.54f;
    auto start=controlPacket(37,held);
    CHECK(stream.receive(start,before,47));
    stream.expire(before,52);
    CHECK(before.x && before.z && before.fire && before.lean && before.sprint && before.ads);
    auto stale=controlPacket(36,{});
    CHECK(!stream.receive(stale,before,52));
    stream.expire(before,53);
    CHECK(!before.x && !before.z && !before.fire && !before.lean && !before.sprint && !before.ads);
    CHECK(held.yaw==before.yaw && held.pitch==before.pitch && stream.newest==37);
    stream.reset(before);
    CHECK(!before.yaw && !before.pitch && !stream.newest);
    auto fresh=controlPacket(1,held);
    CHECK(stream.receive(fresh,before,54) && before.x==1);
    stream.reset(before);
    CHECK(!before.x && !before.fire);
    uint32_t newest=9;
    Input tap{},current{};
    tap.fire=1;
    auto down=controlPacket(10,tap), up=controlPacket(10,{});
    CHECK(readControl(down,newest,current,false));
    CHECK(readControl(up,newest,current,true) && current.fire && newest==10);
    CHECK(readControl(up,newest,current,false) && !current.fire);
    auto late=controlPacket(9,tap);
    CHECK(!readControl(late,newest,current,false) && !current.fire);
    auto extra=controlPacket(11,tap);
    extra.put(uint8_t(1));
    CHECK(!readControl(extra,newest,current,false));
    for(size_t cut=0;cut<down.size;cut++) {
        Packet shortFrame(down.data.data(),cut);
        CHECK(!readControl(shortFrame,newest,current,false));
    }
    for (int i=0;i<4;i++) {
        Input bad=tap;
        if (i==0) bad.x=-2;
        if (i==1) bad.pitch=std::numeric_limits<float>::quiet_NaN();
        if (i==2) bad.ads=4;
        if (i==3) bad.lean=3;
        auto m=controlPacket(11,bad);
        CHECK(!readControl(m,newest,current,false) && newest==10 && !current.fire);
    }
}
enum class Route { Reverse, Continue, Sprint };
void trace(int district,int count,int fps,int rtt,int jitter,int loss,Stats &stats,Route route=Route::Reverse) {
    // Runner 0 moves. Runner 1 opens a real field bag while the connection
    // stalls. A second searcher can see the same item in the six-runner case.
    Game host(124);
    CHECK(host.selectDistrict(district));
    vector<Link> peer(count);
    for(int i=0;i<count;i++) CHECK(host.command(i,{A::Deploy}));
    for(int i=clients;i<actors;i++) host.a[i].hp=0;
    // The timed transfer assumes one discovery. A random Discovery
    // encounter would turn it into a second search during the outage.
    host.invocation={};
    auto &site=host.loot[1];
    site.bag={};
    CHECK(site.bag.putStack(LumenShard,11,storeSize-1));
    host.a[1].pos=site.pos;
    if(count>2) host.a[2].pos=site.pos;
    for(int i=0;i<count;i++) {
        auto &c=peer[i];
        Snapshot s;
        CHECK(c.tx.refresh(host,i) && c.rx.receive(c.tx.contents,c.replica,i));
        CHECK(c.rx.observe(c.tx.motion(host,i),s,c.replica,i));
        c.prediction.reconcile(s,i);
    }
    std::mt19937 rng(303+district*101+count*37+fps+rtt+jitter+loss);
    auto arrival=[&](int frame) {
        float ms=rtt*.5f+int(rng()%(2*jitter+1))-jitter;
        return frame+std::max(1,int(std::round(ms*.06f)));
    };
    constexpr int linkDown=60+searchTicks(0), linkUp=linkDown+15, stop=linkDown+105, end=stop+45;
    auto lost=[&](int frame,int due) {
        if((frame<linkUp && due>=linkDown) || (frame<stop && int(rng()%100)<loss)) {
            stats.lost++;
            return true;
        }
        return false;
    };
    for(int frame=1;frame<=end;frame++) {
        for(int i=0;i<count;i++) {
            auto &c=peer[i];
            Input input{};
            if(i!=1 && i!=2 && frame<stop) {
                input.x=((frame/24+i)%2)?1:-1;
                // Reverse exactly on the lost packet or continue in one direction
                // throughout the outage. Include a faster, stamina-limited run.
                if (route==Route::Continue)input.x=frame<linkDown-30?-1:1;
                if (route==Route::Sprint)input.sprint=1;
                input.lean=input.x;
            }
            if (frame%(60/fps)==0 && c.prediction.sample(input,c.replica.bits,1.f/fps)) {
                int due=arrival(frame);
                if(!lost(frame,due))
                    c.upstream.emplace(due,controlPacket(c.prediction.serial,input));
            }
            auto &q=c.upstream;
            while(!q.empty() && q.begin()->first<=frame) {
                if(!c.stream.receive(q.begin()->second,host.input[i],frame)) stats.stale++;
                q.erase(q.begin());
            }
            c.stream.expire(host.input[i],frame);
            host.acknowledged[i]=c.stream.newest;
        }
        if(frame==60) {
            CHECK(host.command(1,{A::Inspect,1}));
            if(count>2) CHECK(host.command(2,{A::Inspect,1}));
        }
        if(frame==linkDown+2) {
            Command take{A::Move,LumenShard,1,{P::Store,LumenShard,storeSize},{P::Auto},0,7};
            CHECK(host.command(1,take));
            if(count>2) CHECK(!host.command(2,take));
        }
        if(frame==linkDown+8) CHECK(host.command(1,{A::Take,LumenShard}));
        host.step();
        host.events.clear();
        for(int i=0;i<count;i++) {
            auto &c=peer[i];
            if(frame%2==0) {
                if(c.tx.refresh(host,i)) {
                    int at=arrival(frame);
                    if(lost(frame,at)) at=std::max(at+6,linkUp+4);
                    c.reliable=std::max(c.reliable,at);
                    c.downstream.emplace(c.reliable,c.tx.contents);
                }
                auto m=c.tx.motion(host,i);
                stats.bytes+=m.size;
                stats.updates++;
                int due=arrival(frame);
                if(!lost(frame,due)) c.downstream.emplace(due,std::move(m));
            }
            auto &q=c.downstream;
            while(!q.empty() && q.begin()->first<=frame) {
                Packet message=std::move(q.begin()->second);
                q.erase(q.begin());
                if(message.data[0]==uint8_t(Type::Contents)) {
                    c.rx.receive(std::move(message),c.replica,i);
                    continue;
                }
                Snapshot s;
                if(!c.rx.observe(std::move(message),s,c.replica,i)) { stats.stale++; continue; }
                auto before=c.prediction.actor.pos;
                c.prediction.reconcile(s,i);
                CHECK(c.prediction.valid && c.replica.time<=host.time);
                if(i==0) stats.corrections.push_back(dist(before,c.prediction.actor.pos));
            }
        }
    }
    for(int i=0;i<count;i++) {
        auto &c=peer[i];
        CHECK(c.rx.ready() && c.replica.time>=end-10);
        // Both axes must settle within the nearest packed coordinate.
        const Vec delta=c.prediction.actor.pos-host.a[i].pos;
        constexpr float halfUnit=.5f/mapSize::units;
        CHECK(std::abs(delta.x)<=halfUnit && std::abs(delta.z)<=halfUnit);
        CHECK(c.replica.p[i].opened==host.p[i].opened);
        CHECK(!c.replica.loot[1].stocked() && !c.replica.loot[1].bag.slots());
        CHECK(c.replica.p[i].gear.count(LumenShard)==(i==1?23:12));
        stats.links++;
    }
}
}
int main(int argc,char **argv) try {
    controls();
    bool full=argc==2 && string(argv[1])=="--matrix";
    bool stress=argc==2 && string(argv[1])=="--movement";
    Stats stats;
    int raids=0;
    for(int d:dc::mapSize::rotation)
        for(int count:{2,6}) for(int fps:{15,20,30,60}) for(int rtt:{20,60,120})
            for(int jitter:{0,10,30}) for(int loss:{0,1,3}) {
                if(!stress && fps<30) continue;
                if(!stress && !full && (rtt!=120 || jitter!=30 || loss!=3)) continue;
                for(auto mode:{Route::Reverse,Route::Continue,Route::Sprint}) {
                    if(!stress && mode!=Route::Reverse)continue;
                    trace(d,count,fps,rtt,jitter,loss,stats,mode);
                    raids++;
                }
            }
    auto &v=stats.corrections;
    CHECK(!v.empty() && stats.lost && stats.updates);
    std::sort(v.begin(),v.end());
    std::cout<<raids<<" simulated raids / "<<stats.links<<" clients / "<<stats.updates
             <<" motion packets / "<<stats.bytes/stats.updates<<" B average / "<<stats.stale
             <<" late updates ignored\n250 ms blackout in every run / corrections in m p95 "
             <<v[v.size()*95/100]<<" p99 "<<v[v.size()*99/100]<<" max "<<v.back()<<"\n";
    CHECK(v.back()<(stress?2.6f:1.55f) && v[v.size()*95/100]<.27f);
    if (stress || full)CHECK(v[v.size()*99/100]<(stress?.65f:.46f));
} catch(const std::exception &e) { std::cerr<<e.what()<<"\n";return 1; }
