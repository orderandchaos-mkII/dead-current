#include "app.hpp"
#include "facilities.hpp"
#include "locks.hpp"
#include "raid-clock.hpp"
#include "item_art.hpp"
#include "archive.hpp"
#include "field-guide.hpp"
#include "utility-fx.hpp"
#include <chrono>
#include <fstream>
#include <cstdio>
#include <iostream>
namespace dc {
using Op = Action;
using std::to_string;
static string number(float value, int n = 1) {
    char s[48];
    std::snprintf(s, sizeof(s), "%.*f", n, double(value));
    return s;
}
static string label(int i, const Loot &c, WorldState bits) {
    const auto &sites = world(bits).sites;
    if (i < int(sites.size()))
        return sites[i].name;
    if(auto name=c.luggageName())return name;
    return c.type == 1 ? "Body" : "Bag";
}
#ifdef DC_DISTRICT_TRIAL
// A walk has its own copy of the whole simulation, including all nested
// pockets, random streams and the old raid's dialogue state. Never autosave it.
void App::walkTrial(){
    if(page!=Briefing || alive || online || liveRaid)return;
    liveRaid=std::make_unique<Game>(game);
    if(!game.command(id,{Action::Deploy})){
        game=std::move(*liveRaid);
        liveRaid.reset();
        notify("Could not start walk");
        return;
    }
    game.walking=true;
    for(int j=clients;j<actors;j++)game.a[j].hp=0;
    game.invocation={};
    game.switchboard={};
    walkCar=walkView=walkPin=-1;indoors=false;
    game.bits.doors=0x3fff;
    game.bits.unlatched=7;
    debt=0;
}
void App::leaveTrial(){
    if(!liveRaid)return;
    alive=false;
    game=std::move(*liveRaid);
    liveRaid.reset();
    message=0;debt=0;
    v.clearMouth();
    show(Briefing);
}
void App::goTo(Vec pos,float yaw,float pitch,const string &where,float deck){
    if(!standingRoom(pos,deck,game.bits)){notify("Landing blocked");return;}
    auto &actor=me();
    actor.pos=pos;
    actor.deck=deck;
    actor.jump=actor.speed=actor.lean=pack().vy=0;
    actor.vault={};actor.onCover=false;
    pack().portal={};
    actor.pose=0;
    v.yaw=actor.yaw=game.input[id].yaw=yaw;
    v.pitch=actor.pitch=game.input[id].pitch=pitch;
    v.gait.reset(); v.ads=0;
    fire=fired=ads=false;
    scene.lootFocus.index=-1;
    notify(where);
}
void App::visitPin(int n,bool inside){
    if(!game.walking || !alive || page!=Raid)return;
    const auto &stops=trial::layout(game.bits.district).cameras;
    walkPin=(n+int(stops.size()))%int(stops.size());
    const auto &camera=stops[walkPin];
    indoors=inside;
    string label;
    if(game.bits.district!=mapSize::highcross && game.bits.district!=mapSize::blackpine)
        label=string(game.bits.district==2?"K2-":game.bits.district==1?"S":"K")+
            (walkPin<9?"0":"")+to_string(walkPin+1)+"    /    ";
    goTo(inside?camera.inside:camera.street,inside?camera.facing:camera.heading,inside?-.061f:.049f,
        label+(inside?camera.room:camera.place));
}
// A physical standing position and the renderer's ordinary triangle pick.
// Jumping here has no effect on loot state or the player's real profile.
int App::visitCar(int n){
    if(!game.walking || !alive || page!=Raid)return -1;
    const auto &sites=world(game.bits).sites;
    vector<int> cars;
    for(int j=0;j<int(sites.size());++j)if(sites[j].boot())cars.push_back(j);
    int count=int(cars.size());
    if(!count)return -1;
    walkCar=(n%count+count)%count;
    const Site &s=sites[cars[walkCar]];
    Vec dir=s.display()-s;
    float yaw=std::atan2(dir.x,-dir.z);
    float pitch=std::atan2(s.sy+.067f-1.62f-elevation(s,game.bits),dir.len());
    goTo(s,yaw,pitch,string(s.name)+"    /    "+to_string(walkCar+1)+" of "+to_string(count));
    return cars[walkCar];
}
void App::visitView(int n){
    if(!game.walking || !alive || page!=Raid)return;
    const auto &views=trial::layout(game.bits.district).views;
    int count=int(views.size());
    if(!count)return;
    walkView=(n%count+count)%count;
    const auto &s=views[walkView];
    goTo(s.point,s.yaw,s.pitch,string(s.tag)+"    /    "+s.name,s.deck);
}
#endif
void App::save() {
    if(game.walking)return;
    if (online || savePath.empty())
        return;
    Profile profile = user();
    if (alive) {
        profile.gear.clearGear();
        profile.gear.quick = pack().gear.quick;
        profile.xp = pack().xp;
    }
    std::ofstream f(savePath + ".tmp", std::ios::binary);
    bool success = writeProfile(f, profile);
    f.close();
    if (!success || !f || std::rename((savePath + ".tmp").c_str(), savePath.c_str()))
        notify("Could not save local profile");
}
void App::load() {
    if (online)
        return;
    char *dir = SDL_GetPrefPath("Kestrel", mapSize::profile);
    if (!dir) {
        notify("Local storage unavailable");
        return;
    }
    string path=string(dir)+"profile.bin";
    SDL_free(dir);
    loadProfile(path);
}
void App::loadProfile(const string &file) {
    if (online) return;
    savePath=file;
    std::ifstream in(savePath,std::ios::binary);
    if (in && readProfile(in,user())) return;
    in.close();
    user()=Profile{};
    save();
}
void App::show(Page n) {
    // Studio previews are local and cannot leak into the next briefing.
    if(!online && !alive && !game.live() && !mapSize::playable(game.bits.district))
        game.selectDistrict(mapSize::first);
    if(n==RaidMap) {
        if((page!=Base && page!=Briefing && page!=Raid && page!=Help) ||
           v.descent>=0 || (alive && game.held(id)))return;
        mapReturn=page;
        mapView.reset(game.bits.district);
    }
    if(page==RaidMap)mapView.dragging=false;
    if((n==Briefing || n==Closet || n==Bench || n==StashSpace || n==Facilities) && alive)return;
    // The rack addresses sorting-table copies in place. Tidy only when
    // leaving the inventory and bench together so their keys stay stable.
    if ((page==Pack || page==Bench || page==StashSpace) && n!=Pack && n!=Bench && n!=StashSpace && !alive && tableOpen && !closeTable()) {
        // A staged gun can be edited in place. If there is nowhere to put
        // it back, take the player directly to the table to free space.
        if(page==Pack)return;
        n=Pack;
    }
    if(page!=n) {dropTap=watchTap=watchHold=0;showExits=false;waitingForBag=-1;}
    if(page==Closet && n!=Closet)audition(-1);
    if(page==Archive && n!=Archive)stopRecording();
    if(n==Closet && page!=Closet) {
        fitting={};
        fitting.from=page;
        fitting.open(user().wardrobe);
        if(page==Debrief && pack().result>0 && user().wardrobe.latest) {
            const auto unlocked=user().wardrobe.latest;
            fitting.part=wear::partOf(unlocked);
            fitting.look.set(fitting.part,unlocked>>4);
        }
    }
    speaking=false;
    quadrant=-1;
    pointer={};
    if (page == Pack && n != Pack && alive)
        command(Op::Close);
    if (page != n && n != Raid && v.descent<0) chime();
    if (n == Shop && (contract < 0 || contract >= jobCount || jobs[contract].vendor != vendor))
        contract = recommended(vendor);
    benchSpin = benchTilt = 0;
    benchDrag = false;
    if (n == Bench) {
        work={};
        benchSlot=-1;
        benchLarge=false;
        inspection={};
    }
    if(n==StashSpace)confirmShelf=-1;
    if(n==Facilities && page!=Facilities) {
        plant={};
        chooseStation(facility::Service);
        for(const auto &job:user().facilities.batches)
            if(job.ready(facility::now())){plant.tab=PlantView::Jobs;break;}
    }
    if(n==Debrief)showHunts=false;
    if (n == Triage) focusZone = Zone::Auto;
    page = n;
    if(n!=Debrief)v.clearMouth();
    archiveDrag=false;
    if (n==Options) settings.open(*this);
    scroll = marketScroll = tableScroll = jobPage = 0;
    tableOpen=(n==Pack || n==Bench || n==StashSpace) && !alive && user().table.slots();
    tableMiddle=prioritizeBag=false;
    click = false;
    inv = {};
    bagTrail.clear();
    fire = ads = fired = false;
    audio.capture(false);
    if (window)
        SDL_SetWindowRelativeMouseMode(window, n == Raid && focused);
}
void App::command(Op op, int k, int value) {
    dispatch({op, k, value});
}
bool App::dispatch(Command c) {
    if (online) {
        if (net.id < 0 || net.disconnected) {
            notify("Waiting for the district host");
            return false;
        }
        if (alive && !net.storage.ready() && (c.op==Op::Move ||
            c.op==Op::Sort || c.op==Op::Drop || c.op==Op::Take || c.op==Op::Pickup)) {
            notify("Receiving container contents");
            return false;
        }
        if(c.op==Op::Jump && alive && !game.switchboard.carried(id,game.time))
            net.prediction.anticipateJump();
        net.command(c);
        return true;
    }
    if (!game.command(id, c)) {
        if ((c.op != Op::Reload || c.k==1) && c.op != Op::Jump)
            notify(explain(game.problem));
        return false;
    }
    if (!alive) {
        user().placeLegacyCredits();
        const bool coilChanged=c.op==Op::Refit && c.original.parts[coilSlot]!=c.build.parts[coilSlot];
        if(audio.out && (coilChanged || (c.op==Op::Move && isCoil(c.k) &&
           (c.from.place==Place::Mount || c.to.place==Place::Mount || c.to.place==Place::Equip || isFrame(c.target))))) {
            Event fit{};
            fit.kind=Sound::CoilFit;
            fit.tone=coilChanged?windingIndex(c.build.parts[coilSlot]):c.to.place==Place::Store && c.target==None?0:windingIndex(c.k);
            audio.lock();
            auto &m=audio.mixer;
            m.play(m.sampleFor(fit),{0,1,3500,0},.24f);
            audio.unlock();
        }
        if (c.op == Op::Buy || c.op == Op::Sell || c.op == Op::Deliver || c.op == Op::Accept || c.op==Op::Fabricate ||
            c.op==Op::ExpandStash || (c.op>=Op::StartBatch && c.op<=Op::WithdrawParts))
            chime(true);
        if (c.op==Op::Accept) {
            Item note=enclosure[c.k];
            notify(user().canIssue(note) ? "Contract accepted. Collect your copy after clearing a square." :
                   note!=None && user().stash[note] ? string(items[note].name)+" in stash" : string(jobs[c.k].name)+" accepted");
        }
        if (c.op==Op::Issue && scrap(c.k))notify(string(items[c.k].name)+" in stash");
        if (c.op == Op::Deliver) {
            const auto &job=jobs[c.k];
            string label=job.name;
            if(c.k>=3 && c.k<storyCount)
                label=string(traders[job.vendor])+" level "+to_string(traderLevel(job.vendor,user().done));
            if(extraRows(c.k))label+="    /    +"+to_string(extraRows(c.k)*storeWidth)+" cells";
            notify(label+"    /    +"+to_string(job.reward)+" CR");
        }
#ifdef DC_FULL_DISTRICTS
        if (c.op==Op::ExpandStash) notify("Stash expanded to "+to_string(user().stash.capacity())+" cells");
        if (c.op==Op::Fabricate) notify(string(items[recipes[c.k].output].name)+" added to stash");
        if (c.op==Op::StartBatch) notify(string(facility::plans[c.k].name())+" started");
        if (c.op==Op::CollectBatch) notify(string(facility::plans[c.k].name())+(facility::plans[c.k].build()?" installed":" added to stash"));
        if (c.op==Op::Refuel)notify("Marrow cell connected. +6 charge");
        if (c.op==Op::StoreParts)notify("Parts moved to the dry room");
        if (c.op==Op::WithdrawParts)notify(string(items[c.k].name)+" moved to stash");
#endif
        if (c.op == Op::Buy) notify(string(items[c.k].name) + (isAmmo(c.k) ? " "+to_string(stockLot(c.k))+(packAmmo(c.k)?" E":" shells") : "") + " sent to stash");
        save();
    }
    return true;
}
Command App::nearby() const {
    // Use the same visible target for the prompt and F. Revalidate when
    // the key lands, since someone else may have taken it between frames.
    int k=scene.lootFocus.target(game);
    const auto &sites=world(game.bits).sites;
    if(k>=0 && game.reachable(id,k)) {
        if(k>=int(sites.size()) || !sites[k].loose())return {Op::Inspect,k};
        auto find=game.loot[k].find();
        if(find.units)return {Op::Pickup,k,game.round,{},{},0,find.units,find.item};
    }
    const auto &doors = world(game.bits).doors;
    Command best{Op::Close};
    if(game.a[id].deck>1.2f)return best;
    float d = 99;
    Vec pos = game.a[id].pos;
    const auto &player=game.p[id];
    for(int k=0;k<telephoneCount(game.bits);++k)
        if(game.canAnswer(id,k))return {Op::Answer,k};
    if(int k=game.station(id); k>=0)return {Op::Rite,k};
    for (int i=0;i<2;++i)
        if (!(game.conditions.breakers&(1<<i)) && game.canSwitch(id,i)) return {Op::Switchboard,i};
    for (int i=0;i<4;++i)
        if ((game.bonuses()&(1<<i)) && !((player.exits|player.calling)&(1<<i)) &&
            world(game.bits).exits[i].contains(pos)) return {Op::Call,i};
#ifdef DC_FULL_DISTRICTS
    if(const auto *link=trial::link(pos,game.bits.district))
        return {Op::Landing,int(link-trial::layout(game.bits.district).links.data()),game.round};
    for(int i=WorldState::gates;i<int(world(game.bits).barriers().size());++i)
        if(locks::inReach(game,id,i))return {Op::UnlockRoom,i,game.round};
#endif
    for (int i = 0; i < int(doors.size()); i++) {
        float n = dist(pos, doors[i]);
        if (n < 3.5f && n < d) {
            d = n;
            best = {Op::Door, i};
        }
    }
    return best;
}
void App::chime(bool confirm) {
    if (!audio.out) return;
    audio.lock();
    audio.mixer.chime(confirm);
    audio.unlock();
}
void App::event(const SDL_Event &e) {
    if (e.type == SDL_EVENT_QUIT) {
        running = false;
        return;
    }
    if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
        focused = false;
        speaking=false;
        quadrant=-1;
        benchDrag = false;
        fitting.drag=mapView.dragging=click=false;
        benchSpin = benchTilt = 0;
        inv = {};
        modifiers = SDL_KMOD_NONE;
        fire = ads = fired = false;
        audio.capture(false);
        if (page == Raid)
            show(Help);
    }
    if (e.type == SDL_EVENT_WINDOW_FOCUS_GAINED)
        focused = true;
    if (v.descent>=0) {
        if(e.type==SDL_EVENT_KEY_DOWN && e.key.scancode==SDL_SCANCODE_ESCAPE)v.clearMouth();
        return;
    }
    if (e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_KEY_UP)
        modifiers = e.key.mod;
    if (e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
        e.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        int w = int(ui.w), h = int(ui.h);
        if (window) SDL_GetWindowSize(window, &w, &h);
        float x = e.type == SDL_EVENT_MOUSE_MOTION ? e.motion.x : e.button.x,
              y = e.type == SDL_EVENT_MOUSE_MOTION ? e.motion.y : e.button.y;
        mx = int(x * ui.w / std::max(1, w));
        my = int(y * ui.h / std::max(1, h));
    }
    if(page==Closet) {
        dressEvent(e);
        return;
    }
    if(!alive && (page==Base || page==Briefing || page==Debrief) &&
       e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat && (e.key.scancode==SDL_SCANCODE_W || e.key.scancode==SDL_SCANCODE_R)) {
        show(Closet);
        if(e.key.scancode==SDL_SCANCODE_R) {
            // Debrief normally previews the new drop. A direct voice
            // audition must always start from the saved clothing.
            fitting.part=Fitting::Voice;
            fitting.open(user().wardrobe);
        }
        return;
    }
    if (page==RaidMap) {
        mapEvent(e);
        return;
    }
    if (page==Bench && benchKey(e))return;
    if (page == Bench && !work.rack) {
        const auto area=benchViewport();
        if(e.type==SDL_EVENT_MOUSE_WHEEL && area.hit(mx,my)) {
            inspection.magnify(e.wheel.y,(mx-area.x)/area.w-.5f,(my-area.y)/area.h-.5f);
            return;
        }
        if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT &&
            mx >= 52 && mx < ui.w*.56f-16 && my >= 134 && my < 134+benchHeight()) {
            benchDrag = true;
            click = false;
            return;
        }
        if (e.type == SDL_EVENT_MOUSE_BUTTON_UP && e.button.button == SDL_BUTTON_LEFT) benchDrag = false;
        if (e.type == SDL_EVENT_MOUSE_MOTION && benchDrag) {
            if((modifiers & SDL_KMOD_SHIFT) && inspection.zoom>1)
                inspection.pan(e.motion.xrel/area.w,e.motion.yrel/area.h);
            else inspection.turn(.009f*e.motion.xrel,.007f*e.motion.yrel);
            return;
        }
    }
    if (page == Bench && !work.rack && (e.type == SDL_EVENT_KEY_DOWN || e.type == SDL_EVENT_KEY_UP)) {
        int turn = (e.key.scancode == SDL_SCANCODE_D || e.key.scancode == SDL_SCANCODE_RIGHT)
                  -(e.key.scancode == SDL_SCANCODE_A || e.key.scancode == SDL_SCANCODE_LEFT);
        int tilt = (e.key.scancode == SDL_SCANCODE_S || e.key.scancode == SDL_SCANCODE_DOWN)
                  -(e.key.scancode == SDL_SCANCODE_W || e.key.scancode == SDL_SCANCODE_UP);
        if (turn || tilt) {
            int &speed=turn?benchSpin:benchTilt;
            const int direction=turn?turn:tilt;
            if(e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat)speed=direction;
            if(e.type==SDL_EVENT_KEY_UP && direction==speed)speed=0;
            return;
        }
        if(e.type==SDL_EVENT_KEY_DOWN && e.key.scancode==SDL_SCANCODE_HOME) {
            inspection.reset();
            return;
        }
        if(e.type==SDL_EVENT_KEY_DOWN && (e.key.scancode==SDL_SCANCODE_EQUALS || e.key.scancode==SDL_SCANCODE_MINUS)) {
            inspection.magnify(e.key.scancode==SDL_SCANCODE_EQUALS?1:-1);
            return;
        }
        if(e.type==SDL_EVENT_KEY_DOWN && e.key.scancode==SDL_SCANCODE_ESCAPE && benchLarge) {
            benchDrag=benchLarge=false;
            return;
        }
    }
    if (page==FieldGuide) {
        int direction=e.type==SDL_EVENT_MOUSE_WHEEL ? (e.wheel.y<0)-(e.wheel.y>0) : 0;
        if (e.type==SDL_EVENT_KEY_DOWN) {
            auto key=e.key.scancode;
            if (key==SDL_SCANCODE_ESCAPE || key==SDL_SCANCODE_RETURN) { backToFile(); return; }
            if (key==SDL_SCANCODE_LEFT || key==SDL_SCANCODE_UP) direction=-1;
            if (key==SDL_SCANCODE_RIGHT || key==SDL_SCANCODE_DOWN) direction=1;
        }
        if (direction) {
            report=(report+direction+bestiary::count)%bestiary::count;
            chime();
            return;
        }
    }
    if (page == Relay) {
        if (e.type==SDL_EVENT_MOUSE_WHEEL && e.wheel.y) {
            turnLeaf(e.wheel.y>0 ? -1 : 1);
            return;
        }
        if (e.type==SDL_EVENT_KEY_DOWN) {
            auto key=e.key.scancode;
            if (key==SDL_SCANCODE_LEFT || key==SDL_SCANCODE_UP) { turnLeaf(-1); return; }
            if (key==SDL_SCANCODE_RIGHT || key==SDL_SCANCODE_DOWN) { turnLeaf(1); return; }
        }
    }
    if (voiceEvent(e)) return;
    if (page == Archive && archiveEvent(*this,e)) return;
    if (page == Options && settings.event(*this,e)) return;
    if (page == Pack && inventoryEvent(e)) return;
    if (e.type == SDL_EVENT_MOUSE_MOTION && page == Raid && focused) {
        float speed = .0021f * settings.sensitivity / (ads && v.optic ? v.zoom : 1);
        v.yaw = std::remainder(v.yaw + e.motion.xrel * speed, 2 * pi);
        v.pitch = clamp(v.pitch - e.motion.yrel * speed * (settings.invertY ? -1 : 1), -1.43f, 1.43f);
    }
    auto strike=[&]() {
        if (!alive || !focused || game.held(id) || game.switchboard.carried(id,game.time) || me().swing.frame || vaulting())return;
        if(online && net.prediction.winding)return;
        if(dispatch({Op::Melee})) {
            ads=fire=fired=false;
            if(online)net.prediction.anticipate(pack().grip());
        }
    };
    if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        bool down = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        if (page != Raid) {
            if (down && e.button.button == SDL_BUTTON_LEFT)
                click = true;
            return;
        }
        if (down && (e.button.button==SDL_BUTTON_MIDDLE ||
                     (e.button.button==SDL_BUTTON_LEFT && pack().grip()==Grip::Fists))) {
            strike();
            return;
        }
        if (e.button.button == SDL_BUTTON_LEFT) {
            fire = down && !me().swing.frame && !vaulting();
            fired |= fire;
        }
        if (e.button.button == SDL_BUTTON_RIGHT)
            ads = down && pack().grip()!=Grip::Fists && !me().swing.frame && !vaulting();
    }
    auto zoom = [&](float dir) {
        if (v.optic && pack().kit().zoom())
            v.zoom = clamp(v.zoom + dir * .5f, pack().kit().minZoom(), pack().kit().zoom());
    };
    if (e.type == SDL_EVENT_MOUSE_WHEEL) {
        int n = e.wheel.y > 0 ? 1 : -1;
        if (page == Raid && ads)
            zoom(float(n));
        else if (page==Market && mx<ui.w*.5f) marketScroll=std::max(0,marketScroll-n);
        else if (page == Market || page == Bench || page == Pack || page == Shop || page == Facilities)
            scroll = std::max(0, scroll - n);
    }
    if (e.type == SDL_EVENT_KEY_UP && e.key.scancode == SDL_SCANCODE_V)
        audio.capture(false);
    if (e.type != SDL_EVENT_KEY_DOWN || e.key.repeat)
        return;
    auto c = e.key.scancode;
