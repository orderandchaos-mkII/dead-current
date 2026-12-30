#pragma once
#include "search-fixture.hpp"
#include "raid-clock.hpp"
#include "cast-stills.hpp"
#include "encounter-stills.hpp"
#include "district-stills.hpp"
#include "field-stills.hpp"
#include "fall-stills.hpp"
#include "melee-stills.hpp"
#include "health-stills.hpp"
#include "recordings.hpp"
#include "stow-stills.hpp"
#include "supply-stills.hpp"
#include "visitor-stills.hpp"
#include "facility-stills.hpp"
#include "item_sheet.hpp"

namespace dc {
// Start each group on a clean profile. Run the same renderer, UI and item
// atlas used in play, including the deployment photographs.
inline void publicationMenus(App &app,const string &folder) {
    auto shot=[&](Page page,const string &name) {
        app.show(page);
        app.message=0;
        screenStill(app,folder+name);
    };
    app.v.time=2;
    shot(Base,"base");
    shot(Relay,"relay-log");
    app.show(Base);
    shot(Options,"settings");
    app.show(Base);
    app.show(Archive);
    app.archiveId=5;
    shot(Archive,"archive");
    app.archiveId=29;
    shot(Archive,"coming-soon");
    app.archiveId=18;
    app.archiveView=2;app.archiveClip=3;
    app.archiveStart=app.v.time-.68f;
    shot(Archive,"operator-motion");
    app.show(Shop);
    app.vendor=jobs[0].vendor;
    app.contract=0;
    shot(Shop,"traders");
    app.visit(Vale4);app.scroll=1;
    screenStill(app,folder+"trader-gates");
    screenStill(app,folder+"trader-gates-compact",1080);
    app.visit(Mara1);
    if(!app.game.command(app.id,{Action::Accept,0,app.vendor}))
        throw std::runtime_error("Missing mission enclosure");
    shot(Pack,"loadout");
    for(Item part:{Hush,Flux,Prism,Echo,Glass,Oracle,Surge,Reservoir})
        if(!app.user().stash.add(part))
            throw std::runtime_error("Cannot stock the workbench study");
    shot(Bench,"bench");
    shot(Facilities,"facilities");
    screenStill(app,folder+"facilities-compact",1080);
    app.plant.tab=App::PlantView::Tools;
    screenStill(app,folder+"fabricate");
    screenStill(app,folder+"fabricate-compact",1080);
    app.mx=530;app.my=329;
    shot(Bench,"bench-preview");
    app.mx=app.my=0;
    for(int d:mapSize::rotation){
        app.chooseDistrict(d);
        shot(Briefing,d!=mapSize::first?string(mapSize::slug(d))+"-briefing":"briefing");
    }
}

// Check the same keyboard entry points at full size, at the narrowest
// supported aspect ratio, and on approach to a called-out destination.
inline void mapStills(App &app,const string &folder) {
    auto key=[&](SDL_Scancode code) {
        SDL_Event e{};
        e.type=SDL_EVENT_KEY_DOWN;
        e.key.scancode=code;
        app.event(e);
    };
    for(int area:mapSize::rotation) {
        const auto tag=folder+mapSize::slug(area);
        app.alive=false;
        auto &g=app.game;
        g=Game(1986);
        if(!g.selectDistrict(area))throw std::runtime_error("No district");
        for(int j=0;j<jobCount;j++)if(jobs[j].district==area) {
            if(!g.command(app.id,{Action::Accept,j,jobs[j].vendor}))throw std::runtime_error("No contract");
            break;
        }
        app.show(Briefing);app.message=0;
        key(SDL_SCANCODE_M);
        if(app.page!=RaidMap)throw std::runtime_error("No planning map");
        screenStill(app,tag+"-plan");
        screenStill(app,tag+"-compact",1080);
        key(SDL_SCANCODE_M);
        app.deploy();app.update(.021f);
        if(app.page!=Raid)throw std::runtime_error("Cannot start map study");
        key(SDL_SCANCODE_M);
        screenStill(app,tag+"-map");
        key(SDL_SCANCODE_F);
        screenStill(app,tag+"-location");
        key(SDL_SCANCODE_HOME);
        g.time=limit-119*RaidClock::rate;
        screenStill(app,tag+"-deadline",1080);
        key(SDL_SCANCODE_ESCAPE);
        if(app.page!=Raid)throw std::runtime_error("Cannot resume from map");
    }
}

// Staged effects for the controls and bestiary. These use actual equipment,
// effects, actors and animation phases, separate from unattended patrols.
inline void publicationRaid(App &app,const string &folder) {
    auto &g=app.game;
    app.chooseDistrict(mapSize::first);
    app.show(Briefing);app.deploy();app.update(.021f);
    if(app.page!=Raid)throw std::runtime_error("Cannot deploy for the gallery");
    for(int i=1;i<actors;++i)g.a[i]={};
    app.message=0;
    g.time=593;g.night=false;
    auto &eye=app.me();
    auto camera=[&](Vec from,Vec to,float pitch) {
        if(blocked(from,g.bits))throw std::runtime_error("Invalid gallery position");
        eye.pos=from;eye.deck=eye.jump=eye.speed=0;eye.pose=0;
        app.v.yaw=eye.yaw=std::atan2(to.x-from.x,from.z-to.z);
        app.v.pitch=eye.pitch=pitch;
    };
    auto shoot=[&](const string &name,bool hud=true) {
        app.v.time=g.time*tick;
        app.scene.updateEffects(g,tick,0);
        g.effects.clear();
        if(hud)screenStill(app,folder+name);
        else {
            ultraStill(app.v);
            app.scene.render(g,0,app.v,stillWidth,stillHeight);
            Sheet frame(stillWidth,stillHeight);
            frame.take(0,0,stillWidth,stillHeight);
            frame.save(folder+name);
        }
    };
    camera({-6,-62},{17,-112},.193f);
    shoot("raid");
    app.watchHold=4;
    shoot("watch");
    app.showExits=true;
    shoot("extracts");
    app.watchHold=0;app.showExits=false;
    g.night=true;
    shoot("night");
    app.pack().gear.helmetMod=Torch;
    if(!app.dispatch({Action::Light,0}) || !app.pack().torch)throw std::runtime_error("No light");
    shoot("torch");
    if(!app.dispatch({Action::Light,0}) || app.pack().torch)throw std::runtime_error("Light stuck");
    g.beacons[0]={{-2.8f,-68.4f},g.time+57,FlareBulb};
    shoot("flare");
    g.beacons={};g.night=false;
    // The road leaves sky behind the masks. Keep the breach on Station
    // Avenue, where the ring can spread across the concrete.
    const Vec crossing{0,-27};
    const float direction=0;
    const Vec choir=crossing+front(direction)*7.42f;
    if(blocked(choir,g.bits) || !clear(crossing,choir,g.bits))
        throw std::runtime_error("No sightline to the Choir");
    camera(crossing,choir,.178f);
    g.haunt.choirAt=g.time-180;
    g.choir.pos=g.choir.origin=choir;
    g.choir.bearing=int16_t(-direction*10000.f);
    g.choir.stage=Choir::Hunt;
    g.choir.since=g.time-96;
    g.choir.health=Choir::strength;
    g.choir.callAt=g.time-19;
    g.choir.solo=1;
    shoot("choir");
    g.choir={};
    camera({0,-27},{0,-38},.15f);
    g.haunt={};g.haunt.breachAt=g.time-233;g.haunt.breach={0,-35};
    shoot("undertide");
    g.haunt={};
    auto &subject=g.a[clients];
    subject.hp=64;subject.faction=2;subject.yaw=pi+.17f;
    subject.pos={0,-31.6f};
    camera({0,-27},subject.pos,-.126f);
    for(int j=0;j<4;++j){
        subject.look=uint8_t((j<<4)|quarrySeen);
        subject.animate(Gesture::Challenge,.48f);
        subject.glance=j%2?44:-38;
        app.v.ads=1;app.v.zoom=1.61f;
        shoot("live"+std::to_string(j),false);
    }
    app.v.ads=0;app.v.zoom=1;
    subject.look=quarrySeen;subject.animate(Gesture::Strike,.5f);
    shoot("hollow");
    subject.look=Venin<<4;
    app.pack().venom=2100;
    shoot("venin");
    app.pack().venom=0;
    subject={};
    camera({0,-27},{0,-33.08f},-.11f);
    // Frame all four loadouts across the avenue.
    for(int j=0;j<4;++j) {
        auto &r=g.a[firstScav+j];
        r.hp=72;r.faction=scavFaction;
        r.look=uint8_t((j<<4)|4|(j%2?2:1));
        r.pos={-2.4f+j*1.6f,-33.08f};
        r.yaw=pi+(j-1.5f)*.17f;
    }
    app.v.ads=1;app.v.zoom=1.32f;
    shoot("crew",false);
    for(int phase=0;phase<3;++phase){
        for(int j=0;j<4;++j){
            auto &s=g.a[firstScav+j];
            s.speed=phase==0?3.05f:0;
            s.stride=uint8_t(6+16*j);
            s.pose=phase==1;
            s.yaw=phase==2?0.f:phase==0?pi*.66f:pi;
        }
        shoot("stance"+std::to_string(phase),false);
    }
    app.v.ads=0;app.v.zoom=1;
    g.night=true;
    // Read the lamps against the civic quarter at blackout.
    camera({-3.5f,-27},{3.06f,-27},-.058f);
    for(int j=0;j<4;++j){
        auto &s=g.a[firstScav+j];
        s.pos={3.06f,-27.f+(j-1.5f)*1.45f};
        if(blocked(s.pos,g.bits))throw std::runtime_error("Rival in cover");
        s.yaw=-pi*.5f+(1.5f-j)*.17f;
        if(j==0 || j==3)s.look|=9;
    }
    shoot("rival-lights");
    g.night=false;
    for(int j=0;j<4;++j)g.a[firstScav+j]={};
    app.show(Pack);
    auto &stash=app.user().stash;
    // Read the physical papers through the safehouse inventory.
    g.settle(0,true);
    app.update(.021f);
    app.show(Pack);
    for(int j=0;j<8;++j){
        const auto paper=Item(RelaySlip+j);
        if(!stash[paper])stash.add(paper,1);
        stash.arrange();
        app.inv.paperSlot={Place::Store,paper};
        app.inv.reading=paper;
        screenStill(app,folder+"paper"+std::to_string(j));
        if(app.inv.reading!=paper)throw std::runtime_error("Cannot read scrap");
        app.inv.reading=None;
    }
}

inline void publication(App &app,const string &folder,const string &group) {
    ultraStill(app.v,false);
    if(group=="menus")return publicationMenus(app,folder);
    if(group=="facilities")return facilityStills(app,folder);
    if(group=="items")return itemSheet(app.ui,folder);
    if(group=="maps")return mapStills(app,folder);
    if(group=="raid")return publicationRaid(app,folder);
    if(group=="falls")return fallStills(app,folder,false,true);
    if(group=="melee")return meleeStills(app,folder,"all");
    if(group=="bags")return bagStills(app,folder);
    if(group=="supply")return supplyStills(app,folder);
    if(group=="credits")return creditStills(app,folder);
    if(group=="stow")return stowStills(app,folder);
    if(group=="field")return fieldStills(app,folder);
    if(group=="health")return healthStills(app,folder);
    if(group=="clock")return clockStills(app,folder);
    if(group=="cast")return castStills(app,folder);
    if(group=="recordings")return recordingStills(app,folder);
    if(group=="encounters")return encounterStills(app,folder);
    if(group=="starts")return openingStills(app,folder);
    if(group=="visitors")return visitorField(app,folder);
    throw std::runtime_error("Unknown publication group "+group);
}
} // namespace dc
