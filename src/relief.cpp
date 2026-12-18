#include "orders.hpp"

namespace dc {
using orders::decision;

// An arrival needs actual cover from every living human. Looking away,
// foliage, smoke, darkness and a temporarily blinded camera don't count.
bool Game::unseenEntry(Vec entry) const {
    if (blocked(entry,bits,.54f) || room(entry,bits)>=0) return false;
    const float floor=elevation(entry,bits);
    for (int j=0;j<actors;++j) {
        const auto &other=a[j];
        if (other.hp<=0) continue;
        const float range=dist(entry,other.pos);
        if (range<(j<clients ? 40.f : 25.f)) return false;
        if (j>=clients) continue;
        const Vec off=(entry-other.pos)*(1.f/range);
        const Vec across={-off.z*.4f,off.x*.4f};
        for (Vec at:{entry,entry+across,entry-across}) {
            for (float h:{.35f,1.25f,1.98f}) {
                const Ray ray{other.view(),at,other.eye(bits),floor+h};
                if (!ray.loss(bits,true)) return false;
            }
        }
    }
    for (const auto &box:loot)
        if (box.type==1 && dist(entry,box.pos)<6.f) return false;
    return true;
}

namespace {
struct WatchPost {
    int alive=0, fallen=0;
    array<int,2> slots{};
};
struct Arrival {
    int slot=-1;
    Vec entry{};
    vector<Vec> route;
};
void assign(Game &g,Arrival &arrival,unsigned roll) {
    const int id=arrival.slot;
    auto &b=g.bots[id];
    auto &v=g.a[id];
    // Only the duty station and patrol survive. In particular this watch
    // has no knowledge of the person who killed its predecessor.
    Bot shift;
    shift.post=b.post;
    shift.station=b.station;
    shift.watchYaw=b.watchYaw;
    shift.goal=shift.home=b.home;
    shift.patrol=b.patrol;
    shift.sentry=b.sentry;
    shift.joining=true;
    shift.approach=std::move(arrival.route);
    shift.approachDoors=g.bits.doors;
    // Voice assignment counts each uniform in roster order. Preserve that
    // order so other speakers cannot change voice halfway through the raid.
    const auto uniform=v.look&0x30;
    v={};
    v.pos=arrival.entry;
    v.hp=65;
    v.faction=1;
    v.look=uint8_t(uniform);
    const Vec to=shift.approach.back()-v.pos;
    v.yaw=std::atan2(to.x,-to.z);
    shift.issued.frame=(roll&8) ? Vesper : Lumen;
    shift.wornLoss={uint8_t(30+(roll>>6)%41),uint8_t(policeVest(v)==None ? 0 : 31+(roll>>13)%43)};
    b=std::move(shift);
    g.variations[id]={};
    g.chatter[id]={};
}
}

void Game::musterWatch() {
    relief.musterAt=limit+1;
#ifdef DC_FULL_DISTRICTS
    const auto &d=trial::layout(bits.district);
    for (int id=clients;id<firstVisitor;id++) {
        auto &b=bots[id];
        if (!b.dutyAt) continue;
        if (time>=b.dutyAt) {
            // An empty doorway on a nearby side street is a plausible way
            // in. The roster, destination and candidate order are fixed.
            // An observer can veto an entry, never cause an arrival.
            const unsigned roll=decision(raidSeed,id,83);
            vector<std::pair<float,Vec>> options;
            for (int i=0;i<int(d.thresholds.size());i++) {
                const auto &door=d.thresholds[i];
                if (door.gate>=0) continue;
                const Vec at=door.at+door.out*1.15f;
                const float gap=dist(at,b.home);
                if (gap<36 || gap>115) continue;
                options.emplace_back(gap+float(decision(roll,i,92)%36),at);
            }
            for (auto at:d.spawns)
                if (dist(at,b.home)>36) options.emplace_back(120+dist(at,b.home),at);
            std::stable_sort(options.begin(),options.end(),[](auto &x,auto &y){return x.first<y.first;});
            Arrival member;
            member.slot=id;
            int routes=0;
            for (const auto &option:options) {
                member.entry=option.second;
                if (!unseenEntry(member.entry) || nestDistance(member.entry)<21) continue;
                if (dutyRoute(member.entry,b.home,member.route,true) && !member.route.empty()) {
                    assign(*this,member,roll);
                    ++relief.arrived;
                    break;
                }
                if (++routes==3) break; // bound work on a single simulation tick
            }
            if (b.dutyAt) b.dutyAt=time+(7+int(roll%5))*60;
        }
        if (b.dutyAt) relief.musterAt=std::min(relief.musterAt,b.dutyAt);
    }
#endif
}

void Game::relieveWatch() {
    if (time<relief.checkAt) return;
    // Two possible relief patrols per raid, three people in
    // all. No late arrivals in the last minute and a half.
    if (relief.patrols>=2 || relief.sent>=3 || time>=limit-90*60) {
        relief.checkAt=limit+1;
        return;
    }
    const unsigned roll=decision(raidSeed,relief.patrols,77);
    relief.checkAt=time+(9+int(roll%6))*60;
    if (relief.musterAt<=limit) return;
    array<WatchPost,watchPosts> posts{};
    int remaining=0;
    for (int id=clients;id<firstScav;id++) {
        const auto &b=bots[id];
        if (a[id].faction!=1 || b.dutyAt || b.post<0 || b.post>=int(posts.size())) continue;
        auto &post=posts[b.post];
        if (a[id].hp>0) {++post.alive;++remaining;}
        else if (post.fallen<2) post.slots[post.fallen++]=id;
    }
    if (remaining>militia-2) return;
    int best=-1;
    for (int i=0;i<int(posts.size());++i) {
        const auto &post=posts[i];
        if (!post.fallen || (relief.served & (1<<i)) || !relief.lastLoss[i]) continue;
        if (post.alive>0 && (remaining>militia/2 || post.alive>1)) continue;
        // The last casualty restarts the quiet period. Do not chase a
        // player, refill a post mid-fight or send two patrols to one site.
        const int delay=70+int(decision(raidSeed,i,48)%26);
        if (time-relief.lastLoss[i]<delay*60) continue;
        if (best<0 || post.alive<posts[best].alive ||
            (post.alive==posts[best].alive && relief.lastLoss[i]<relief.lastLoss[best])) best=i;
    }
    if (best<0) return;
    const auto occupied=std::count_if(a.begin(),a.end(),[](const Actor &v){return v.hp>0;});
    const int free=int(lootCeiling())-int(loot.size())-int(occupied);
    const int desired=std::min({free,posts[best].fallen,3-relief.sent,remaining<=militia*3/5 ? 2 : 1});
    if (desired<=0) return;

    const auto &d=world(bits);
    const Vec station=bots[posts[best].slots[0]].station;
    // Prefer the nearest approach, with a little variation. Enter along
    // an existing trail and reserve a clear way to the post before arrival.
    array<int,clients> order{};
    for (int i=0;i<clients;++i) order[i]=i;
    auto cost=[&](int i) {return dist(d.spawns[i],station)+float(decision(roll,i,best)%18);};
    std::sort(order.begin(),order.end(),[&](int l,int r){return cost(l)<cost(r);});
    for (int index:order) {
        const Vec edge=d.spawns[index];
        if (nestDistance(edge)<21 || dist(edge,station)<30 || !unseenEntry(edge)) continue;
        Vec along=d.approaches[index]-edge;
        along=along*(2.8f/std::max(.1f,along.len()));
        array<Arrival,2> group{};
        int size=0;
        for (int i=0;i<posts[best].fallen && size<desired;i++) {
            auto &member=group[size];
            member.slot=posts[best].slots[i];
            member.entry=size ? edge+along : edge;
            if (size && !unseenEntry(member.entry)) break;
            if (dutyRoute(member.entry,bots[member.slot].home,member.route,true)) ++size;
        }
        if (!size) continue;
        for (int i=0;i<size;i++) assign(*this,group[i],decision(roll,group[i].slot,best));
        ++relief.patrols;
        relief.sent+=size;
        relief.served|=uint16_t(1<<best);
        relief.checkAt=time+(103+int((roll>>8)%33))*60;
        return;
    }
}

bool Game::joinPost(int id) {
    auto &v=a[id];
    auto &b=bots[id];
    if (dist(v.pos,b.home)<1.45f && dist(v.pos,b.station)<19 && clear(v.pos,b.home,bits)) {
        b.joining=false;
        b.approach.clear();
        b.goal=b.home;
        b.dwell=b.until=0;
        return false;
    }
    v.speed=0;
    if (time<b.retryPath) return true;
    if (b.approach.empty() && !postRoute(id,b.home,true)) {
        // A door may have closed or a confrontation may have taken the
        // patrol off its route. Regroup outside instead of phasing through.
        if (dist(v.pos,b.station)<17.f) {
            b.joining=false;
            b.sentry=true;
            b.home=b.goal=v.pos;
            return false;
        }
        b.retryPath=time+6*60;
        orders::face(v,b.station,2.6f);
        return true;
    }
    return followPost(id,b.home);
}
} // namespace dc