#ifdef DC_DISTRICT_TRIAL
    if(c==SDL_SCANCODE_F5 && (page==Briefing || game.walking)){
        if(game.walking)leaveTrial();else walkTrial();
        return;
    }
    if(game.walking && page==Raid && c>=SDL_SCANCODE_F6 && c<=SDL_SCANCODE_F9){
        bool prev=e.key.mod&SDL_KMOD_SHIFT;
        if(c==SDL_SCANCODE_F6)visitPin((prev&&walkPin<0?0:walkPin)+(prev?-1:1),false);
        else if(c==SDL_SCANCODE_F7)visitPin(std::max(0,walkPin),!indoors);
        else if(c==SDL_SCANCODE_F8)visitCar(prev?std::max(walkCar,0)-1:walkCar+1);
        else visitView(prev?std::max(walkView,0)-1:walkView+1);
        return;
    }
#endif
    if (c == SDL_SCANCODE_F11 && window) {
        SDL_SetWindowFullscreen(window, !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN));
        return;
    }
    if (c == SDL_SCANCODE_F8) {
        v.film = !v.film;
        notify(v.film ? "Film grain on" : "Film grain off");
        return;
    }
    if (c == SDL_SCANCODE_P) {
        showPerf = !showPerf;
        return;
    }
    if(page==StashSpace) {
        if(c==SDL_SCANCODE_ESCAPE || c==SDL_SCANCODE_TAB)show(Pack);
        return;
    }
    if(page==Facilities && facilityKey(c))return;
    if(!alive && page==Base && (c==SDL_SCANCODE_B || c==SDL_SCANCODE_F)) {
        show(c==SDL_SCANCODE_B?Bench:Facilities);
        return;
    }
    if (page==Debrief) {
        if(c==SDL_SCANCODE_H && game.reports[id].huntTotal())showHunts=!showHunts;
        if (c==SDL_SCANCODE_RETURN || c==SDL_SCANCODE_KP_ENTER || c==SDL_SCANCODE_ESCAPE) show(Base);
        else if (c==SDL_SCANCODE_TAB) show(Pack);
        return;
    }
    if (c == SDL_SCANCODE_M && focused) {
        show(RaidMap);
        return;
    }
    if (c == SDL_SCANCODE_ESCAPE) {
        show(page == Raid ? Help : alive ? Raid : Base);
        return;
    }
    if (alive && c == SDL_SCANCODE_X && (page == Raid || page == Triage || page == Pack)) {
        show(page == Triage ? Raid : Triage);
        return;
    }
    if (alive && page == Triage && c >= SDL_SCANCODE_4 && c <= SDL_SCANCODE_0) {
        int slot = c - SDL_SCANCODE_4;
        command(Op::Quick, slot, treatment(pack().gear.quick[slot]) ? int(focusZone) : 0);
        return;
    }
    if (c == SDL_SCANCODE_H) {
        show(page == Help ? (alive ? Raid : Base) : Help);
        return;
    }
    if (c == SDL_SCANCODE_TAB) {
        show(page == Pack ? (alive ? Raid : Base) : Pack);
        return;
    }
    if (!alive && (page == Base || page == Pack || page == Briefing)) {
        if (c == SDL_SCANCODE_RETURN || c == SDL_SCANCODE_KP_ENTER) {
            if (page == Briefing) deploy();
            else show(Briefing);
            return;
        }
        if (c == SDL_SCANCODE_T) {
            visit(recommended());
            return;
        }
        if (page == Briefing && !online) {
            if (c == SDL_SCANCODE_LEFT)
                chooseDistrict(mapSize::cycle(game.bits.district,-1));
            if (c == SDL_SCANCODE_RIGHT)
                chooseDistrict(mapSize::cycle(game.bits.district,1));
            if (c == SDL_SCANCODE_N) game.night = !game.night;
        }
    }
    if ((page == Base || page == Help) && c == SDL_SCANCODE_O) {
        show(Options);
        return;
    }
    if (c==SDL_SCANCODE_O && page==Raid && alive && focused && !game.held(id)) {
        showExits=watchTap>0;
        watchTap=showExits ? 0.f : .38f;
        watchHold=showExits ? 5.f : 3.f;
        return;
    }
    if (page != Raid) {
        if (c == SDL_SCANCODE_F && page == Pack && alive)
            show(Raid);
        return;
    }
    switch (c) {
    case SDL_SCANCODE_Y:
        strike();
        break;
    case SDL_SCANCODE_J:
        if(focused && alive && !game.held(id) && dispatch({Op::Holster}))ads=fire=fired=false;
        break;
    case SDL_SCANCODE_C:
        dropTap=0;
        command(Op::Pose, 1);
        break;
    case SDL_SCANCODE_Z: {
        if(!alive || !focused || game.held(id))break;
        const auto k=pack().gear.wear(Backpack);
        if(!isPack(k))command(Op::Pose,2);
        else if(dropTap>0) {
            dropTap=0;
            moveItem(k,{Place::Wear,Backpack},{Place::Ground});
        } else dropTap=.24f;
    }
        break;
    case SDL_SCANCODE_SPACE:
        dropTap=0;
        command(Op::Jump);
        break;
    case SDL_SCANCODE_R:
        command(Op::Reload,(e.key.mod & SDL_KMOD_SHIFT) ? 1 : 0);
        break;
    case SDL_SCANCODE_L:
        command(Op::Light, 0);
        break;
    case SDL_SCANCODE_G:
        command(Op::Light, 1);
        break;
    case SDL_SCANCODE_F: {
        auto pick = nearby();
#ifdef DC_FULL_DISTRICTS
        if(pick.op==Op::Landing){
            if(dispatch(pick)){
                v.gait.reset(); v.ads=0;
                fire=fired=ads=false;
                scene.lootFocus.index=-1;
                if(!online)notify(trial::layout(game.bits.district).links[pick.k].name);
                chime();
            }
            break;
        }
#endif
        if (pick.op != Op::Close) {
            if (dispatch(pick) && pick.op == Op::Inspect && !game.bags.claimed(pick.k)) {
                // Let the host confirm a placed bag before covering the reveal
                // with a grid, or playing a menu chime over its zipper.
                const auto &sites=world(game.bits).sites;
                if(online && unsigned(pick.k)<sites.size() && sites[pick.k].luggage())
                    waitingForBag=pick.k;
                else show(Pack);
            }
        }
        break;
    }
    case SDL_SCANCODE_1:
    case SDL_SCANCODE_2:
    case SDL_SCANCODE_3:
        command(Op::Select, c - SDL_SCANCODE_1);
        break;
    case SDL_SCANCODE_4:
    case SDL_SCANCODE_5:
    case SDL_SCANCODE_6:
    case SDL_SCANCODE_7:
    case SDL_SCANCODE_8:
    case SDL_SCANCODE_9:
    case SDL_SCANCODE_0:
        command(Op::Quick, c - SDL_SCANCODE_4);
        break;
    case SDL_SCANCODE_B:
        if (pack().kit().zoom())
            v.optic = !v.optic;
        else
            notify("No optic installed");
        break;
    case SDL_SCANCODE_MINUS:
        zoom(-1);
        break;
    case SDL_SCANCODE_EQUALS:
        zoom(1);
        break;
    case SDL_SCANCODE_N:
        audio.setChatMuted(!audio.muteChat);
        notify(audio.muteChat ? "Voice muted" : "Voice enabled");
        break;
    case SDL_SCANCODE_F10:
#if defined(DC_FULL_DISTRICTS) && !defined(DC_WEB)
        if (!online) {
            if (hotReloadDistrict("Manual F10"))
                chime(true);
            else
                notify("No live Studio export found in assets/");
        }
#endif
        break;
    case SDL_SCANCODE_F11:
#if defined(DC_FULL_DISTRICTS) && !defined(DC_WEB)
        if (!online && alive && !liveAssetsDir.empty()) {
            if (game.walking) {
                // Switch from peaceful Walk Mode -> Live Combat Raid!
                Vec savedPos = me().pos;
                float savedYaw = v.yaw, savedPitch = v.pitch;
                game.walking = false;
                if (game.command(id, {Action::Deploy})) {
                    me().pos = savedPos;
                    v.yaw = me().yaw = savedYaw;
                    v.pitch = me().pitch = savedPitch;
                    show(Raid);
                    notify("LIVE COMBAT RAID  (AI ACTIVE)");
                    chime(true);
                }
            } else {
                // Switch from Combat Raid -> Peaceful Level Walk Mode!
                game.walking = true;
                for (int j = clients; j < actors; ++j) game.a[j].hp = 0;
                game.invocation = {};
                game.switchboard = {};
                game.bits.doors = 0x3fff;
                notify("PEACEFUL WALK MODE  (NO AI  ·  ALL DOORS OPEN)");
                chime(true);
            }
        }
#endif
        break;
    case SDL_SCANCODE_V:
        if (!online)
            notify("Proximity voice is available in shared raids");
        else if (!focused || net.disconnected || !audio.capture(true)) {
            audio.capture(false);
            notify("Microphone unavailable");
        }
        break;
    default:
        break;
    }
}
void App::update(float dt, int observer) {
#if defined(DC_FULL_DISTRICTS) && !defined(DC_WEB)
    if (!online) pollLiveReload(dt);
#endif
    // The final slide must still run after the last living player dies
    // and the simulation has stopped advancing its raid clock.
    if(v.descent>=0 && (page!=Debrief || !v.finalBite(game,id)))v.clearMouth();
    if(v.descent>=0) {
        v.descent+=dt*60;
        if(v.descent>=Haunting::swallow)v.clearMouth();
    }
    // Defer a lone Z just long enough to distinguish a pack drop. A double
    // tap never sends prone to the server or dips the view through cover.
    if(dropTap>0 && (dropTap=std::max(0.f,dropTap-dt))==0 && page==Raid && focused &&
       alive && !game.held(id))command(Op::Pose,2);
    watchTap=std::max(0.f,watchTap-dt);
    watchHold=std::max(0.f,watchHold-dt);
    if(!watchHold)showExits=false;
    const RaidClock previousTime(game.time);
    const int previousFound=alive?pack().found:0;
    if(page==Bench && focused) {
        inspection.turn(benchSpin*dt*2.35f,benchTilt*dt*1.75f);
        inspection.advance(dt);
    }
    if (online) {
        net.since += dt;
        const bool ambush=game.bags.active();
        net.poll(game, audio);
        if (net.id >= 0)
            id = net.id;
        if (net.refused) {
            waitingForBag=-1;
            notify(explain(net.problem));
            net.refused = false;
        }
        if(!ambush && game.bags.active() && game.bags.opener==id && page==Pack)show(Raid);
        if(waitingForBag>=0) {
            if(!alive || !game.reachable(id,waitingForBag) || net.disconnected)waitingForBag=-1;
            else if(pack().opened==waitingForBag && page==Raid)show(Pack);
        }
        if (net.disconnected) {
            audio.capture(false);
            notify(net.incompatible ? "Different build or voice bank on the host." :
                   "Host disconnected. Restart to reconnect.");
        }
    }
    if (alive && me().hp > 0) {
        if (game.switchboard.carried(id,game.time) || me().swing.frame || vaulting() ||
            (online && net.prediction.winding) || pack().grip()==Grip::Fists)
            ads=fire=fired=false;
        if (game.held(id) || me().heave) {
            ads=fire=fired=speaking=false;
            if (page==Pack || page==Triage || page==RaidMap) show(Raid);
        }
        const bool *keys = SDL_GetKeyboardState(nullptr);
        auto key = [&](SDL_Scancode k) { return page == Raid && focused && keys && keys[k]; };
        if(!speaking)v.yaw += dt * 1.9f * (key(SDL_SCANCODE_RIGHT) - key(SDL_SCANCODE_LEFT));
        if(!speaking)v.pitch = clamp(v.pitch + dt * (key(SDL_SCANCODE_UP) - key(SDL_SCANCODE_DOWN)), -1.43f, 1.43f);
        Input in{v.yaw,
                 v.pitch,
                 int8_t(key(SDL_SCANCODE_D) - key(SDL_SCANCODE_A)),
                 int8_t(key(SDL_SCANCODE_W) - key(SDL_SCANCODE_S)),
                 int8_t(key(SDL_SCANCODE_E) - key(SDL_SCANCODE_Q)),
                 uint8_t(key(SDL_SCANCODE_LSHIFT) || key(SDL_SCANCODE_RSHIFT)),
                 uint8_t(ads),
                 uint8_t(fire || fired)};
        controls=in;
        if (online) {
            if (net.prediction.sample(in, game.bits, dt) || fired) {
                net.sendInput(in);
                fired = false;
            }
            net.voice(audio);
        } else {
            debt += dt;
            game.input[id] = in;
            while (debt >= tick) {
                game.step();
                debt -= tick;
                fired = false;
            }
        }
        if(online && net.prediction.valid)
            v.gait.update(net.prediction.actor,net.prediction.player,in,v.yaw,dt,game.held(id),
                          net.prediction.actor.floor(game.bits));
        else v.gait.update(me(),pack(),in,v.yaw,dt,game.held(id),me().floor(game.bits));
        v.ads=pack().kit().raise(v.ads,ads && !pack().reload && !pack().holstered && !me().swing.frame &&
                                       !me().vault.active() && !me().heave && !game.held(id),dt);
        if (pack().hitTick && game.time+1>=pack().hitTick) {
            const float since=(game.time+1-pack().hitTick)*tick;
            const float flash=(.44f+.56f*std::min(1.f,pack().impact/25.f))*std::exp(-3.15f*since);
            v.hurt=std::max(v.hurt,flash);
        }
    }
    if (alive && !game.walking && me().hp>0 && RaidClock(game.time).crossed(previousTime)) chime(true);
    // A combat objective has no container panel to confirm that it counted.
    if(alive && me().hp>0 && pack().found!=previousFound) {
        const int completed=pack().found & ~previousFound;
        for(int j=0;j<jobCount;++j)if((completed&(1<<j)) && combatJob(jobs[j])) {
            notify(string(jobs[j].name)+"    /    Extract to finish");
            break;
        }
    }
    if ((me().hp > 0) != alive) {
        alive = me().hp > 0;
#ifdef DC_DISTRICT_TRIAL
        if(!alive && game.walking){leaveTrial();return;}
#endif
        if (alive) {
            v.clearMouth();
            v.yaw = me().yaw;
            v.gait.reset();
            v.pitch = v.ads = v.hurt = 0;
            lastArm = -1;
            v.optic = pack().kit().zoom() > 0;
            v.zoom = 2;
            show(Raid);
            voiceRest=0;
            message=0;
        } else {
            message=0;
            if(pack().result && game.reports[id].outcome==End::Consumed) {
                v.gripAtDeath=float(std::max(0,game.haunt.swallowAt-Haunting::bite));
                v.descent=0;
                v.flash=v.hurt=v.ads=0;
            }
            show(pack().result && game.reports[id].outcome!=End::Live ? Debrief : Base);
        }
        save();
    }
    if (alive && (lastArm != pack().gear.active || lastOptic != pack().kit().parts[0])) {
        if(lastArm!=pack().gear.active)v.ads=0;
        lastArm = pack().gear.active;
        lastOptic = pack().kit().parts[0];
        v.optic = pack().kit().zoom() > 0;
        v.zoom = std::max(2.f,pack().kit().minZoom());
        if (pack().kit().frame == None) ads = false;
    }
    if (alive && v.optic)
        v.zoom = clamp(v.zoom,pack().kit().minZoom(),pack().kit().zoom());
    v.menu = !alive;
    v.time += dt;
    v.flash = std::max(0.f, v.flash - dt * 3.9f);
    v.flare = std::max(0.f, v.flare - dt * 8);
    v.hit -= dt;
    v.hurt = std::max(0.f, v.hurt - dt * 1.8f);
    // A local firing study may listen from a spare camera while the
    // operator keeps the same controls, inventory and shot simulation.
    const int viewer=!online && observer>=0 && observer<clients ? observer : id;
    if (alive || v.descent>=0) {
        Actor listener = game.a[viewer];
        if(viewer==id) listener.yaw = v.yaw;
        // Decode on the game thread before excluding the SDL audio callback.
        for (const auto &e:game.events) {
            if (e.kind!=Sound::Dialogue || !dialogue::valid(e))continue;
            if (e.recording && (!game.cast || !game.cast->matches(e)))continue;
#ifndef DC_WEB
            if (logVoices) {
                const auto *clip=!game.cast ? nullptr : e.bearing ?
                    game.cast->action(e.take,e.bearing) : game.cast->find(e.recording);
                const auto &line=dialogue::take(e);
                std::clog<<"[voice] tick "<<game.time<<" actor "<<int(e.who)<<" role "<<int(e.take)
                    <<" "<<(clip ? clip->id.c_str() : line.cue)<<" @ "<<e.pos.x<<","<<e.pos.z
                    <<(e.swallowed?" / Undertide":"")<<" / "<<(clip ? clip->words.c_str() : line.words)<<"\n";
            }
#endif
            if (e.who!=id && dist(e.pos,listener.pos)>=dialogue::reach(e))continue;
            if (e.bearing)audio.mixer.fieldClip(e);
            else if (e.recording)audio.mixer.prepare(e.recording);
        }
        audio.lock();
        audio.mixer.followCast(game,true);
        audio.mixer.ambience(listener, game.p[viewer], game.time, viewer, game.bits, game.switchboard,&game);
        for (auto e : game.events) {
            if (e.who==id && dialogue::valid(e)) {
                auto clip=!game.cast ? nullptr : e.bearing ?
                    game.cast->action(e.take,e.bearing) : game.cast->find(e.recording);
                voiceRest=game.time+(clip?clip->ticks():dialogue::take(e).ticks())+26;
            }
            if (e.kind==Sound::Contact && e.who==id && e.hit)v.hit=.12f;
            if (e.kind == Sound::Pulse && e.who == id) {
                v.flare = 1;
                if (e.hit)
                    v.hit = .16f;
            }
            audio.mixer.sound(e, listener, viewer, game.bits,game.time);
        }
        audio.mixer.impactsFor(game,listener,viewer);
        audio.mixer.debris(listener,game.bits,scene.airFx);
        audio.unlock();
    }
    if (!alive && v.descent<0 && audio.out) {
        // The safehouse is indoors. Keep rain behind the glass, with the hum
        // of the receiver in the foreground, independent of the last raid.
        audio.lock();
        audio.mixer.followCast(game,false);
        audio.mixer.stopLocal();
        audio.mixer.stormAudio.leaveRaid();
        audio.mixer.insideRoom = true;
        audio.mixer.targetGust = .35f + .09f * std::sin(v.time * .33f);
        audio.mixer.targetRain=audio.mixer.targetGust;
        audio.mixer.targetCrosswind=audio.mixer.targetAurora=0;
        audio.mixer.targetHum = .014f;
        audio.unlock();
    }
    scene.updateEffects(game, dt, viewer);
    game.events.clear();
    game.effects.clear();
    message -= dt;
    settings.update(*this, dt);
}
bool App::button(float x, float y, float w, const string &s, bool primary, float h) {
    bool over = mx >= x && mx < x + w && my >= y && my < y + h;
    Color bg = primary ? (over ? gold : orange)
               : over  ? Color{.13f, .24f, .25f}
                       : Color{.071f, .124f, .14f};
    ui.rect(x, y, w, h, bg, .98f);
    ui.rect(x, y + h - 1, w, 1, over ? mint : gray, over ? 1 : .32f);
    ui.text(x + w / 2, y + h * .5f - 8, s, primary ? 16 : 14, primary ? ink : over ? mint : white, .5f);
    if (over && click) {
        click = false;
        return true;
    }
    return false;
}
void App::help() {
    const char *rows[][2] = {{"W A S D", "Move"},
                             {"MOUSE   /   J", "Look / holster or draw"},
                             {"SHIFT   /   SPACE", "Sprint / jump. Forward to vault."},
                             {"C   /   Z", "Crouch / prone. Repeat to stand."},
                             {"Q   /   E", "Lean left / right"},
                             {"LEFT   /   RIGHT CLICK", "Fire / aim down sights"},
                             {"B   /   WHEEL", "Sights / zoom"},
                             {"MIDDLE CLICK   /   Y", "Melee. Left click with fists."},
                             {"R   /   SHIFT + R", "Reload / switch pack or shell"},
                             {"F   /   TAB   /   X", "Interact / pack / health"},
                             {"1   2   3   /   4 - 0", "Pistol, sling, back / quick use"},
                             {"L  /  G  /  M  /  H", "Torch / night vision / map / help"},
                             {"T   /   V   /   N", "Voice wheel / speak / mute chat"},
                             {"P   /   F11", "Performance / fullscreen"},
                             {"ESC", "Release mouse / return"},
                             {"O   /   O O", "Timer / extracts and closing times"}};
    float half = ui.w * .5f;
    for (int i = 0; i < int(std::size(rows)); i++) {
        float x = 55 + (i / 8) * half, y = 128 + (i % 8) * 44;
        ui.text(x, y, rows[i][0], 13, mint);
        ui.text(x + 173, y, rows[i][1], 14);
        ui.rect(x, y + 30, half - 98, 1, gray, .23f);
    }
    ui.text(
        55, 495,
        "F   Search     Ctrl-click   Transfer     Ctrl-drag   Split stack     Alt-click   Equip     Drag + R   Rotate",
        16, gray);
    ui.text(55, 526,
            "4-0 over a pocket or rig supply   Bind       Double-click   Open       Right-click   Actions",
            16, gray);
    ui.text(55, 555, "Aim at loot and press F.    Middle click   Inspect     Shift-click   Sorting table     Z Z   Drop backpack",15,gray);
    ui.text(270,598,"Hold T, point and release to call. Centre cancels. Nearby enemies can hear you.",14,mint);
    if (!alive)ui.text(55,598,"W at base    Character",14,mint);
    if (alive && button(55, 587, 192, "ABANDON RAID"))
        show(Leave);
}
void App::market() {
    const float x=ui.w*.5f, left=52, width=x-left-20;
    const int shown=9;
    auto &stash=user().stash;
    int rows=0;
    for(int k=0;k<Count;k++) rows+=k!=Credits && stash[k]!=0;
    scroll=clamp(scroll,0,std::max(0,rows-shown));
    marketScroll=clamp(marketScroll,0,std::max(0,int(game.orders.size())-shown));
    auto column=[&](float at,const char *title,int count,int offset) {
        ui.rect(at,100,width,47,ink,.83f);
        ui.text(at+13,115,title,16,mint);
        if (count) ui.text(at+width-14,116,to_string(offset+1)+" - "+to_string(std::min(count,offset+shown))+
                           "    /    "+to_string(count),13,gray,1);
        if (count>shown) {
            ui.rect(at+width+5,163,3,368,gray,.14f);
            ui.rect(at+width+5,163+368.f*offset/count,3,368.f*shown/count,mint,.65f);
        }
    };
    auto fit=[&](float at,float y,const string &s,float w,float h=15.f) {
        ui.text(at,y,s,std::min(h,w/std::max(.01f,ui.measure(s,1))));
    };
    column(left,"PLAYER LISTINGS",int(game.orders.size()),marketScroll);
    column(x,"SELL FROM STASH",rows,scroll);
    Kit hovered;
    auto row=[&](float at,float y,Item k,const string &label,float span,const Kit &kit) {
        const float extra=isFrame(k)?33.f:0.f, tx=at+48+extra;
        span-=extra;
        ui.icon(k,at+5,y,35+extra,33,false,1,kit);
        if (kit.frame==None) {
            fit(tx,y+8,label,span);
            return;
        }
        fit(tx,y,label,span,14);
        string summary=kitLabel(kit);
        if (mx>=at && mx<at+width && my>=y-2 && my<y+35)
            hovered=kit;
        if (ui.measure(summary,11)>span)
            summary=to_string(kit.shots())+"/"+to_string(kit.fullShots())+" SHOTS   /   "+to_string(kit.fitted())+" MODS";
        ui.text(tx,y+18,summary,std::min(11.f,span/std::max(.01f,ui.measure(summary,1))),mint);
    };
    if (game.orders.empty())
        ui.text(left+12,183,"The board is quiet. List the first item.",15,gray);
    for (int i=marketScroll;i<std::min(int(game.orders.size()),marketScroll+shown);i++) {
        const auto &o=game.orders[i];
        const float y=164+41*(i-marketScroll);
        ui.rect(left,y-2,width,37,{.06f,.10f,.13f},.92f);
        string label=items[o.item].name;
        if (isStackable(o.item)) label+="   x"+to_string(o.quantity);
        if (isArmour(o.item)) label+="   "+to_string(100-o.loss)+"%";
        row(left,y,o.item,label,width-211,o.kit);
        const bool mine=o.seller==id;
        ui.text(left+width-123,y+8,to_string(o.price)+" CR",14,mine?mint:user().stash[Credits]<o.price?orange:white,1);
        if (button(left+width-107,y,102,mine?"CANCEL":"BUY",false,32)) {
            command(mine ? Op::Cancel : Op::Purchase,o.id);
            return;
        }
    }
    int count=0;
    for (int k=0;k<Count;k++) if (k!=Credits && stash[k]) {
        const int j=count++-scroll;
        if (j<0 || j>=shown) continue;
        const float y=164+41*j;
        ui.rect(x,y-2,width,37,{.06f,.10f,.13f},.92f);
        Kit kit;
        uint32_t copy=0;
        uint8_t quantity=0;
        string caption=items[k].name;
        int copies=isStackable(k)?stash.stackCount(Item(k)):stash[k];
        const float action=x+width-122;
        const bool selectable=isArmour(k)||isStackable(k)||isFrame(k);
        const bool many=selectable && copies>1;
        if (selectable) {
            auto &pick=isStackable(k)?listingStack[k]:listingCopy[k-Shell];
            if (pick>=copies) pick=0;
            if (many) {
                if (button(action-119,y,25,"<",false,31)) pick=uint16_t((pick+copies-1)%copies);
                if (button(action-33,y,25,">",false,31)) pick=uint16_t((pick+1)%copies);
                ui.text(action-64,y+8,to_string(pick+1)+"/"+to_string(copies),12,gray,.5f);
            }
            if (isStackable(k)) {
                int index=0;
                for (int cell=0;cell<storeSize;cell++) if (stash.stackAt(cell)==k && index++==pick) {
                    copy=uint32_t(cell+1);
                    quantity=uint8_t(stash.unitsAt(cell));
                    break;
                }
                if (!quantity) continue;
                caption+="   x"+to_string(quantity);
            } else {
                copy=pick;
                auto key=Pockets::storeKey(Item(k),copy);
                if (isFrame(k)) kit=user().stored.kitAt(key);
                else caption+="   "+to_string(100-user().stored.lossAt(key))+"%";
            }
        } else if (copies>1) caption+="   ("+to_string(copies)+" held)";
        row(x,y,Item(k),caption,action-x-(many?174:60),kit);
        const bool pack=holdsItems(k);
        int empty=pack ? user().stored.emptyCopy(stash,Item(k)) : 0;
        if (!items[k].value || empty<0)
            ui.text(action+57,y+10,!items[k].value?"FREE ISSUE":"UNPACK FIRST",13,gray,.5f);
        else if (button(action,y,117,pack?"LIST EMPTY":kit.fitted()?"LIST KIT":"LIST",false,32)) {
            if (pack) copy=uint32_t(empty);
            dispatch({Op::List,k,ask,{Place::Store,k,copy},{},0,quantity});
        }
    }
    if (hovered.frame==None) {
        ui.text(left,557,"Prices include all fitted mods and unused ammo.",14,mint);
        ui.text(left,582,"Scroll each list separately. Offers expire on disconnect.",13,gray);
    } else {
        ui.rect(left,549,width,62,ink,.82f);
        ui.icon(hovered.frame,left,549,118,62,false,1,hovered);
        ui.text(left+130,556,items[hovered.frame].name,16,white);
        ui.text(left+width-12,559,"COMPLETE KIT",12,mint,1);
        fit(left+130,583,kitLabel(hovered),width-142,14);
    }
    ui.rect(x,549,width,62,ink,.82f);
    ui.text(x+12,572,"TOTAL PRICE",14,gray);
    if (button(x+width-242,560,53,"-",false,40)) ask=std::max(1,ask-5);
    ui.text(x+width-126,571,to_string(ask)+" CR",17,white,.5f);
    if (button(x+width-64,560,53,"+",false,40)) ask=std::min(99999,ask+5);
}
void App::panel() {
    const char *names[] = {"", "", "DEPLOYMENT", "FIELD MANUAL", "WORKBENCH",
                           "TRADERS", "EXCHANGE", "INVENTORY", "ABANDON RAID?", "SETTINGS"};
    ui.rect(0,0,ui.w,720,{.016f,.022f,.046f},.88f);
    for (int j = 0; j < 3; j++) ui.rect(52+7*j,31,4,23,orange);
    ui.text(86,26,names[page],29);
    if (!alive) ui.text(ui.w-52,34,to_string(user().stash[Credits])+" CR",16,mint,1);
    ui.rect(52,72,ui.w-104,1,gray,.39f);
    switch (page) {
    case Briefing:
        briefing();
        break;
    case Help:
        help();
        break;
    case Bench:
        bench();
        break;
    case Shop:
        trade();
        break;
    case Market:
        market();
        break;
    case Pack:
        inventory();
        break;
    case Leave:
        ui.text(55, 213, "Leaving now loses all gear carried into this raid.", 22);
        if (button(55, 292, 200, "CONFIRM LOSS", true))
            command(Op::Abandon);
        break;
    default:
        break;
    }
}
void App::hud() {
    float w = ui.w, c = w / 2;
    auto &b = pack();
    auto &a = me();
    const auto n = nearby();
    raidInstruments(n.op);
    string prompt;
    // The marked apron is safe to wait on outside the red centre.
    // Keep a runner's own timer separate from a teammate's visible field.
    const auto &portal=b.portal;
    bool otherField=false, lockedGate=false;
    if(!game.walking && !portal.ticks) {
        for(int k=0;k<4;k++) {
            if(!world(game.bits).exits[k].contains(a.pos))continue;
            const auto visible=game.field(k,id);
            otherField=visible.ticks && !visible.open() &&
                dist(game.aperture(k),a.pos)<Portal::danger(k)+.35f;
            lockedGate=!((b.exits|b.calling|game.bonuses())&(1<<k));
        }
    }
    if(otherField){
        ui.rect(c-148,435,296,40,ink,.94f);
        ui.text(c,447,"STEP BACK   /   LIVE CURRENT",16,pink,.5f);
    }
    else if (portal.ticks || portal.collapse){
        const bool open=portal.open(), failed=!portal.ticks;
        const auto centre=game.aperture(portal.station);
        const float r=Portal::danger(portal.station);
        const bool close=!open && !failed && dist(a.pos,centre)<r+.17f;
        const auto tint=failed?gray:open?mint:close?pink:gold;
        string action;
        if(failed)action="FIELD LOST   /   CHARGE RESET";
        else if(open) {
            if(a.pose) action="STAND TO JUMP THROUGH";
            else if(b.stam<20)action="REST BEFORE JUMPING";
            else action="SPACE    JUMP THROUGH THE PORTAL";
        } else if(close) action="STEP BACK   /   LIVE CURRENT";
        else action="HOLD OUTSIDE THE RED RING";
        ui.rect(c-165,427,330,58,ink,.91f);
        ui.rect(c-165,427,3,58,tint);
        const string status=failed?"RETURN ARRAY":open?"PORTAL OPEN":
            "CHARGING   /   "+number(std::ceil((Portal::duration-portal.ticks)/6.f)/10.f)+" s";
        ui.text(c,433,status,13,tint,.5f);
        ui.text(c,452,action,14,white,.5f);
        ui.rect(c-145,475,290,3,steel);
        if(portal.ticks)ui.rect(c-145,475,290*portal.fraction(),3,tint);
    }
    else if (n.op==Op::Answer) prompt=game.switchboard.lines[n.k].connected() ? "F    Hang up" : "F    Answer";
    else if (n.op==Op::Rite) prompt=game.rite.owner==id ? "" : "F    Touch";
    else if (n.op == Op::Switchboard) prompt="F    Throw switch";
    else if (n.op == Op::Call) prompt="F    Call "+string(world(game.bits).exits[n.k].name);
    else if (n.op == Op::Door)
        prompt = open(game.bits, n.k) ? "F    Close door" : "F    Open door";
#ifdef DC_FULL_DISTRICTS
    else if(n.op==Op::UnlockRoom) {
        const auto &r=*locks::forDoor(game.bits,n.k);
        const bool ready=locks::carrying(game,id,r.key);
        ui.rect(c-154,431,308,53,ink,.94f);
        ui.rect(c-154,431,3,53,ready?mint:orange);
        ui.icon(r.key,c-145,436,43,42);
        ui.text(c-92,439,string(ready?"F    Unlock  /  ":"Locked  /  ")+items[r.key].name,16,ready?mint:orange);
        ui.text(c-92,460,string(r.address)+"   "+r.title,13,gray);
    }
#endif
    else if (n.op==Op::Pickup) {
        ui.rect(c-146,431,292,53,ink,.93f);
        ui.rect(c-146,431,3,53,itemColour(n.target));
        ui.icon(n.target,c-136,436,43,42);
        string units=n.quantity>1 ? "  x"+to_string(n.quantity) : "";
        ui.text(c-83,439,"F    Take "+string(items[n.target].name)+units,16,mint);
        ui.text(c-83,461,world(game.bits).sites[n.k].name,12,gray);
    }
    else if (n.op == Op::Inspect)
        prompt = "F    " + label(n.k, game.loot[n.k],game.bits) + (game.loot[n.k].stocked() ? "" : "   (empty)");
#ifdef DC_FULL_DISTRICTS
    else if(n.op==Op::Landing)prompt=string("F    ")+trial::layout(game.bits.district).links[n.k].name;
#endif
#ifdef DC_DISTRICT_TRIAL
    if(game.walking){
        ui.rect(w-262,24,230,79,ink,.75f);
        ui.rect(w-262,24,3,79,mint);
        ui.text(w-248,33,"WALK    /    F5   RETURN",14,mint);
        ui.text(w-248,56,"F6   NEXT     F7   IN / OUT",13,white);
        ui.text(w-248,76,"F8   BOOT     F9   SIGHTLINE",13,white);
    }
#endif
#if defined(DC_FULL_DISTRICTS) && !defined(DC_WEB)
    if (game.walking) {
        ui.rect(w - 318, 24, 286, 56, ink, .76f);
        ui.rect(w - 318, 24, 3, 56, mint);
        ui.text(w - 304, 32, "LIVE STUDIO WALK   ·   NO AI", 13, mint);
        ui.text(w - 304, 54, "F10 RELOAD    ·    F11 TOGGLE AI", 12, white);
    }
#endif
    if(lockedGate && !otherField && !portal.collapse && prompt.empty() && n.op==Op::Close)
        prompt="OFFLINE   /   O O    EXITS";
    // Only offer a crossing on a deliberate approach. The same first
    // movement tick decides the hint and the jump, including air control.
    const bool predict=online && net.prediction.valid;
    const auto &runner=predict?net.prediction.actor:a;
    const auto &packState=predict?net.prediction.player:b;
    if(prompt.empty() && n.op==Op::Close && !portal.ticks && !portal.collapse &&
       !otherField && controls.z>0 && !controls.ads && !controls.fire &&
       !game.switchboard.carried(id,game.time) && !runner.onCover && packState.canJump(runner)) {
        auto preview=runner;
        auto kit=packState;
        kit.launchJump(kit.health.jumpScale());
        movement(preview,kit,controls,game.bits);
        if(preview.vault.hands()) {
            ui.rect(c-76,438,152,30,ink,.82f);
            ui.text(c,446,preview.vault.climb()?"SPACE    Climb":"SPACE    Vault",14,mint,.5f);
        }
    }
    if (!prompt.empty()) {
        ui.rect(c - 135, 435, 270, 40, ink, .9f);
        ui.text(c, 447, prompt, 16, mint, .5f);
    }
}
void App::draw() {
    if(v.descent>=0)return;
    if (page == Raid) {
        if (game.held(id)) return;
        hud();
        if(speaking)voiceWheel();
    } else if(page==RaidMap) raidMap();
    else if(page==Debrief) debrief();
    else if(page==StashSpace)stashSpace();
    else if(page==Facilities)facilityPage();
    else if(page==Closet)dressing();
    else if (page == Pack)
        inventory();
    else if (page == Triage)
        triage();
    else if (page == Options)
        settings.draw(*this);
    else if (page == FieldGuide)
        fieldGuide();
    else if (page == Relay)
        relayLog();
    else if (page == Archive)
        archive();
    else if (page == Base)
        base();
    else {
        auto previous = page;
        panel();
        if (previous == page) footer();
    }
    if (alive && !game.walking && (page==RaidMap || watchHold>0 || RaidClock(game.time).urgent())) raidClock();
    if (message > 0 && !speaking) {
        float y = page == Raid ? 125 : page == Pack ? 579 : 5, width = ui.measure(msg, 15) + 32;
        ui.rect((ui.w - width) * .5f, y, width, 32, ink, .94f);
        ui.text(ui.w / 2, y + 8, msg, 15, mint, .5f);
    }
    if (showPerf && (page == Raid || page == Base)) {
        float x = page==Raid ? 32 : ui.w - 328;
        float y = page==Raid ? 211 : 109;
        ui.rect(x, y, 302, 96, ink, .9f);
        ui.text(x + 14, y + 11,
                to_string(scene.width) + " x " + to_string(scene.height) + "    /    " + number(fps, 0) +
                    " fps",
                15, mint);
        ui.text(x + 14, y + 38, "p95 " + number(p95) + " ms    /    " + to_string(scene.draws) + " draws", 14);
        ui.text(x + 14, y + 63,
                to_string(scene.tris) + " tris   /   " +
                    (online && net.peer ? to_string(net.peer->roundTripTime) + " ms RTT" : "60 Hz local"),
                14);
    }
    click = false;
    ui.flush();
}
#if defined(DC_FULL_DISTRICTS) && !defined(DC_WEB)
namespace {
bool readRevFile(const string &path, uint64_t &revOut, string &mapOut) {
    std::ifstream in(path);
    if (!in) return false;
    string line;
    if (!std::getline(in, line)) return false;
    unsigned long long rev = 0;
    if (std::sscanf(line.c_str(), "rev=%llu", &rev) != 1 || rev == 0) return false;
    revOut = uint64_t(rev);
    auto mp = line.find("map=");
    mapOut = mp != string::npos ? line.substr(mp + 4) : "Kestrel II";
    while (!mapOut.empty() && (mapOut.back() == '\r' || mapOut.back() == '\n' || mapOut.back() == ' '))
        mapOut.pop_back();
    return true;
}
bool readTeleportFile(const string &path, uint64_t &revOut, Vec &posOut, float &yawOut, float &pitchOut) {
    std::ifstream in(path);
    if (!in) return false;
    string line;
    if (!std::getline(in, line)) return false;
    unsigned long long rev = 0;
    float x = 0, z = 0, yaw = 0, pitch = 0;
    if (std::sscanf(line.c_str(), "rev=%llu x=%f z=%f yaw=%f pitch=%f", &rev, &x, &z, &yaw, &pitch) != 5 || rev == 0)
        return false;
    revOut = uint64_t(rev);
    posOut = {x, z};
    yawOut = yaw;
    pitchOut = pitch;
    return true;
}
Vec nearestWalkableSpot(Vec target, WorldState bits, float maxRad = 14.f) {
    if (!blocked(target, bits, .42f)) return target;
    constexpr float step = .45f;
    const int rings = int(maxRad / step);
    for (int r = 1; r <= rings; ++r) {
        const float rad = r * step;
        const int steps = std::max(12, r * 12);
        for (int k = 0; k < steps; ++k) {
            const float ang = k * (2.f * pi / steps);
            Vec cand{target.x + std::cos(ang) * rad, target.z + std::sin(ang) * rad};
            if (!blocked(cand, bits, .42f)) return cand;
        }
    }
    return target;
}
} // namespace

