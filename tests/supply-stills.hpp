#pragma once
#include "stills.hpp"
#include "equipped.hpp"
namespace dc {
inline void supplyStills(App &app,const string &out) {
    auto frame=[&](const char *name) {
        app.message=0;
        app.scene.render(app.game,app.id,app.v,1600,900);
        app.draw();
        if (glGetError()!=GL_NO_ERROR) throw std::runtime_error(string("Supply screenshot ")+name);
        Sheet shot(1600,900);
        shot.take(0,0,1600,900);
        shot.save(out+name);
    };
    auto &g=app.game;
    app.v.time=21.83f;
    app.v.quality=2;
    app.v.ink=1;
    // Show a new solo profile before equipping the transfer and stack fixture.
    // Restore the profile before the trader, listing and deployment frames.
    using P=Place;
    app.show(Pack);
    auto &runner=app.user();
    frame("first-raid");
    app.scroll=runner.stash.anchor(Water)/storeWidth;
    frame("spare-packs");
    app.scroll=0;
    equipWorkshopTest(runner);
    const Profile original=runner;
    auto &stock=runner.stash;
    auto inspect=[&](Item k,int copy=0) {
        app.inv={};
        int anchor=stock.anchor(k,copy);
        if (anchor<0) throw std::runtime_error("Missing supply for screenshot");
        app.scroll=std::max(0,anchor/storeWidth-5);
        app.inv.selected=k;
        app.inv.chosen={P::Store,k,isStackable(k)?uint32_t(anchor+1):uint32_t(copy)};
    };
    auto move=[&](Item k,Slot to,int units) {
        if (!app.moveItem(k,{P::Store,k},to,false,units))
            throw std::runtime_error(string("Missing transfer for ")+items[k].name);
    };
    frame("ammo-stash");
    inspect(KiteSpark);
    InventoryLayout grid(app.ui.w);
    auto dest=grid.carried(readyCount+3);
    app.mx=int(dest.x+dest.w/2);
    app.my=int(dest.y+dest.h/2);
    app.inv.source=app.inv.chosen;
    app.inv.held=KiteSpark;
    app.inv.dragging=true;
    app.inv.quantity=13;
    frame("ammo-drag");
    app.inv={};
    app.mx=app.my=0;
    move(KiteSpark,{P::Cell,readyCount+3},13);
    inspect(KiteSpark);
    app.inv.source=app.inv.chosen;
    app.inv.held=KiteSpark;
    app.inv.split={{P::Cell,readyCount+4},19,19,-1};
    app.inv.quantity=12;
    frame("ammo-split");
    app.inv={};
    move(KiteSpark,{P::Cell,readyCount+4},7);
    inspect(LumenShard);
    frame("ammo-reserve");
    Slot host{P::Store,Survey,0};
    auto inside=app.bagGrid(host);
    inside.index=4;
    move(VesperRibbon,inside,49);
    app.openBag(host);
    inspect(VesperRibbon);
    frame("ammo-bag");
    app.popBag(true);
    inspect(Bandage);
    frame("ammo-bandages");
    if (!stock.add(Survey) || !stock.add(Shell,2)) throw std::runtime_error("Missing copies");
    runner.stored.setLoss(Pockets::storeKey(Shell,1),68);
    runner.stored.setLoss(Pockets::storeKey(Shell,2),94);
    stock.arrange();
    app.openBag(host);
    inspect(Shell,1);
    if (!runner.valid()) throw std::runtime_error("Invalid supply scene");
    frame("ammo-copies");
    app.popBag(true);
    app.inv={};
    runner=original;
    app.vendor=2;
    app.show(Shop);
    app.mx=625; app.my=515;
    frame("ammo-trader");
    app.mx=0;app.my=0;
    equipWorkshopTest(g.user[1]);
    for(Item k:{LumenShard,VesperRibbon,KiteSpark,Bandage,Stim,Glowstick,Flare,Water,Torch}) {
        const int n=std::min(stockLot(k),int(g.user[1].stash[k]));
        if (!g.command(1,{Action::List,k,n*items[k].value,{Place::Store,k},{},0,uint8_t(n)}))
            throw std::runtime_error(string("Listing ")+items[k].name);
    }
    app.show(Market);
    app.scroll=Count;app.ask=41;
    app.listingStack[LumenShard]=1;
    frame("ammo-exchange");
    if (!app.dispatch({Action::Deploy})) throw std::runtime_error("Supply deploy");
    app.update(.001f);
    app.show(Raid);
    g.time=1319;
    frame("ammo-hud");
    g.a[0].pos=world(g.bits).sites[28];
    Bag &bag=g.loot[28].bag;
    if (!bag.add(Bandage,8) || !bag.add(LumenShard,32) || !bag.add(KiteSpark,14) ||
        !app.dispatch({Action::Inspect,28})) throw std::runtime_error("Supply search");
    finishSearch(g);
    if (!app.moveItem(Bandage,{Place::Store,Bandage},{Place::Cell,0}) ||
        !app.moveItem(LumenShard,{Place::Store,LumenShard},{Place::Cell,9},false,5))
        throw std::runtime_error("Raid stack merge");
    app.show(Pack);
    app.inv.selected=LumenShard;
    app.inv.chosen={Place::Cell,9};
    frame("ammo-loot");
    auto &ui=app.ui;
    glViewport(0,0,960,480);
    glClearColor(.029f,.042f,.068f,1);
    glClear(GL_COLOR_BUFFER_BIT);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_FALSE);
    ui.data.clear();
    ui.w=960;
    ui.h=ui.clipBottom=480;
    ui.clipTop=0;
    for (int i=0;i<3;i++) {
        Item k=Item(LumenShard+i);
        float x=24+310*i;
        ui.icon(k,x,24,290,258);
        ui.icon(k,x,296,102,94);
        ui.icon(k,x+114,296,56,48);
        ui.icon(k,x+182,296,38,33);
        ui.text(x,419,items[k].name,22,white);
        ui.text(x+290,421,"x"+std::to_string(maxStack(k)),18,mint,1);
    }
    ui.flush();
    Sheet sizes(960,480);
    sizes.take(0,0,960,480);
    sizes.save(out+"ammo-art");
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
}
} // namespace dc
