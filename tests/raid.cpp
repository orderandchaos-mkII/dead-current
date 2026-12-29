#include "return-fixture.hpp"
#include "equipped.hpp"
#include "search-fixture.hpp"
#include "audio.hpp"
#include "net.hpp"
#include "navigation.hpp"
#include <chrono>
#include <iostream>
#include <queue>
#include <set>
#include <stdexcept>
using namespace dc;
using Op = Action;
#define CHECK(expr)                                                                                        \
    do {                                                                                                   \
        if (!(expr))                                                                                       \
            throw std::runtime_error(string(__func__) + ":" + std::to_string(__LINE__) + " " + #expr);     \
    } while (0)
static void deploy(Game &g, int players = 1, bool bots = false) {
    for (int i = 0; i < players; i++)
        CHECK(g.command(i, {Op::Deploy}));
    if (!bots)
        for (int i = clients; i < actors; i++)
            g.a[i].hp = 0;
}
static void advance(Game &g, int n) {
    for (int i = 0; i < n; i++)
        g.step();
}
static void spawnsAndRoutes() {
    Game g;
    deploy(g, 6);
    std::set<int> spawn;
    for (int i = 0; i < 6; i++) {
        auto &p = g.p[i];
        spawn.insert(p.spawn);
        int n = 0;
        for (int j = 0; j < 4; j++)
            if (p.exits & (1 << j)) {
                n++;
                CHECK(dist(g.a[i].pos, exits[j]) > 80);
            }
        CHECK(n == 2);
        CHECK(!blocked(g.a[i].pos, g.bits));
        for (int k = 0; k < i; k++)
            CHECK(dist(g.a[k].pos, g.a[i].pos) > 45);
    }
    CHECK(spawn.size() == 6);
    std::queue<Vec> todo;
    todo.push(spawns.front());
    std::set<int> visited;
    auto key = [](Vec p) { return int(std::round(p.x)) + 200 * int(std::round(p.z)); };
    while (!todo.empty()) {
        auto p = todo.front();
        todo.pop();
        if (visited.count(key(p)) || blocked(p, 0x3fff, .48f))
            continue;
        visited.insert(key(p));
        for (auto d : {Vec{1, 0}, Vec{-1, 0}, Vec{0, 1}, Vec{0, -1}})
            todo.push(p + d);
    }
    auto check = [&](Vec v) {
        CHECK(!blocked(v, 0x3fff));
        bool found = false;
        for (int x = -1; x <= 1; x++)
            for (int z = -1; z <= 1; z++)
                found |= visited.count(key(v) + x + z * 200) > 0;
        CHECK(found);
    };
    for (auto v : spawns)
        check(v);
    for (auto v : exits)
        check(v);
    for (auto v : doors)
        check(v);
    for (auto v : sites)
        check(v);
}
static void walkAndLoot() {
    Game g;
    CHECK(g.command(0, {Op::Accept,0,0}));
    deploy(g);
    auto &a = g.a[0];
    auto &p = g.p[0];
    auto go = [&](Vec goal) {
        for (int n = 0; n < 2400; n++) {
            Vec d = goal - a.pos;
            if (d.len() < .12f) {
                g.input[0] = {};
                return;
            }
            g.input[0] = {std::atan2(d.x, -d.z), 0, 0, 1};
            g.step();
        }
        std::cerr << "Stuck at " << a.pos.x << "," << a.pos.z << " going to " << goal.x << "," << goal.z
                  << "\n";
        CHECK(false);
    };
    go({-4, 59});
    CHECK(g.command(0, {Op::Door, 1}));
    go({-4, 55});
    go({0, 50});
    go(sites[0]);
    CHECK(g.command(0, {Op::Inspect, 0}));
    finishSearch(g,0);
    CHECK(g.command(0, {Op::Take, Recording}));
    CHECK(p.gear.count(Recording));
    go({0, 50});
    go({-4, 55});
    go({-4, 60});
    go({-4, 66});
    go({-9, 69});
    // Follow a one-metre flood fill around cover. Every step still uses the actual movement controller.
    constexpr int side = 181;
    auto key = [](Vec v) { return int(std::round(v.x)) + 90 + side * (int(std::round(v.z)) + 90); };
    auto point = [](int n) { return Vec{float(n % side - 90), float(n / side - 90)}; };
    vector<int> prev(side * side, -1);
    int start = key(a.pos), end = key(returnTest::approach(exits[2],g.bits));
    prev[start] = start;
    std::queue<int> q;
    q.push(start);
    while (!q.empty() && prev[end] < 0) {
        int n = q.front();
        q.pop();
        for (int d : {-1, 1, -side, side})
            if (prev[n + d] < 0 && !blocked(point(n + d), g.bits, .58f)) {
                prev[n + d] = n;
                q.push(n + d);
            }
    }
    CHECK(prev[end] >= 0);
    vector<Vec> route;
    for (int i = end; i != start; i = prev[i])
        route.push_back(point(i));
    for (auto it = route.rbegin(); it != route.rend(); ++it)
        go(*it);
    CHECK(p.portal.seconds() > 0 && p.portal.seconds() < 4);
    advance(g, 241);
    returnTest::cross(g);
    CHECK(p.result == 1 && g.user[0].secured == 1 && g.user[0].stash[Credits] == 200);
    CHECK(g.command(0, {Op::Deliver,0,0}));
    CHECK(p.result == 1 && g.user[0].done == 1 && g.user[0].stash[Credits] == 340);
    CHECK(g.user[0].xp[1] > 100);
}
static void settlement() {
    Game g;
    for(int j=0;j<3;j++) CHECK(g.command(0,{Op::Accept,j,jobs[j].vendor}));
    deploy(g);
    for (auto m : jobs) {
        if (m.district != 0) continue;
        g.a[0].pos = sites[m.site];
        CHECK(g.command(0, {Op::Inspect, m.site}));
        finishSearch(g,0);
        CHECK(g.command(0, {Op::Take, m.item}));
    }
    g.a[0].pos = returnTest::approach(exits[2],g.bits);
    advance(g, 199);
    CHECK(!g.user[0].done);
    g.a[0].pos.x -= 6;
    g.step();
    CHECK(g.p[0].portal.seconds() == 0);
    g.a[0].pos = returnTest::approach(exits[2],g.bits);
    advance(g, 241);
    returnTest::cross(g);
    CHECK(g.user[0].secured==7 && g.user[0].stash[Credits]==200);
    for(int j=0;j<3;j++) {
        CHECK(g.command(0,{Op::Deliver,j,jobs[j].vendor}));
        CHECK(!g.command(0,{Op::Deliver,j,jobs[j].vendor}));
    }
    CHECK(g.user[0].stash[Credits] == 900 && g.user[0].done == 7 && g.p[0].result == 1);
    g.settle(0, true);
    CHECK(g.user[0].stash[Credits] == 900);
    CHECK(g.command(0, {Op::Deploy}));
    CHECK(g.p[0].result == 0);
    g.p[0].gear.set(readyCount, Recording);
    g.settle(0, true);
    CHECK(g.user[0].stash[Credits] == 900);
}
static void ownership() {
    Game g;
    equipWorkshopTest(g.user[0]);
    deploy(g, 2);
    for (int i = 0; i < 2; i++) {
        g.a[i].pos = sites[0];
        CHECK(g.command(i, {Op::Inspect, 0}));
        finishSearch(g,i);
    }
    CHECK(g.command(0, {Op::Take, Recording}));
    CHECK(!g.command(1, {Op::Take, Recording}));
    CHECK(!g.command(0, {Op::Inspect, 31}));
    CHECK(g.command(0, {Op::Abandon}));
    CHECK(!g.loot.back().bag[Recording] && g.loot.back().packs.contains(Recording) && !g.loot.back().bag[Prism]);
    CHECK(g.loot.back().packs.kitAt(Pockets::storeKey(Lumen)).has(Prism));
    CHECK(g.user[0].stash[Flux] && !g.user[0].gear.arms[Sling].has(Prism));
    CHECK(g.command(0, {Op::List, Flux, 55}));
    CHECK(!g.user[0].stash[Flux]);
    CHECK(!g.command(0, {Op::Purchase, 1}));
    CHECK(!g.command(1, {Op::Purchase, 1}));
    CHECK(g.command(2, {Op::Purchase, 1}));
    CHECK(!g.command(3, {Op::Purchase, 1}));
    CHECK(g.user[0].stash[Credits] == 255 && g.user[2].stash[Credits] == 145 && g.price(Flux) < 120);
    CHECK(g.command(0, {Op::List, Hush, 25}));
    CHECK(g.command(0, {Op::Cancel, 2}));
    CHECK(g.user[0].stash[Hush]);
}
static void equipment() {
    Game g;
    equipWorkshopTest(g.user[0]);
    auto &u = g.user[0];
    u.stash[Echo] = u.stash[Oracle] = 1;
    auto &kit = u.gear.arms[Sling];
    auto fit = [&](int k) {
        Slot store{Place::Store};
        Slot socket{Place::Mount, isItem(k) ? mount(Sling, items[k].slot) : -1};
        bool remove = isItem(k) && kit.has(Item(k));
        return g.command(0, {Op::Move, k, -1, remove ? socket : store, remove ? store : socket});
    };
    CHECK(!fit(Echo));
    CHECK(fit(Flux));
    CHECK(fit(Echo));
    CHECK(!fit(Hush));
    CHECK(!fit(Flux));
    CHECK(fit(Oracle));
    CHECK(g.command(0, {Op::Move, Vesper, -1, {Place::Store}, {Place::Equip}}));
    CHECK(!g.command(0, {Op::Move, Oracle, -1, {Place::Mount, mount(Sling, 0)}, {Place::Wear, Back}}));
    CHECK(u.stash[Prism] && kit.zoom() == 6);
    CHECK(!fit(-2));
    CHECK(!fit(723));
    CHECK(fit(Oracle));
    CHECK(g.command(0, {Op::Select, Back}));
}
static void ladenRunner() {
    Game g;
    auto &kit=g.user[0].gear;
    kit={};
    kit.worn[Backpack-Head]=Hauler;
    equipHeavyTest(kit);
    for(int i:{0,2,4,12,14}) kit.set(readyCount+i,Motor);
    kit.set(readyCount+16,Water,false,0,2);
    kit.set(readyCount+17,Ration,false,0,2);
    CHECK(kit.valid() && std::abs(kit.weight()-maxLoad)<.0001f);
    deploy(g);
    Snapshot snapshot;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),snapshot));
    Game replica;
    applySnapshot(snapshot,replica,0);
    Player &laden=g.p[0], light=laden;
    light.gear=Profile{}.gear;
    CHECK(std::abs(replica.p[0].load()-60.f)<.0001f);
    CHECK(encumbrance(15.f)==15.f && light.load()>15.f);
    CHECK(encumbrance(light.load())==15.f+(light.load()-15.f)*.5f);
    Actor a=g.a[0], b=a;
    Input run{};
    run.z=run.sprint=1;
    for(int i=0;i<12;++i) {
        CHECK(movement(a,light,run,g.bits));
        CHECK(movement(b,laden,run,g.bits));
    }
    // A full load still costs speed and stamina, but the player can
    // sprint for at least four seconds and retains most of their pace.
    CHECK(b.speed<a.speed && b.speed>.75f*a.speed);
    CHECK(laden.stam<light.stam && laden.stam>95);
    b.speed=1;
    CHECK(loud(laden,b)>loud(light,b) && loud(laden,b)<1);
}
static void survival() {
    Game g;
    equipWorkshopTest(g.user[0]);
    deploy(g);
    auto &p = g.p[0];
    auto &a = g.a[0];
    Player heavy = p;
    for (int j = 0; j < 3; j++) heavy.gear.set(readyCount + 2 * j, Motor);
    Actor other = a;
    Input i{};
    i.z = 1;
    i.sprint = 1;
    g.input[0] = i;
    for (int j = 0; j < 60; j++) {
        g.step();
        movement(other, heavy, i, g.bits);
    }
    CHECK(other.pos.z > a.pos.z && heavy.stam < p.stam && p.stam < 100);
    CHECK(loud(heavy, other) > loud(p, a));
    CHECK(p.water < 86 && p.food < 81 && p.xp[0] > 0);
    CHECK(g.command(0, {Op::Pose, 2}));
    CHECK(a.eye() < .5f && !g.command(0, {Op::Jump}));
    CHECK(g.command(0, {Op::Pose, 2}));
    CHECK(g.command(0, {Op::Jump}));
    advance(g, 10);
    CHECK(a.jump > 0 && p.xp[2] == 1);
    CHECK(g.command(0, {Op::Use, Water}));
    CHECK(p.water == 100);
    CHECK(!g.command(0, {Op::Use, Water}));
}
static void geometry() {
    auto loss = [](float x, uint16_t bits) { return Ray{{x, 59}, {x, 54}, 1.5f, 1.5f}.loss(bits); };
    CHECK(loss(-4, 0x3fff) == 0);
    CHECK(loss(-2.39f, 0x3fff) == 1);
    CHECK(loss(-4, 0) == 1);
    Ray offset{{-4, 59}, {-4, 40}, 1.6f, 1.6f};
    CHECK(offset.loss(0x3fff) == 1);
    Ray sheet{{-48, -33}, {-48, -40}, 1.3f, 1.3f};
    CHECK(sheet.loss(0x3fff) > 0 && sheet.loss(0x3fff) < 1);
    Game g;
    deploy(g, 2);
    g.a[0].pos = {-4, 60};
    g.a[1].pos = {-4, 54};
    // Test the gate with settled sights.
    g.p[0].shoulder=1;
    g.input[0].ads=1;
    // Keep the target alive for the rest of the door and rewind checks.
    g.input[0].pitch=std::atan2(g.a[1].eye(g.bits)-.35f-g.a[0].eye(g.bits),6.f);
    g.input[0].fire = 1;
    g.step();
    CHECK(g.a[1].hp == maxHealth);
    CHECK(g.command(0, {Op::Door, 1}));
    advance(g, 19);
    CHECK(g.a[1].hp == maxHealth-34);
    g.a[1].pos = {-4, 57};
    CHECK(!g.command(0, {Op::Door, 1}));
}
static void routes() {
    auto a = acoustics({0, 60}, 0, {5, 50}, 0x3fff);
    CHECK(a.count == 2 && a.route[0].pan > 0 && a.route[1].pan < 0);
    CHECK(a.route[0].cutoff < a.route[1].cutoff && a.route[0].delay < a.route[1].delay);
    CHECK(acoustics({0, 60}, pi, {5, 50}, 0x3fff).route[1].pan > 0);
    CHECK(acoustics({0, 60}, 0, {5, 50}, 0).count == 1);
    for (int j = -10; j <= 10; j++)
        CHECK(acoustics({-4, 57 + j * .1f}, 0, {-4, 51}, 0x3fff).route[0].gain > .4f);
}
static void mixing() {
    Actor ear{};
    ear.pos = {0, 60};
    Mixer m;
    double levels[2]{};
    for (int n = 0; n < 2; n++) {
        m.sound({{5, 50}, 1, Sound::Step, 1, Metal, 19, 0}, ear, 0, n ? 0 : 0x3fff);
        vector<float> out(48000);
        m.mix(out.data(), 24000);
        double lr[2]{};
        for (int i = 0; i < 48000; i++) {
            float v = out[i];
            CHECK(std::isfinite(v) && std::abs(v) < 1);
            lr[i % 2] += v * v;
        }
        levels[n] = lr[0] + lr[1];
        if (!n)
            CHECK(lr[0] > lr[1]);
    }
    CHECK(levels[0] > levels[1]);
    m.muted = true;
    float zero[64];
    m.mix(zero, 32);
    for (float f : zero)
        CHECK(f == 0);
    int err;
    auto enc = opus_encoder_create(48000, 1, OPUS_APPLICATION_VOIP, &err);
    CHECK(enc);
    uint8_t packet[400];
    int bytes = opus_encode_float(enc, m.bank[12].data(), 960, packet, 400);
    CHECK(bytes > 0);
    Audio audio;
    audio.receive(1, {0, 61}, ear, 0, packet, bytes);
    CHECK(audio.mixer.nextSpeech[1] == 1);
    audio.receive(1, {0, 10}, ear, 0, packet, bytes);
    CHECK(audio.mixer.nextSpeech[1] == 1);
    auto voice=[&](int frame,float z=61.f){
        audio.receive(2,{0,z},ear,{},packet,bytes,Cover::Cloth,17,frame);
        return audio.mixer.nextSpeech[2];
    };
    CHECK(voice(65535)==1);
    CHECK(voice(1)==3);  // one missing packet across a 16-bit wrap
    CHECK(voice(4)==4);  // never stretch a larger hole into a sentence
    CHECK(voice(5,10)==4);
    CHECK(voice(6)==5);  // no repair across a range boundary
    audio.setChatMuted(true);
    CHECK(voice(7)==5);
    audio.setChatMuted(false);
    CHECK(voice(8)==6);
    CHECK(voice(-1)==7 && voice(10)==8); // previous host, no sequence
    opus_encoder_destroy(enc);
}
static void factions() {
    Game g;
    deploy(g, 1, true);
    advance(g, 900);
    int alive = 0;
    for (int i = clients; i < actors; i++)
        alive += g.a[i].hp > 0;
    // A quiet landing does not require a ceasefire elsewhere in the district.
    CHECK(alive >= 10 && alive <= actors-clients);
    CHECK(g.a[0].hp == maxHealth);
}
static void packets() {
    Game g;
    deploy(g, 6, true);
    g.a[0].pos = sites[0];
    g.command(0, {Op::Inspect, 0});
    finishSearch(g,0);
    auto m = encodeSnapshot(g, 0);
    CHECK(m.size < 1100);
    Snapshot snap;
    CHECK(decodeSnapshot(m, snap));
    Game other;
    applySnapshot(snap, other, 0);
    CHECK(other.loot[0].bag[Recording] && other.loot[1].bag[Recording] == 0);
    for (size_t j = 0; j < m.size; j++) {
        Snapshot bad;
        CHECK(!decodeSnapshot(Packet(m.data.data(), j), bad));
    }
    std::cout << "Snapshot with inspected bag " << m.size << " bytes\n";
}
static void netConditions() {
    // Deterministic lossy simulation of both legs using the actual snapshot codec.
    double maximum = 0;
    int snapshots = 0;
    for (int latency : {1, 2, 4})
        for (int loss : {0, 1, 3}) {
            Game server;
            deploy(server);
            Prediction client;
            Replication host;
            StorageSync sync;
            Game replica;
            Snapshot start;
            CHECK(host.refresh(server,0));
            CHECK(sync.receive(host.contents,replica,0));
            CHECK(sync.observe(host.motion(server,0),start,replica,0));
            CHECK(sync.ready());
            client.reconcile(start, 0);
            struct Control {
                int due;
                uint32_t seq;
                Input i;
            };
            struct Response {
                int due;
                Packet packet;
            };
            std::deque<Control> up;
            std::deque<Response> down;
            std::mt19937 rng(88);
            int last = 0;
            for (int frame = 1; frame <= 1200; frame++) {
                Input i{};
                i.x = (frame / 100) % 2 ? 1 : -1;
                client.advance(i, server.bits);
                if (int(rng() % 100) >= loss)
                    up.push_back({frame + latency + int(rng() % 2), client.serial, i});
                while (!up.empty() && up.front().due <= frame) {
                    auto &f = up.front();
                    server.input[0] = f.i;
                    server.acknowledged[0] = f.seq;
                    up.pop_front();
                }
                server.step();
                if (frame % 2 == 0) {
                    if (host.refresh(server,0)) CHECK(sync.receive(host.contents,replica,0));
                    auto packet=host.motion(server,0);
                    if (int(rng() % 100) >= loss)
                        down.push_back({frame + latency + int(rng() % 2), std::move(packet)});
                }
                while (!down.empty() && down.front().due <= frame) {
                    Snapshot s;
                    CHECK(sync.observe(std::move(down.front().packet),s,replica,0));
                    down.pop_front();
                    if (s.tick <= last)
                        continue;
                    last = s.tick;
                    auto prev = client.actor.pos;
                    client.reconcile(s, 0);
                    snapshots++;
                    maximum = std::max(maximum, double(dist(prev, client.actor.pos)));
                    CHECK(!blocked(client.actor.pos, s.bits));
                }
            }
        }
    CHECK(snapshots > 5000 && maximum < .65);
    std::cout << "Delayed/lossy snapshot replay: " << snapshots << " updates, worst correction " << maximum
              << " m\n";
}
static void lagHistory() {
    Game g;
    deploy(g, 2);
    g.a[0].pos = {-4, 60};
    g.a[1].pos = {-4, 54};
    // Keep the shot repeatable and the target alive for the life check.
    g.p[0].shoulder=1;
    g.input[0].ads=1;
    g.input[0].pitch=std::atan2(g.a[1].eye(g.bits)-.35f-g.a[0].eye(g.bits),6.f);
    CHECK(g.command(0, {Op::Door, 1}));
    advance(g, 4);
    CHECK(g.command(0, {Op::Door, 1}));
    g.a[1].pos.x += 2;
    g.rewindTicks[0] = 3;
    g.input[0].fire = 1;
    g.step();
    CHECK(g.a[1].hp == maxHealth-34);
    advance(g, 24);
    CHECK(g.a[1].hp == maxHealth-34);
    // A new raid cannot reuse a pose from the previous one.
    g.settle(0, false);
    g.settle(1, false);
    deploy(g, 2);
    CHECK(g.history[0].frame == -1);
}
static void hauntings() {
    Game g;
    deploy(g);
    g.invocation.remaining=1;
    g.a[0].pos = sites[0];
    CHECK(g.command(0, {Op::Inspect, 0}));
    while (g.haunt.choirAt<0 && g.p[0].searchUntil) g.step();
    CHECK(g.haunt.choirAt==g.time+1);
    g.step();
    CHECK(g.time==g.haunt.choirAt && g.events.back().kind==Sound::Choir);
    Snapshot snap;
    CHECK(decodeSnapshot(encodeSnapshot(g, 0), snap));
    CHECK(snap.haunt.choirAt == g.time);
    Game f;
    deploy(f);
    auto &actor = f.a[0];
    actor.pos = {42, 55};
    CHECK(f.openBreach(0));
    CHECK(f.haunt.breachAt == f.time);
    advance(f, 179);
    CHECK(actor.hp == maxHealth);
    f.step();
    CHECK(actor.hp == maxHealth-24 && f.p[0].stam < 1);
    Game escaped;
    deploy(escaped);
    escaped.a[0].pos = {42, 55};
    escaped.p[0].walk = 2;
    escaped.input[0].z = 1;
    escaped.input[0].sprint = 1;
    CHECK(escaped.openBreach(0));
    advance(escaped, 181);
    CHECK(escaped.a[0].hp == maxHealth);
    Game mimic;
    deploy(mimic);
    auto &beast = mimic.a[7];
    beast.pos = {-5, 73}; // The east side of the road now has a bus shelter.
    CHECK(!blocked(beast.pos, mimic.bits));
    beast.faction = 2;
    beast.hp = 82;
    mimic.a[0].pos = {0, 73};
    mimic.time = 45;
    mimic.lastFoot[0] = 28;
    mimic.p[0].walk = 2;
    mimic.input[0].z = 1;
    mimic.step();
    mimic.input[0] = {};
    CHECK(mimic.bots[7].interval == 18);
    auto before = beast.pos;
    advance(mimic, 54);
    CHECK(dist(before, beast.pos) > .15f);
    CHECK(dist(beast.pos,mimic.a[0].pos)<dist(before,mimic.a[0].pos));
    CHECK(std::count_if(mimic.events.begin(), mimic.events.end(),
                        [](Event e) { return e.kind == Sound::Answer; }) == 3);
}
static void detours() {
    Game g;
    deploy(g);
    Vec at{-1, 60}, goal{-1, 51};
    vector<Vec> course;
    CHECK(nav::path(at,goal,g.bits,course));
    CHECK(!course.empty() && nav::walkable(at,course.back(),g.bits));
    CHECK(g.command(0, {Op::Jump}));
    advance(g, 70);
    g.a[0].pos = {-4, 59};
    CHECK(g.command(0, {Op::Door, 1}));
    Game g2;
    deploy(g2);
    g2.a[0].pos = goal;
    auto &monster = g2.a[7];
    monster.hp = 82;
    monster.pos = at;
    monster.faction = 2;
    monster.look = Rasp << 4;
    g2.bits |= 2;
    g2.bots[7].alert = true;
    g2.bots[7].goal = goal;
    float minimum = 999;
    for (int i = 0; i < 480; i++) {
        g2.step();
        minimum = std::min(minimum, dist(monster.pos, goal));
        CHECK(!blocked(monster.pos, g2.bits));
    }
    // A human can detour through this gate. The Rasp is wider than
    // both jambs even with the leaves fully retracted.
    CHECK(minimum<dist(at,goal)-.5f && minimum>1.7f);
    CHECK(g2.a[0].hp==maxHealth && monster.pos.z>doors[1].z);
    CHECK(nav::fits(monster.pos,g2.bits,nav::body(monster)));
    CHECK(!nav::horrorPath(at,goal,g2.bits,nav::body(monster),course));
}
static void sustainedMix() {
    if (!SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy") || !SDL_Init(SDL_INIT_AUDIO))
        throw std::runtime_error(SDL_GetError());
    {
        Audio audio;
        audio.start();
        CHECK(audio.out != nullptr);
        audio.lock();
        audio.mixer.sound({{2, 0}, 1, Sound::Answer, 7, Metal, 0, 0}, Actor{}, 0, 0xffff);
        audio.unlock();
        SDL_Delay(120);
        audio.lock();
        bool advanced = audio.mixer.phase > 0;
        audio.unlock();
        CHECK(advanced);
        // SDL's synthetic microphone produces silence. No device access.
        CHECK(audio.capture(true));
        SDL_Delay(120);
        unsigned char packet[400];
        CHECK(audio.encode(packet) > 0);
        CHECK(audio.capture(false));
        CHECK(!audio.mic);
    }
    SDL_Quit();
}
static void constrainedMotion() {
    Game server;
    deploy(server);
    server.a[0].pos = {-4, 60};
    Prediction client;
    Snapshot initial;
    CHECK(decodeSnapshot(encodeSnapshot(server, 0), initial));
    client.reconcile(initial, 0);
    Input walk{};
    walk.z = 1;
    for (int j = 1; j < 130; j++) {
        client.advance(walk, server.bits);
        server.input[0] = walk;
        server.acknowledged[0] = client.serial;
        server.step();
        if (j % 4 == 0) {
            Snapshot s;
            CHECK(decodeSnapshot(encodeSnapshot(server, 0), s));
            client.reconcile(s, 0);
        }
        CHECK(server.a[0].pos.z >= 57.48f && client.actor.pos.z >= 57.48f);
    }
    CHECK(server.command(0, {Op::Door, 1}));
    for (int j = 0; j < 50+WorldState::travel; j++) {
        client.advance(walk, server.bits);
        server.step();
        if(j<4) CHECK(server.a[0].pos.z>=57.48f && client.actor.pos.z>=57.48f);
        CHECK(dist(client.actor.pos,server.a[0].pos)<.085f);
    }
    CHECK(client.actor.pos.z < 55 && server.a[0].pos.z < 55);
}
static void budget() {
    Game g;
    deploy(g, 6, true);
    using Clock = std::chrono::steady_clock;
    vector<double> samples;
    size_t total = 0, storage = 0, market = 0;
    std::array<Replication,clients> hosts;
    for (int i = 0; i < 3600; i++) {
        if (i % 120 == 0)
            for (int n = 0; n < actors; n++)
                g.a[n].hp = 100;
        for (int j = 0; j < 6; j++) {
            g.input[j].yaw = i * .018f + j;
            g.input[j].z = 1;
        }
        auto start = Clock::now();
        g.step();
        if (i % 2 == 0)
            for (int n = 0; n < clients; n++) {
                auto &host=hosts[n];
                if (host.refresh(g,n)) storage+=host.contents.size;
                if (i%60==0 && host.refreshMarket(g,n)) market+=host.market.size;
                total+=host.motion(g,n).size;
            }
        g.events.clear();
        samples.push_back(std::chrono::duration<double, std::micro>(Clock::now() - start).count());
    }
    std::sort(samples.begin(), samples.end());
    std::cout << "3600 ticks with six simulated inputs, 20 AI slots, 30 Hz snapshots. CPU p50 "
              << samples[1800] << " us, p99 " << samples[3564] << " us. Mean motion " << total / (1800*clients)
              << " bytes, storage " << storage/clients << " and market " << market/clients
              << " bytes per peer over 60 seconds\n";
}
int main() {
    try {
        int n = 0;
        for (auto test : {spawnsAndRoutes, walkAndLoot, settlement, ownership, equipment, ladenRunner, survival,
                          geometry, routes, mixing, factions, packets, netConditions, lagHistory, hauntings,
                          detours, sustainedMix, constrainedMotion, budget}) {
            test();
            n++;
        }
        std::cout << n << " native test groups passed\n";
    } catch (const std::exception &e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