void App::initLiveHotReload(const string &assets) {
    // Network matches use the same baked layout on every machine.
    if (online) return;
    liveAssetsDir = assets;
    string mapName;
    readRevFile(liveAssetsDir + "kestrel2.rev", liveRev, mapName);
    Vec tp{};
    float ty = 0, tpitch = 0;
    readTeleportFile(liveAssetsDir + "kestrel2.teleport", liveTeleportRev, tp, ty, tpitch);
    studio::Bundle next;
    if (next.load(assets,liveRev) && trial::loadLiveLayout(2,next.layout)) {
        scene.studioMesh=std::move(next.mesh);
        utility::reset(2);
    } else liveRev=0;
}

void App::enterLivePlay(bool walkOnly, bool useTeleport) {
    // Slot 2 is reserved for the studio's local, validated import. It
    // cannot be selected through the district picker or on a server.
    if(online || game.live() || !liveRev || !scene.studioMesh.get()){
        notify("Publish a district from World Studio first.");
        return;
    }
    game.bits.district=2;
    game.reset();
    if (game.command(id, {Action::Deploy})) {
        alive = true;
        show(Raid);
        if (walkOnly) {
            game.walking = true;
            for (int j = clients; j < actors; ++j) game.a[j].hp = 0;
            game.invocation = {};
            game.switchboard = {};
            game.bits.doors = 0x3fff;
        }
        if (useTeleport && !liveAssetsDir.empty()) {
            uint64_t tpRev = 0;
            Vec tpPos{};
            float tpYaw = 0, tpPitch = 0;
            if (readTeleportFile(liveAssetsDir + "kestrel2.teleport", tpRev, tpPos, tpYaw, tpPitch)) {
                liveTeleportRev = tpRev;
                me().pos = nearestWalkableSpot(tpPos, game.bits, 14.f);
                v.yaw = me().yaw = game.input[id].yaw = tpYaw;
                v.pitch = me().pitch = game.input[id].pitch = clamp(tpPitch, -1.35f, 1.35f);
            }
        }
        notify(walkOnly ? "LIVE WALK MODE  ·  F10 RELOAD  ·  F11 AI" : "LIVE PLAY MODE  ·  F10 RELOAD  ·  F11 WALK");
    }
}

