#pragma once
#include "stills.hpp"
#include "equipped.hpp"
#include "item_art.hpp"
namespace dc {
inline void modularStills(Ui &ui,const string &out);
// Pick a real multi-stack drawer so the guide shows the search, transfer
// and debrief exactly as the player sees them. No edits to the stock.
inline void creditStills(App &app,const string &out) {
    auto &g=app.game;
    const int before=app.user().stash[Credits];
    if (!app.dispatch({Action::Deploy})) throw std::runtime_error("Could not deploy");
    app.update(.001f);
    const auto &sites=world(g.bits).sites;
    int best=-1,count=1;
    for (int i=0;i<int(sites.size());++i) {
        if (sites[i].pool!=Pool::Cash || sites[i].level) continue;
        const int stacks=g.loot[i].bag.stackCount(Credits);
        if (stacks<=count) continue;
        g.a[0].pos=sites[i];
        if (g.reachable(0,i)) { best=i;count=stacks; }
    }
    if (best<0) throw std::runtime_error("No multi-stack drawer");
    g.a[0].pos=sites[best];
    if (!app.dispatch({Action::Inspect,best})) throw std::runtime_error("Cannot inspect drawer");
    finishSearch(g);
    app.show(Pack);
    app.message=0;
    app.mx=app.my=0;
    auto &stock=g.loot[best].bag;
    const int total=stock[Credits];
    auto take=[&]() {
        const uint32_t anchor=uint32_t(stock.stackPos(Credits)+1);
        if (!app.moveItem(Credits,{Place::Store,Credits,anchor},{Place::Auto}))
            throw std::runtime_error("Could not take cash");
    };
    take();
    app.inv.selected=Credits;
    app.inv.chosen={Place::Store,Credits,uint32_t(stock.stackPos(Credits)+1)};
    screenStill(app,out+"credits");
    screenStill(app,out+"credits-narrow",960);
    while (stock[Credits]) take();
    g.settle(0,true);
    app.update(.021f);
    if (app.page!=Debrief || app.user().stash[Credits]!=before+total)
        throw std::runtime_error("Cash did not reach the stash on extraction");
    screenStill(app,out+"credits-banked");
    screenStill(app,out+"credits-banked-narrow",960);
}
inline void bagStills(App &app,const string &out) {
    using P = Place;
    app.show(Pack);
    equipWorkshopTest(app.user());
    auto &stash = app.user().stash;
    stash.add(Hauler,2);
    stash.add(NightGlass);
    stash.add(Cassette,2);
    stash.add(Cable);
    stash.add(Coil);
    stash.arrange();
    auto pack = [&](Item k,Slot target,bool rotate=false) {
        if (!app.moveItem(k,{P::Store,k},target,rotate,isStackable(k)?1:0))
            throw std::runtime_error("Packing "+std::string(items[k].name));
    };
    auto store = Slot{P::Store,Hauler};
    auto hauler = Pockets::storeKey(Hauler);
    auto in = [=](int i) { return Slot{P::StoredBag,i,hauler}; };
    pack(Survey,in(0));
    pack(NightGlass,in(2));
    pack(Stim,in(4)); pack(Salts,in(5));
    pack(Flare,in(10)); pack(Cell,in(11));
    pack(Coil,in(14)); pack(Water,in(16));
    pack(Torch,in(17)); pack(Trauma,in(18));
    auto grid = app.bagGrid(in(0));
    auto child = [&](int i) { return Slot{P::StoredBag,i,grid.bag}; };
    pack(Weave,child(0)); pack(Cable,child(2),true);
    pack(Cassette,child(3)); pack(Patch,child(4));
    pack(Glowstick,child(5)); pack(Ration,child(9));
    pack(Bandage,child(10)); pack(Glowstick,child(11));
    pack(Bandage,{P::Cell,readyCount+2});
    pack(Cassette,{P::Cell,readyCount+3});
    app.openBag(store);
    screenStill(app,out+"packed-bag");
    app.openBag(in(0));
    app.inv.selected = Cassette;
    app.inv.chosen = child(3);
    screenStill(app,out+"nested-bag");
}

// Demonstration inventory. All pictures, paper, rotation, tags and clipping
// are drawn through Ui::icon using the same atlas as live raids.
inline void stowStills(App &app,const string &out) {
    using P=Place;
    const Kit night{Lumen,{Oracle,Reservoir,Hush,Glass,Torch},13};
    const Kit flash{Lumen,{Prism,Flux,Surge,Echo,Torch},7};
    const Kit ember{Vesper,{Prism,Flux,None,Echo,Torch},14};
    const Kit coil{Vesper,{Prism,Reservoir,Hush,Glass,None},19};
    const Kit light{Kite,{None,None,None,None,Torch},5};
    auto &ui=app.ui;
    auto &g=app.game;
    auto &user=app.user();
    equipWorkshopTest(user);
    auto &gear=user.gear;
    auto verify=[](bool valid) {
        if (!valid) throw std::runtime_error("Invalid fitted icon fixture");
    };
    auto screen=[&](const char *name,Slot chosen={}) {
        app.message=0;
        app.mx=app.page==Market ? 180 : 0;
        app.my=app.page==Market ? 177 : 0;
        app.inv.chosen=chosen;
        app.inv.selected=app.itemAt(chosen);
        screenStill(app,out+name);
    };
    const Slot sling{P::Wear,Sling}, back{P::Wear,Back}, cargo{P::Cell,readyCount};
    const Slot first{P::Store,Lumen,0},second{P::Store,Lumen,1};
    app.v.time=12.43f;
    ultraStill(app.v,false);
    app.v.ink=1;
    app.show(Pack);
    user.emptyStash();
    gear.worn[Backpack-Head]=Hauler;
    gear.worn[Body-Head]=Weave;
    gear.worn[Head-Head]=Shell;
    gear.arms={light,night,flash};
    verify(user.valid());
    verify(app.moveItem(Lumen,sling,{P::Store,0}));
    verify(app.moveItem(Lumen,back,{P::Store,4}));
    gear.arms[Sling]=ember;
    gear.active=Sling;
    gear.arms[Back]=coil;
    verify(app.moveItem(Vesper,back,cargo,true));
    for (Item k:{Survey,Visor,Trauma,Water,Cassette,Patch,Stim,Bandage,Ration,Flare,Antiserum,
                 Hush,Flux,Prism,Echo,Glass,Torch,Glowstick,Salts,Cell,Amber,Idol,LumenShard,KiteSpark,VesperRibbon})
        verify(user.stash.add(k,isAmmo(k) ? stockLot(k) : maxStack(k)));
    verify(app.moveItem(Trauma,{P::Store,Trauma},{P::Cell,readyCount+2}));
    verify(app.moveItem(Antiserum,{P::Store,Antiserum},{P::Cell,readyCount+4}));
    verify(app.moveItem(KiteSpark,{P::Store,KiteSpark},{P::Cell,readyCount+5}));
    verify(app.moveItem(VesperRibbon,{P::Store,VesperRibbon},{P::Cell,readyCount+8}));
    verify(app.moveItem(Hush,{P::Store,Hush},{P::Cell,readyCount+9}));
    verify(app.moveItem(Torch,{P::Store,Torch},{P::Cell,readyCount+10}));
    verify(app.moveItem(Patch,{P::Store,Patch},{P::Cell,readyCount+11}));
    verify(user.valid());
    screen("fitted-stash",first);
    const Slot host{P::Store,Survey,0};
    verify(app.moveItem(Lumen,second,app.bagGrid(host)));
    app.mx=922;app.my=242;app.showItem(host,Survey,ItemPanel::Actions);
    screen("item-actions",host);
    app.inv={};app.mx=847;app.my=172;app.showItem(first,Lumen,ItemPanel::Details);
    screen("item-inspection",first);
    app.inv={};
    app.showItem(first,Lumen,ItemPanel::Buyers);
    screen("trader-selection",first);
    auto saleKey=[&](SDL_Scancode code){
        SDL_Event e{};
        e.type=SDL_EVENT_KEY_DOWN;
        e.key.scancode=code;
        app.inventoryEvent(e);
    };
    saleKey(SDL_SCANCODE_DOWN);
    saleKey(SDL_SCANCODE_DOWN);
    saleKey(SDL_SCANCODE_RETURN);
    verify(app.inv.panel==ItemPanel::Offer && app.inv.buyer==1 && app.inv.quote>0);
    screen("trader-offer",first);
    saleKey(SDL_SCANCODE_ESCAPE);
    verify(app.inv.panel==ItemPanel::Closed && user.stash[Lumen]==1);
    auto loadout=user;
    app.tableOpen=true;
    for(Item k:{Survey,Lumen,Prism,Glowstick,Amber,Flux,Bandage,Salts,Visor})
        if(!app.moveItem(k,{P::Store,k},{P::Table}))
            throw std::runtime_error("Cannot stage "+string(items[k].name));
    screen("sorting-table");
    verify(app.closeTable() && !user.table.slots() && user.valid());
    user=std::move(loadout);
    app.openBag(host);
    Slot inBag=app.bagGrid(host);
    inBag.index=0;
    screen("fitted-bag",inBag);
    app.popBag(true);
    verify(app.moveItem(Lumen,inBag,{P::Store}));
    g.user[1].gear.arms[Sling]=flash;
    verify(g.command(1,{Action::Move,Lumen,-1,sling,{P::Store}}));
    verify(g.command(1,{Action::List,Lumen,318,{P::Store,Lumen}}));
    app.show(Market);
    app.scroll=Count;
    screen("fitted-exchange");
    app.show(Pack);
    verify(app.moveItem(Vesper,sling,{P::Store}));
    verify(app.moveItem(Lumen,first,back));
    verify(app.dispatch({Action::Deploy}));
    app.update(.001f);
    g.a[0].pos=world(g.bits).sites[28];
    verify(app.dispatch({Action::Inspect,28}));
    finishSearch(g);
    app.show(Pack);
    verify(app.moveItem(Lumen,back,{P::Store}));
    auto &field=g.loot[28];
    for (Item k:{Water,Antiserum,Trauma,Ration,Salts,LumenShard,Shell,Glowstick})
        verify(field.bag.add(k,maxStack(k)));
    verify(field.packs.valid(field.bag));
    screen("fitted-raid",first);

    modularStills(ui,out);
}
// Side-by-side proof of individual layers and a shared camera.
inline void modularStills(Ui &ui,const string &out) {
    glViewport(0,0,1600,900);
    glDisable(GL_DEPTH_TEST);
    glClearColor(.029f,.042f,.068f,1);
    glClear(GL_COLOR_BUFFER_BIT);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);
    ui.w=1600;
    ui.h=ui.clipBottom=900;
    ui.clipTop=0;
    ui.data.clear();
    for(int j=0;j<3;++j)ui.rect(50+11*j,38,7,24,orange);
    ui.text(96,38,"DEAD CURRENT    /    INVENTORY",21,white);
    ui.text(1548,38,"DISTRICT 09    /    1991",21,mint,1);
    ui.text(48,79,"FITTED GEAR",50,{.95f,.93f,.84f});
    ui.text(1548,101,"BASE FRAME    +    FITTED MODULES",18,gray,1);
    const Kit kits[]={
        {Lumen,  {Oracle,Reservoir,Surge,Glass,None,None,Rake}},
        {Vesper, {Prism,Flux,None,Echo,Torch,None,None,Strut}},
        {Kite,   {Pinpoint,None,Hush,Gyro,Laser,Spur}},
        {Keel,   {Horizon,Flywheel,None,Gyro,None,None,None,Cradle,Lance}},
        {Shrike, {Pinpoint,Drum,None,Cascade,None,None,Post,None,Stub}},
        {Morrow, {Pinpoint,None,Veil,Gyro,Torch,Walnut}},
        {Breaker,{Prism,None,Choke,None,Torch,None,Rake,Cradle}},
        {Toll,   {Pinpoint,None,Surge,None,Laser,Spur,None,Strut}}
    };
    static_assert(std::size(kits)==frameCount);
    for(int i=0;i<frameCount;++i) {
        const auto &kit=kits[i];
        if(!kit.valid() || kit.frame!=frames[i])throw std::runtime_error("Invalid fitted icon fixture");
        const float x=50+378*(i%4), y=164+328*(i/4);
        ui.rect(x,y,364,308,{.068f,.096f,.132f});
        ui.icon(kit.frame,x,y,364,193,false,1,kit);
        ui.text(x+14,y+207,items[kit.frame].name,23,white);
        ui.text(x+350,y+211,kit.fitted() ? std::to_string(kit.fitted())+(kit.fitted()==1?" MOD":" MODS") : "STOCK",17,mint,1);
        int n=0;
        const int step=336/std::max(1,kit.fitted());
        for (Item part:kit.parts) if (part!=None)
            ui.icon(part,x+14+step*n++,y+245,step-5,51);
        if (!n) ui.text(x+14,y+261,"No modules fitted",17,gray);
    }
    ui.rect(50,837,1498,1,gray,.56f);
    ui.text(50,854,"WORKBENCH    /    STASH    /    FIELD LOOT",17,mint);
    ui.text(1548,854,"08   FRAMES      26   MODULES",17,white,1);
    ui.flush();
    Sheet shot(1600,900);
    shot.take(0,0,1600,900);
    shot.save(out+"modular-icons");
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
}
// One frame per studio preset. Only the atlas changes between rows.
inline void lightStills(Ui &ui,const string &out,const string &studies) {
    glViewport(0,0,1600,900);
    glDisable(GL_DEPTH_TEST);
    glClearColor(.029f,.042f,.068f,1);
    glClear(GL_COLOR_BUFFER_BIT);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);
    ui.w=1600;
    ui.h=ui.clipBottom=900;
    ui.clipTop=0;
    ui.data.clear();
    const Color ivory{.95f,.93f,.84f};
    for(int j=0;j<3;++j) ui.rect(50+11*j,38,7,24,orange);
    ui.text(96,38,"DEAD CURRENT    /    ART DEPARTMENT",21,white);
    ui.text(1548,38,"DISTRICT 09    /    1991",21,mint,1);
    ui.text(48,79,"STASH LIGHTING",48,ivory);
    ui.text(1548,99,"SAME MESHES    /    SAME CAMERA",18,gray,1);
    const Kit kit{Lumen,{Oracle,Reservoir,Hush,Glass,Torch},13};
    const Item objects[]={Visor,Survey,Torch,Oracle,Antiserum,Cassette,FlareBulb};
    const char *labels[]={"RELAY","SODIUM","ULTRAVIOLET"};
    const char *notes[]={"Warm key","Amber key","Cyan key"};
    const char *rims[]={"Cyan rim","Teal rim","Magenta rim"};
    for(int i=0;i<3;++i) {
        if (i) {
            vector<uint8_t> pixels(iconSide*iconHeight*4);
            ui.icons=inventoryArt(studies+(i==1?"/sodium/":"/ultraviolet/"),pixels.data());
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D,ui.atlas);
            glTexSubImage2D(GL_TEXTURE_2D,0,0,iconTop,iconSide,iconHeight,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
            glGenerateMipmap(GL_TEXTURE_2D);
        }
        float y=160+i*221;
        ui.rect(50,y,1498,206,{.056f,.082f,.119f});
        ui.rect(50,y,4,206,i?gray:mint);
        ui.text(72,y+22,labels[i],23,i?ivory:mint);
        ui.text(72,y+61,notes[i],17,white);
        ui.text(72,y+87,rims[i],17,white);
        ui.text(72,y+166,i?"STUDY":"IN GAME",15,i?gray:mint);
        ui.icon(Lumen,247,y+13,328,180,false,1,kit);
        for(int j=0;j<7;++j) {
            const float x=591+136*j;
            ui.icon(objects[j],x,y+13,127,126);
            ui.icon(objects[j],x+41,y+149,45,44);
        }
        ui.flush();
    }
    ui.rect(50,838,1498,1,gray,.56f);
    ui.text(50,856,"BLENDER    /    INK AND ENAMEL",16,mint);
    ui.text(1548,856,"DETAIL    +    INVENTORY SIZE",16,white,1);
    ui.flush();
    Sheet sheet(1600,900);
    sheet.take(0,0,1600,900);
    sheet.save(out+"stash-lighting");
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
}
} // namespace dc