bool App::hotReloadDistrict(const string &label) {
    if (liveAssetsDir.empty()) return false;
    const auto t0 = std::chrono::steady_clock::now();
    uint64_t nextRev=0;
    string mapName;
    readRevFile(liveAssetsDir+"kestrel2.rev",nextRev,mapName);
    studio::Bundle next;
    if (!next.load(liveAssetsDir,nextRev) || !trial::loadLiveLayout(2,next.layout)) return false;
    scene.studioMesh=std::move(next.mesh);
    utility::reset(2);
    if (scene.loaded == 2 || game.bits.district == 2) {
        try {
            scene.loadDistrict(2);
        } catch (const std::exception &e) {
            notify(string("Live reload mesh error: ") + e.what());
            return false;
        }
    }
    if (alive && game.bits.district == 2) {
        if (page == Pack) show(Raid);
        waitingForBag = -1;
        game.refreshLiveDistrict();
    }
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - t0)
                        .count();
    liveRev=nextRev;
    notify("LIVE RELOAD  ·  " + label + " (" + to_string(ms) + " ms)");
    return true;
}

void App::pollLiveReload(float dt) {
    if (liveAssetsDir.empty()) return;
    livePollAccum += dt;
    if (livePollAccum < .22f) return;
    livePollAccum = 0;

    uint64_t rev = 0;
    string mapName;
    if (readRevFile(liveAssetsDir + "kestrel2.rev", rev, mapName) && rev != liveRev) {
        if (hotReloadDistrict(mapName)) chime(true);
    }

    uint64_t tpRev = 0;
    Vec tpPos{};
    float tpYaw = 0, tpPitch = 0;
    if (readTeleportFile(liveAssetsDir + "kestrel2.teleport", tpRev, tpPos, tpYaw, tpPitch) &&
        tpRev != liveTeleportRev) {
        liveTeleportRev = tpRev;
        if (alive && game.bits.district == 2) {
            me().pos = nearestWalkableSpot(tpPos, game.bits, 14.f);
            v.yaw = tpYaw;
            v.pitch = clamp(tpPitch, -1.35f, 1.35f);
            notify("TELEPORTED FROM STUDIO");
            chime(true);
        }
    }
}
#endif
} // namespace dc
