#include "equipped.hpp"
#include "search-fixture.hpp"
#include "app.hpp"
#include <iostream>
#include <stdexcept>
#include <memory>
#include <sstream>

using namespace dc;
namespace {
using P=Place;
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error( \
    std::string(__func__)+" "+std::to_string(__LINE__)+" "+#expr); } while (false)

// Exercise SDL events and the same command path as an offline player.
struct Desk {
    App app{1986};
    InventoryLayout grid{app.ui.w};
    Desk() {
        equipWorkshopTest(app.user());
        app.user().emptyStash();
        app.user().gear.set(9,None);
        app.show(Pack);
    }
    void key(SDL_Scancode code,SDL_Keymod mods=SDL_KMOD_NONE,bool down=true) {
        SDL_Event e{};
        e.type=down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
        e.key.scancode=code;
        e.key.mod=mods;
        app.event(e);
    }
    void mouse(Bounds b,uint32_t type=SDL_EVENT_MOUSE_MOTION,uint8_t button=SDL_BUTTON_LEFT,int clicks=1) {
        SDL_Event e{};
        e.type=type;
        float x=b.x+b.w*.5f,y=b.y+b.h*.5f;
        if (type==SDL_EVENT_MOUSE_MOTION) {
            e.motion.x=x;
            e.motion.y=y;
        } else {
            e.button.button=button;
            e.button.clicks=clicks;
            e.button.x=x;
            e.button.y=y;
        }
        app.event(e);
    }
    void wheel(float delta) {
        SDL_Event e{};
        e.type=SDL_EVENT_MOUSE_WHEEL;
        e.wheel.y=delta;
        app.event(e);
    }
    void click(Bounds b,SDL_Keymod mods=SDL_KMOD_NONE) {
        if (mods) key(SDL_SCANCODE_LCTRL,mods);
        mouse(b,SDL_EVENT_MOUSE_BUTTON_DOWN);
        mouse(b,SDL_EVENT_MOUSE_BUTTON_UP);
        if (mods) key(SDL_SCANCODE_LCTRL,SDL_KMOD_NONE,false);
    }
    void twice(Bounds b) {
        click(b);
        mouse(b,SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_BUTTON_LEFT,2);
        mouse(b,SDL_EVENT_MOUSE_BUTTON_UP,SDL_BUTTON_LEFT,2);
    }
    void drag(Bounds from,Bounds to) {
        mouse(from,SDL_EVENT_MOUSE_BUTTON_DOWN);
        mouse(to);
        CHECK(app.inv.dragging);
        mouse(to,SDL_EVENT_MOUSE_BUTTON_UP);
        CHECK(!app.inv.dragging);
    }
    void split(Bounds at,Bounds to) {
        key(SDL_SCANCODE_LSHIFT,SDL_KMOD_LSHIFT);
        mouse(at,SDL_EVENT_MOUSE_BUTTON_DOWN);
        mouse(to);
        key(SDL_SCANCODE_LSHIFT,SDL_KMOD_NONE,false);
        CHECK(app.inv.dragging && app.inv.quantity>0);
    }
    void prompt(Bounds from,Bounds to,bool late=false) {
        if (!late) key(SDL_SCANCODE_LCTRL,SDL_KMOD_LCTRL);
        mouse(from,SDL_EVENT_MOUSE_BUTTON_DOWN);
        CHECK(app.inv.held!=None);
        mouse(to);
        CHECK(app.inv.dragging);
        if (late) key(SDL_SCANCODE_RCTRL,SDL_KMOD_RCTRL);
        mouse(to,SDL_EVENT_MOUSE_BUTTON_UP);
        key(late ? SDL_SCANCODE_RCTRL : SDL_SCANCODE_LCTRL,SDL_KMOD_NONE,false);
        CHECK(app.inv.split.limit && !app.inv.dragging);
    }
    void redraw() {
        app.inventory();
        app.ui.data.clear();
    }
    Bounds shelf(int n) const { return grid.storage(n,app.scroll); }
};

void promptInput() {
    Desk d;
    auto &app=d.app;
    auto &s=app.user().stash;
    auto &g=app.user().gear;
    SplitLayout dialog(app.ui.w);
    CHECK(s.putStack(KiteSpark,32,5) && s.putStack(KiteSpark,28,9));
    auto cell=d.grid.carried(readyCount+3);
    d.prompt(d.shelf(5),cell);
    CHECK(app.inv.quantity==16 && app.inv.split.limit==32);
    d.key(SDL_SCANCODE_1);
    d.key(SDL_SCANCODE_KP_3);
    CHECK(app.inv.quantity==13 && g.active==Sling);
    d.key(SDL_SCANCODE_TAB);
    d.redraw();
    CHECK(app.page==Pack && !g.units(readyCount+3) && s.unitsAt(5)==32);
    d.key(SDL_SCANCODE_BACKSPACE);
    CHECK(app.inv.quantity==1);
    d.key(SDL_SCANCODE_0);
    CHECK(app.inv.quantity==10);
    d.wheel(.5f);
    d.wheel(1.5f);
    CHECK(app.inv.quantity==12 && !app.scroll);
    d.key(SDL_SCANCODE_KP_ENTER);
    CHECK(!app.inv.split.limit && s.unitsAt(5)==20 && g.units(readyCount+3)==12);
    d.prompt(cell,d.shelf(9),true); // Ctrl pressed after dragging started.
    CHECK(app.inv.split.limit==4 && app.inv.quantity==4);
    auto slider=dialog.slider;
    slider.w=0;
    d.mouse(slider,SDL_EVENT_MOUSE_BUTTON_DOWN);
    CHECK(app.inv.quantity==1);
    slider.x+=dialog.slider.w*2.f/3;
    d.mouse(slider);
    d.mouse(slider,SDL_EVENT_MOUSE_BUTTON_UP);
    CHECK(app.inv.quantity==3);
    d.click(dialog.accept);
    CHECK(s.unitsAt(9)==31 && g.units(readyCount+3)==9);
    d.prompt(cell,d.shelf(9));
    CHECK(app.inv.quantity==1 && app.inv.split.limit==1);
    d.key(SDL_SCANCODE_DELETE);
    d.key(SDL_SCANCODE_RETURN); // Never send a zero request, which means "all".
    CHECK(app.inv.split.limit==1 && g.units(readyCount+3)==9);
    d.key(SDL_SCANCODE_7);
    d.key(SDL_SCANCODE_RETURN);
    CHECK(s.unitsAt(9)==32 && g.units(readyCount+3)==8);
    d.prompt(d.shelf(5),d.shelf(8));
    d.key(SDL_SCANCODE_ESCAPE);
    CHECK(!app.inv.split.limit && app.page==Pack && s.unitsAt(5)==20);
    d.prompt(d.shelf(5),d.shelf(8));
    d.mouse(dialog.accept,SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_BUTTON_RIGHT);
    CHECK(!app.inv.split.limit && !s.unitsAt(8));
    d.prompt(d.shelf(5),d.shelf(8));
    CHECK(s.pullStack(KiteSpark,1,5)); // Replication changed the source.
    d.key(SDL_SCANCODE_RETURN);
    CHECK(!app.inv.split.limit && s.unitsAt(5)==19 && !s.unitsAt(8));
    CHECK(app.user().valid());
}

void supplies() {
    Desk d;
    auto &app=d.app;
    auto &s=app.user().stash;
    auto &g=app.user().gear;
    CHECK(maxStack(Bandage)==4);
    CHECK(s.putStack(Bandage,4,6) && s.putStack(Bandage,3,7));
    CHECK(s.putStack(Tape,4,8));
    CHECK(g.ready(Bandage)==1 && g.cells[0]==Bandage);
    d.prompt(d.shelf(6),d.grid.carried(0));
    CHECK(app.inv.split.limit==3 && app.inv.quantity==2);
    d.key(SDL_SCANCODE_RETURN);
    CHECK(g.ready(Bandage)==3 && s.unitsAt(6)==2 && s.unitsAt(7)==3);
    d.drag(d.shelf(6),d.grid.carried(0));
    CHECK(g.ready(Bandage)==4 && s.unitsAt(6)==1);
    d.drag(d.grid.carried(0),d.grid.key(9));
    CHECK(g.quick[6]==Bandage && g.units(0)==4);
    d.mouse(d.grid.carried(0));
    d.key(SDL_SCANCODE_4);
    CHECK(g.quick[0]==Bandage && g.units(0)==4);
    d.click(d.shelf(7),SDL_KMOD_LCTRL);
    CHECK(!s.unitsAt(7) && s.unitsAt(6)==1 && g.ready(Bandage)==7);
    d.prompt(d.shelf(8),d.grid.carried(readyCount));
    d.key(SDL_SCANCODE_3);
    d.key(SDL_SCANCODE_RETURN);
    CHECK(s.unitsAt(8)==1 && g.count(Tape)==3 && !g.ready(Tape));
    CHECK(app.user().valid());
}

void fullPackPockets() {
    Desk d;
    auto &u=d.app.user();
    auto &g=u.gear;
    auto &s=u.stash;
    g={};
    g.worn[Backpack-Head]=Hauler;
    equipHeavyTest(g);
    for (int i=0;i<pocketCount;++i) g.set(i,None);
    for (int i:{0,2,4,12,14,16}) g.set(readyCount+i,Motor);
    CHECK(g.cargo()==maxCargo && g.weight()>loadWarning && u.valid());
    CHECK(s.add(Prism) && s.putStack(Amber,3,1) && s.putStack(Circuit,2,2) && s.putStack(Tape,4,3));
    CHECK(s.add(Cable) && s.putStack(Pearl,1,6));
    d.drag(d.shelf(s.anchor(Cable)),d.grid.carried(0));
    CHECK(g.cells[0]==None && s[Cable]==1);
    d.drag(d.shelf(s.anchor(Prism)),d.grid.carried(0));
    d.click(d.shelf(1),SDL_KMOD_LCTRL);
    d.drag(d.shelf(2),d.grid.carried(2));
    d.click(d.shelf(3),SDL_KMOD_LCTRL);
    CHECK(g.cells[0]==Prism && g.cells[1]==Amber && g.units(1)==3);
    CHECK(g.cells[2]==Circuit && g.units(2)==2 && g.cells[3]==Tape && g.units(3)==4);
    CHECK(std::abs(g.weight()-60.f)<.0001f && u.valid());
    d.click(d.shelf(6),SDL_KMOD_LCTRL);
    CHECK(s[Pearl]==1 && !g.count(Pearl) && u.valid());
    d.click(d.grid.carried(0),SDL_KMOD_LCTRL);
    CHECK(s[Prism]==1 && g.cells[0]==None);
    d.click(d.shelf(6),SDL_KMOD_LCTRL);
    CHECK(g.cells[0]==Pearl && !s[Pearl] && u.valid());
}

void cashStacks() {
    Desk d;
    auto &app=d.app;
    auto &u=app.user();
    u=Profile{};
    CHECK(u.stash.stackAt(0)==Credits && u.stash.unitsAt(0)==200);
    d.prompt(d.shelf(0),d.grid.carried(readyCount));
    d.key(SDL_SCANCODE_7);
    d.key(SDL_SCANCODE_3);
    d.key(SDL_SCANCODE_RETURN);
    CHECK(u.stash.unitsAt(0)==127 && u.gear.units(readyCount)==73);
    d.click(d.grid.carried(readyCount),SDL_KMOD_LCTRL);
    CHECK(u.stash.unitsAt(0)==200 && !u.gear.count(Credits));
    CHECK(u.stash.moveStack(Credits,200,0,121));
    CHECK(u.stash.putStack(Credits,500,u.stash.capacity()-1));
    for(int pos:{121,u.stash.capacity()-1,121}) {
        d.click(d.grid.cash());
        d.redraw();
        CHECK(app.inv.selected==Credits && app.inv.chosen.bag==uint32_t(pos+1));
        CHECK(app.scroll<=pos/storeWidth && pos/storeWidth<app.scroll+d.grid.visible);
        CHECK(u.stash[Credits]==700 && u.stash.unitsAt(121)==200 && u.valid());
    }
    // Money in a carried bag remains an item. Moving it back updates
    // the spendable total without creating another stack or losing units.
    d.click(d.shelf(121),SDL_KMOD_LCTRL);
    CHECK(u.stash[Credits]==500 && u.gear.count(Credits)==200);
    d.click(d.grid.carried(readyCount),SDL_KMOD_LCTRL);
    CHECK(u.stash[Credits]==700 && u.stash.stackCount(Credits)==2 && u.valid());
}

void contractFlow() {
    Desk d;
    auto &app=d.app;
    auto &u=app.user();
    u=Profile{};
    auto click=[&](float x,float y) {
        d.click({x,y,1,1});
        switch(app.page) {
        case Shop:app.trade();break;
        case Bench:app.bench();break;
        case Facilities:app.facilityPage();break;
        case Pack:app.inventory();break;
        case Briefing:app.briefing();break;
        default:CHECK(false);
        }
        app.ui.data.clear();
        CHECK(!app.click);
    };
    for(int k=0;k<3;++k) {
        app.visit(Vale4);
        click(103+145*k,572); // Each of the three blockers is a live link.
        CHECK(app.page==Shop && app.contract==Mara3+k && app.vendor==k);
    }
    app.visit(Mara1);
    click(925,370); // Level two trauma kit.
    CHECK(app.contract==Mara2 && !u.accepted && u.stash[Credits]==200);
    app.show(Bench);
    click(1010,40);
    CHECK(app.page==Facilities && app.plant.tab==App::PlantView::Stations);
    click(800,39);
    CHECK(app.plant.tab==App::PlantView::Tools);
    click(1110,195);
    CHECK(app.page==Shop && app.contract==MedicalRun);
    u.done=storyMask|(1<<MedicalRun);
    click(210,578);
    CHECK(app.page==Facilities && app.plant.tab==App::PlantView::Tools);
    const int kits=u.stash[Trauma],bandages=u.stash[Bandage],patches=u.stash[Patch];
    click(1110,187);
    CHECK(u.stash[Trauma]==kits+1 && u.stash[Bandage]==bandages-2 && u.stash[Patch]==patches-1);
    click(335,39);
    CHECK(app.plant.tab==App::PlantView::Stations);

    // Leave a loose patch at the right site through the live inventory.
    app.visit(HomeVisit);
    click(142,575);
    CHECK(u.accepted==(1<<HomeVisit));
    click(142,575);
    CHECK(app.page==Briefing && app.game.bits.district==jobs[HomeVisit].district);
    click(1210,212);
    CHECK(app.jobPage==1);
    app.deploy();
    app.update(.02f);
    CHECK(app.alive && app.page==Raid);
    const int site=jobs[HomeVisit].site;
    app.me().pos=world(app.game.bits).sites[site];
    CHECK(app.dispatch({Action::Inspect,site}));
    app.show(Pack);
    finishSearch(app.game);
    const int before=app.pack().gear.count(Patch);
    CHECK(before>0 && !app.pack().found);
    click(d.grid.end-160,96);
    CHECK(app.pack().gear.count(Patch)==before-1 && app.pack().found==(1<<HomeVisit));
    app.show(Raid);
    app.game.settle(app.id,true);
    app.update(.02f);
    CHECK(app.page==Debrief && u.secured==(1<<HomeVisit));
    app.visit(app.recommended());
    CHECK(app.contract==HomeVisit);
    click(142,575);
    CHECK(u.done&(1<<HomeVisit));
}

void tradeStacks() {
    Desk d;
    auto &app=d.app;
    auto &game=app.game;
    auto &u=app.user();
    auto &s=u.stash;
    CHECK(s.add(Credits,200));
    auto click=[&](int x, int y) {
        d.click({float(x),float(y),1,1});
        if(app.page==Market) app.market(); else app.trade();
        app.ui.data.clear();
        CHECK(!app.click);
    };
    app.show(Shop);
    click(1140,104); // Ion
    CHECK(app.vendor==2);
    int credit=u.stash[Credits];
    for(Item k : {LumenShard,VesperRibbon,KiteSpark}) {
        credit-=game.lotPrice(k);
        // At level one Ion places the three standard lots beside the torch.
        click(k==VesperRibbon?834:1186,k==LumenShard?167:227);
        CHECK(u.stash[Credits]==credit && s[k]==stockLot(k) && u.valid());
    }
    CHECK(s.putStack(LumenShard,7,37));
    app.show(Market);
    click(1068,180); // Choose the seven, leave the twelve.
    CHECK(app.listingStack[LumenShard]==1);
    click(992,580);
    CHECK(app.ask==85);
    click(1138,180);
    CHECK(game.orders.size()==1 && game.orders[0].quantity==7 && game.orders[0].price==85);
    CHECK(s[LumenShard]==12 && !s.unitsAt(37));
    click(558,180); // Cancel the lot. It fits back into the twelve.
    CHECK(game.orders.empty() && s[LumenShard]==19 && s.stackCount(LumenShard)==1);
    CHECK(u.stash[Credits]==credit && u.valid());
    auto &other=game.user[1];
    const int theirs=other.stash[Credits];
    CHECK(game.command(1,{Action::List,LumenShard,14,{P::Store,LumenShard},{},0,7}));
    click(558,180); // Buy seven from the other runner.
    CHECK(game.orders.empty() && s[LumenShard]==26 && s.stackCount(LumenShard)==2);
    CHECK(u.stash[Credits]==credit-14 && other.stash[Credits]==theirs+14 && u.valid() && other.valid());
    CHECK(other.stash.add(VesperRibbon,10));
    for(int i=0;i<10;i++)
        CHECK(game.command(1,{Action::List,VesperRibbon,2,{P::Store,VesperRibbon},{},0,1}));
    for(int k=0;k<Count && s.slots()-s[Credits]<15;k++) if(isStackable(k) && !s[k]) CHECK(s.add(k));
    d.mouse({250,175,1,1});
    d.wheel(-1);
    CHECK(app.marketScroll==1 && !app.scroll);
    d.mouse({820,175,1,1});
    d.wheel(-1);
    CHECK(app.marketScroll==1 && app.scroll==1);
    const int first=game.orders[0].id, second=game.orders[1].id;
    click(558,180);
    CHECK(game.orders.size()==9 && game.orders[0].id==first && game.orders[1].id!=second);
    CHECK(s[VesperRibbon]==19 && u.valid() && other.valid());
}

void equipmentCopies() {
    Desk d;
    auto &app=d.app;
    auto &s=app.user().stash;
    auto &g=app.user().gear;
    CHECK(s.add(Cable,2) && s.place(Cable,17,true,1) && s.place(Cable,0,false,0));
    d.click(d.shelf(25)); // Lower square of the second, vertical cable.
    Slot second{P::Store,Cable,1};
    CHECK(app.inv.chosen==second && app.rotated(second) && app.slotUnits(second)==1);
    d.key(SDL_SCANCODE_R);
    CHECK(!s.turned(Cable,1) && s.anchor(Cable,1)==17 && s.anchor(Cable)==0);
    d.drag(d.shelf(18),d.shelf(30)); // Keep the grab offset.
    CHECK(s.anchor(Cable,1)==29 && s.copyAt(30)==1 && s.anchor(Cable)==0);
    d.drag(d.shelf(30),d.grid.carried(readyCount+1));
    CHECK(g.cells[readyCount]==Cable && s[Cable]==1 && s.anchor(Cable)==0);
    d.drag(d.grid.carried(readyCount+1),d.shelf(20));
    CHECK(!g.count(Cable) && s.anchor(Cable,1)==19 && s.anchor(Cable)==0);
    d.drag(d.shelf(0),d.grid.carried(readyCount));
    CHECK(s[Cable]==1 && s.anchor(Cable)==19 && g.count(Cable)==1);
    CHECK(s.add(Cable) && s.place(Cable,27,false,1));
    d.mouse(d.shelf(19),SDL_EVENT_MOUSE_BUTTON_DOWN);
    CHECK(s.take(Cable,0)); // The second cable inherited the first ordinal.
    d.mouse(d.grid.carried(readyCount+2),SDL_EVENT_MOUSE_BUTTON_UP);
    CHECK(!app.inv.dragging && s.anchor(Cable)==27 && g.count(Cable)==1);
    CHECK(app.user().valid());
}

void armourCopies() {
    Desk d;
    auto &app=d.app;
    auto &s=app.user().stash;
    auto &stock=app.user().stored;
    CHECK(s.add(Shell,2) && s.place(Shell,17,false,1));
    stock.setLoss(Pockets::storeKey(Shell),61);
    stock.setLoss(Pockets::storeKey(Shell,1),19);
    d.click(d.shelf(26));
    CHECK(app.inv.chosen.index==Shell && app.inv.chosen.bag==1);
    d.redraw();
    d.click(d.shelf(26),SDL_KMOD_LALT);
    CHECK(app.equipment().condition(Head)==81 && s[Shell]==1);
    CHECK(stock.lossAt(Pockets::storeKey(Shell))==61);
    d.drag(d.grid.wear(Head),d.shelf(30));
    CHECK(s[Shell]==2 && s.anchor(Shell,1)==30);
    CHECK(stock.lossAt(Pockets::storeKey(Shell,1))==19 && app.user().valid());
}

void sortingTable() {
    auto desk=std::make_unique<Desk>();
    auto &d=*desk;
    auto &app=d.app;
    auto &u=app.user();
    auto &s=u.stash;
    auto &t=u.table;
    auto &gear=u.gear;
    auto &g=app.game;
    const Slot box{P::Store,Survey},work{P::Table};
    CHECK(s.add(Survey) && s.place(Survey,24,false) && s.add(Courier));
    CHECK(s.putStack(Bandage,3,6) && s.add(Shell) && s.add(Vesper) && s.add(Flux));
    auto key=Pockets::storeKey(Survey);
    u.stored.setLoss(Pockets::storeKey(Shell),39);
    u.stored.setKit(Pockets::storeKey(Vesper),{Vesper,{Prism,None,None,None,None},11});
    CHECK(app.moveItem(Courier,{P::Store,Courier},{P::StoredBag,0,key}));
    CHECK(app.moveItem(Shell,{P::Store,Shell},{P::StoredBag,0,u.stored.get(key)->children[0]}));
    CHECK(u.valid());
    d.click({d.grid.end-179,84,82,28});
    d.redraw();
    CHECK(app.tableOpen && !app.tableMiddle);
    SortingLayout left(d.grid,false),middle(d.grid,true);
    d.click(d.shelf(33),SDL_KMOD_LSHIFT);
    CHECK(t[Survey]==1 && !s[Survey] && u.staged.get(key));
    const auto child=u.staged.get(key)->children[0];
    CHECK(u.staged.get(child)->loss[0]==39 && u.valid());
    d.drag(d.shelf(s.anchor(Vesper)),left.square(18,0));
    const auto frame=Pockets::storeKey(Vesper);
    CHECK(t.anchor(Vesper)==18 && u.staged.kitAt(frame).charge==11);
    d.drag(d.shelf(s.anchor(Flux)),left.square(19,0));
    CHECK(!s[Flux] && u.staged.kitAt(frame).fitted()==2);
    d.prompt(d.shelf(6),left.square(33,0));
    d.key(SDL_SCANCODE_2);d.key(SDL_SCANCODE_RETURN);
    CHECK(s[Bandage]==1 && t.unitsAt(33)==2);
    d.twice(left.square(t.anchor(Survey)+1,0));
    CHECK(!app.bagTrail.empty() && app.bagTrail.back().grid.place==P::TableBag);
    d.redraw();
    d.click(d.shelf(6),SDL_KMOD_LCTRL);
    CHECK(!s[Bandage] && u.staged.get(key)->used()>footprint(Courier).area());
    d.drag(middle.square(33,0),d.grid.pocket(4));
    CHECK(!t[Bandage] && u.staged.get(key)->units(4)==2);
    d.key(SDL_SCANCODE_ESCAPE);
    CHECK(app.tableOpen && app.bagTrail.empty());
    std::ostringstream encoded;
    CHECK(writeProfile(encoded,u));
    std::istringstream bytes(encoded.str());
    Profile saved;
    CHECK(readProfile(bytes,saved) && saved.table[Survey] && saved.staged.get(child)->loss[0]==39);
    CHECK(saved.staged.kitAt(frame).fitted()==2 && saved.staged.kitAt(frame).charge==11);
    auto copy=std::make_unique<Game>();
    Replication tx;
    CHECK(tx.refreshMarket(g,0) && receiveMarket(tx.market,*copy,0));
    auto &peer=copy->user[0];
    CHECK(peer.staged.kitAt(frame).fitted()==2 && peer.staged.get(child)->loss[0]==39);
    CHECK(peer.table[Survey] && peer.staged.get(key)->units(4)==2);
    CHECK(!tx.refreshMarket(g,0));
    d.click(left.dock);d.redraw();
    CHECK(app.tableMiddle);
    d.drag(middle.square(18,0),d.shelf(8));
    CHECK(!t[Vesper] && s.anchor(Vesper)==8 && u.stored.kitAt(frame).fitted()==2);
    d.click(middle.close);d.redraw();
    CHECK(!app.tableOpen && !t.slots() && u.staged.empty() && s[Survey]==1 && u.valid());
    CHECK(u.stored.get(key)->units(4)==2);
    CHECK(u.stored.get(u.stored.get(key)->children[0])->loss[0]==39);
    CHECK(app.moveItem(Survey,box,work));
    CHECK(app.moveItem(Survey,{P::Table,Survey},{P::Auto}));
    CHECK(gear.count(Survey)==1 && u.valid() && !t.slots());
    int cell=readyCount;
    while(cell<cellCount && gear.cells[cell]!=Survey)++cell;
    CHECK(cell<cellCount && app.moveItem(Survey,{P::Cell,cell},work));
    CHECK(g.command(0,{Action::Tidy}) && !t.slots() && u.valid());
    CHECK(app.moveItem(Survey,box,work));
    CHECK(g.command(0,{Action::Deploy}) && !t.slots() && s[Survey]==1);
    CHECK(!g.command(0,{Action::Move,Survey,-1,box,work}) && !g.command(0,{Action::Tidy}));
    g.settle(0,true);

    // Make a completely full stash, leave two pieces on the table and
    // free just one square. Closing must not partially return the first.
    u=Profile{};u.emptyStash();gear.set(9,None);
    CHECK(s.putStack(Bandage,maxStack(Bandage)*s.capacity()));
    CHECK(t.add(Torch) && t.add(Flux) && u.valid());
    CHECK(s.pullStack(Bandage,maxStack(Bandage)));
    app.show(Pack);
    CHECK(app.tableOpen && !app.closeTable() && app.tableOpen);
    app.show(Bench);
    CHECK(app.page==Bench && app.tableOpen);
    app.show(Base);
    CHECK(app.page==Pack && app.tableOpen);
    CHECK(!s[Torch] && !s[Flux] && t[Torch] && t[Flux] && u.valid());
    CHECK(!g.command(0,{Action::Deploy}) && g.problem==Problem::NoRoom && !g.a[0].hp);
    CHECK(s.pullStack(Bandage,3*maxStack(Bandage)));
    CHECK(app.closeTable() && !app.tableOpen && s[Torch] && s[Flux] && !t.slots() && u.valid());
}

void bagActions() {
    Desk d;
    auto &app=d.app;
    auto &u=app.user();
    auto &s=u.stash;
    CHECK(s.add(Survey,2) && s.place(Survey,24,false,0) && s.place(Survey,5,false,1));
    CHECK(s.putStack(Bandage,3,3));
    auto right=[&](Bounds b) {
        d.mouse(b,SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_BUTTON_RIGHT);
        d.mouse(b,SDL_EVENT_MOUSE_BUTTON_UP,SDL_BUTTON_RIGHT);
        CHECK(app.inv.panel==ItemPanel::Actions);
        d.redraw();
    };
    auto enter=[&] {d.key(SDL_SCANCODE_DOWN);d.key(SDL_SCANCODE_RETURN);};
    right(d.shelf(14));
    CHECK(app.bagTrail.empty() && app.inv.chosen.bag==1 && s[Survey]==2);
    d.key(SDL_SCANCODE_DOWN);
    enter(); // Open via the second context action.
    CHECK(app.bagTrail.size()==1 && app.selectedCopy(Survey)==1 && app.prioritizeBag);
    d.click(d.shelf(3),SDL_KMOD_LCTRL);
    auto root=Pockets::storeKey(Survey,1);
    CHECK(u.stored.get(root) && u.stored.get(root)->units(0)==3 && !s[Bandage]);
    auto target=d.grid.window();
    d.click({target.x+target.w-133,520,119,30});
    CHECK(!app.prioritizeBag);
    CHECK(s.add(Cable) && s.place(Cable,1,false));
    d.click(d.shelf(1),SDL_KMOD_LCTRL);
    CHECK(u.gear.count(Cable)==1 && u.stored.get(root)->used()==1);
    d.key(SDL_SCANCODE_ESCAPE);
    d.twice(d.shelf(6));
    CHECK(app.prioritizeBag && app.selectedCopy(Survey)==1);
    d.key(SDL_SCANCODE_ESCAPE);
    right(d.shelf(14));
    enter();
    CHECK(s[Survey]==1 && !app.bagTrail.size() && u.gear.wear(Backpack)==Courier);
    int cell=readyCount;
    while(cell<cellCount && u.gear.cells[cell]!=Survey)++cell;
    CHECK(cell<cellCount && u.packed.get(Pockets::cellKey(cell))->units(0)==3 && u.valid());
    d.twice(d.grid.carried(cell));
    CHECK(app.bagTrail.size()==1 && app.itemAt({P::CarriedBag,0,Pockets::cellKey(cell)})==Bandage);
    d.key(SDL_SCANCODE_ESCAPE);
    d.mouse(d.grid.carried(cell),SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_BUTTON_MIDDLE);
    CHECK(app.inv.panel==ItemPanel::Details);
    d.redraw();
    d.key(SDL_SCANCODE_ESCAPE);
    CHECK(app.inv.panel==ItemPanel::Closed && app.page==Pack);
    right(d.grid.carried(cell));
    enter();
    CHECK(s[Survey]==2 && u.stored.get(root)->units(0)==3 && u.valid());
    // A remote change renumbers the remaining full pack. The old menu
    // must close, not take the new occupant of that ordinal.
    right(d.shelf(24));
    CHECK(app.moveItem(Survey,{P::Store,Survey,0},{P::Auto}));
    CHECK(s[Survey]==1 && s.anchor(Survey)!=24);
    d.key(SDL_SCANCODE_RETURN);
    CHECK(app.inv.panel==ItemPanel::Closed && s[Survey]==1 && u.valid());
    right(d.shelf(s.anchor(Survey)));
    d.click(d.grid.wear(Backpack));
    CHECK(app.inv.panel==ItemPanel::Closed && u.gear.wear(Backpack)==Courier && u.valid());
}

void bagCopies() {
    Desk d;
    auto &app=d.app;
    auto &s=app.user().stash;
    CHECK(s.add(Survey,2) && s.place(Survey,24,false,0) && s.place(Survey,5,false,1));
    d.twice(d.shelf(14));
    CHECK(app.bagTrail.size()==1 && app.selectedCopy(Survey)==1);
    d.key(SDL_SCANCODE_LEFT);
    CHECK(app.selectedCopy(Survey)==0);
    d.drag(d.shelf(24),d.grid.pocket(0)); // Never silently substitute the spare.
    CHECK(s[Survey]==2 && app.user().stored.empty());
    d.drag(d.shelf(5),d.grid.pocket(0));
    CHECK(s[Survey]==1 && app.user().valid());
    auto root=app.user().stored.get(Pockets::storeKey(Survey));
    CHECK(root && root->cells[0]==Survey);
    d.drag(d.grid.pocket(0),d.shelf(29));
    CHECK(s[Survey]==2 && s.anchor(Survey,1)==29 && s.anchor(Survey)==24);
    CHECK(s.putStack(Bandage,3,4));
    d.drag(d.shelf(4),d.shelf(38)); // Directly into the second bag while the first is open.
    CHECK(app.slotUnits({P::StoredBag,0,Pockets::storeKey(Survey,1)})==3);
    CHECK(app.slotUnits({P::StoredBag,0,Pockets::storeKey(Survey)})==0);
    d.key(SDL_SCANCODE_RIGHT);
    d.redraw();
    CHECK(app.selectedCopy(Survey)==1 && app.user().valid());
}

void directDeposits() {
    Desk d;
    auto &app=d.app;
    auto &u=app.user();
    auto &s=u.stash;
    auto &l=u.gear;
    CHECK(s.add(Survey) && s.place(Survey,24,false));
    CHECK(s.add(Courier) && s.place(Courier,4,false));
    CHECK(s.add(Webbing) && s.place(Webbing,14,false));
    CHECK(s.putStack(Bandage,3,0) && s.putStack(Bandage,3,1));
    CHECK(s.add(Cable) && s.place(Cable,18,true));
    // Clicks on continuation squares, including a rig nested two deep.
    d.drag(d.shelf(13),d.shelf(32));
    d.twice(d.shelf(24));
    CHECK(app.bagTrail.size()==1);
    d.drag(d.shelf(23),d.grid.pocket(7));
    d.twice(d.grid.pocket(1));
    CHECK(app.bagTrail.size()==2);
    d.drag(d.shelf(0),d.grid.pocket(7));
    d.drag(d.shelf(1),d.grid.pocket(0));
    d.drag(d.shelf(18),d.grid.pocket(6));
    d.twice(d.grid.pocket(1));
    CHECK(app.bagTrail.size()==3 && app.bagTrail.back().type==Webbing);
    const auto grid=app.bagTrail.back().grid;
    auto *p=app.pocket(grid);
    CHECK(p && p->capacity()==6 && p->units(0)==4 && p->units(1)==2 && p->cells[2]==Cable);
    CHECK(p->used()==4 && !p->turned(2) && !s[Cable] && !s[Bandage]);
    d.redraw();
    d.click(d.grid.pocket(0),SDL_KMOD_LCTRL);
    CHECK(s[Bandage]==4 && !app.pocket(grid)->units(0));
    d.key(SDL_SCANCODE_ESCAPE);
    CHECK(app.bagTrail.size()==2);
    // Equip a loaded rig from the open bag. Its old contents stay
    // inside the specific displaced rig, down to individual units.
    d.click(d.grid.pocket(0),SDL_KMOD_LALT);
    CHECK(l.wear(Rig)==Webbing && l.units(5)==2 && l.cells[6]==Cable);
    auto *parent=app.pocket(app.bagTrail.back().grid);
    CHECK(parent && parent->cells[0]==Webbing);
    CHECK(u.stored.get(parent->children[0])->cells[0]==Cell);
    app.popBag(true);
    d.drag(d.shelf(s.stackPos(Bandage)),d.grid.wear(Rig));
    CHECK(l.ready(Bandage)==7 && !s[Bandage]);
    d.drag(d.grid.wear(Rig),d.shelf(10));
    CHECK(!l.count(Cable) && l.wear(Rig)==None && l.ready(Bandage)==1 && s[Webbing]==1);
    CHECK(!app.game.command(0,{Action::Sell,Webbing}) && app.game.problem==Problem::Loaded);
    d.drag(d.shelf(19),d.grid.wear(Rig));
    CHECK(l.count(Cable)==1 && l.ready(Bandage)==7 && u.valid());
    d.twice(d.grid.wear(Rig));
    CHECK(app.bagTrail.size()==1 && app.bagTrail.back().grid.index==pocketCount);
    d.redraw();
    d.click(d.grid.pocket(3),SDL_KMOD_LCTRL);
    CHECK(s[Cable]==1 && !l.count(Cable) && u.valid());
    app.popBag(true);
    d.drag(d.shelf(s.anchor(Cable)),d.grid.wear(Backpack));
    CHECK(l.cells[readyCount]==Cable && u.valid());
}

void directFitting() {
    Desk d;
    auto &app=d.app;
    auto &u=app.user();
    auto &s=u.stash;
    CHECK(s.add(Vesper,2) && s.place(Vesper,25,true,1) && s.place(Vesper,8,false,0));
    CHECK(s.add(Flux) && s.add(Hush) && s.add(Echo) && s.add(Reservoir) && s.add(Prism));
    const Slot first{P::Store,Vesper},second{P::Store,Vesper,1};
    Kit charged{Vesper}; charged.charge=9;
    u.stored.setKit(Pockets::storeKey(Vesper,1),charged);
    // The stock copy and the second, rotated, charged copy share a name.
    d.drag(d.shelf(s.anchor(Echo)),d.shelf(50));
    CHECK(s[Echo] && app.game.problem==Problem::Incompatible);
    d.mouse(d.shelf(s.anchor(Flux)),SDL_EVENT_MOUSE_BUTTON_DOWN);
    d.mouse(d.shelf(50));
    d.redraw();
    CHECK(s[Flux] && !app.itemKit(second).fitted());
    d.mouse(d.shelf(50),SDL_EVENT_MOUSE_BUTTON_UP);
    CHECK(!s[Flux] && app.itemKit(second).has(Flux) && app.itemKit(second).charge==9);
    CHECK(!app.itemKit(first).fitted() && !app.equipment().arms[Sling].has(Flux));
    d.drag(d.shelf(s.anchor(Hush)),d.shelf(25));
    CHECK(s[Hush] && app.game.problem==Problem::Incompatible);
    d.drag(d.shelf(s.anchor(Reservoir)+1),d.shelf(26));
    CHECK(s[Reservoir] && app.game.problem==Problem::SocketFull);
    d.drag(d.shelf(s.anchor(Echo)),d.shelf(34));
    CHECK(app.itemKit(second).has(Echo) && !s[Echo] && u.valid());
    CHECK(s.add(Survey) && s.place(Survey,29,false));
    d.drag(d.shelf(25),d.shelf(29));
    d.twice(d.shelf(29));
    CHECK(!app.bagTrail.empty());
    d.drag(d.shelf(s.anchor(Prism)),d.grid.pocket(9));
    auto weapon=app.bagTrail.back().grid;
    weapon.index=0;
    CHECK(!s[Prism] && app.itemKit(weapon).fitted()==3 && app.itemKit(weapon).charge==9);
    CHECK(s.add(Torch));
    d.drag(d.grid.pocket(0),d.grid.carried(readyCount));
    d.drag(d.shelf(s.anchor(Torch)),d.grid.carried(readyCount+9));
    CHECK(!s[Torch] && app.itemKit({P::Cell,readyCount}).fitted()==4 && u.valid());
    app.popBag(true);
    d.drag(d.shelf(s.anchor(Hush)),d.grid.wear(Sling));
    CHECK(!s[Hush] && u.gear.arms[Sling].has(Hush) && u.valid());
}

void splitAndMerge() {
    Desk d;
    auto &app=d.app;
    auto &s=app.user().stash;
    auto &g=app.user().gear;
    CHECK(s.putStack(LumenShard,22,0) && s.putStack(LumenShard,17,8));
    CHECK(s.putStack(LumenShard,6,s.capacity()-1));
    auto cell=d.grid.carried(readyCount+1);
    d.split(d.shelf(8),cell);
    CHECK(app.inv.source.index==LumenShard && app.inv.source.bag==9 && app.inv.quantity==8);
    d.wheel(.5f);
    d.wheel(.5f);
    CHECK(app.inv.quantity==9 && app.scroll==0);
    d.wheel(19);
    CHECK(app.inv.quantity==17);
    d.wheel(-35);
    CHECK(app.inv.quantity==1);
    d.wheel(6);
    d.redraw();
    CHECK(s.unitsAt(8)==17 && !g.units(readyCount+1));
    d.mouse(cell,SDL_EVENT_MOUSE_BUTTON_UP);
    CHECK(s.unitsAt(8)==10 && s.unitsAt(0)==22 && g.units(readyCount+1)==7);
    d.drag(cell,d.shelf(0)); // Only two fit.
    CHECK(s.unitsAt(0)==24 && g.units(readyCount+1)==5);
    d.drag(d.shelf(8),d.shelf(1));
    CHECK(!s.unitsAt(8) && s.unitsAt(1)==10 && s.unitsAt(0)==24);
    d.drag(cell,d.shelf(1));
    CHECK(s.unitsAt(1)==15 && g.count(LumenShard)==0);
    d.split(d.shelf(0),d.shelf(1)); // An exact split cannot overfill.
    d.mouse(d.shelf(1),SDL_EVENT_MOUSE_BUTTON_UP);
    CHECK(s.unitsAt(0)==24 && s.unitsAt(1)==15);
    d.drag(d.shelf(0),d.shelf(1));
    CHECK(s.unitsAt(0)==15 && s.unitsAt(1)==24);
    app.scroll=int(s.rowLimit)-InventoryLayout::visible;
    auto end=d.shelf(s.capacity()-1);
    d.click(end,SDL_KMOD_LCTRL);
    CHECK(!s.unitsAt(s.capacity()-1) && g.count(LumenShard)==6 && s[LumenShard]==39);
    CHECK(app.user().valid());
}

void typedAndNested() {
    Desk d;
    auto &app=d.app;
    auto &s=app.user().stash;
    auto &g=app.user().gear;
    CHECK(s.putStack(VesperRibbon,54,0) && s.putStack(KiteSpark,32,1));
    CHECK(s.putStack(LumenShard,24,2) && s.putStack(VesperRibbon,47,3));
    CHECK(s.add(Survey) && s.arrange());
    Slot host{P::Store,Survey};
    app.openBag(host);
    d.drag(d.shelf(0),d.grid.pocket(5));
    Slot slot{P::StoredBag,5,Pockets::storeKey(Survey)};
    CHECK(app.slotUnits(slot)==54 && app.pocket(slot)->used()==1);
    CHECK(std::abs(app.bagWeight(host)-items[Survey].kg-54*items[VesperRibbon].kg)<.0001f);
    d.drag(d.grid.pocket(5),d.shelf(3));
    CHECK(app.slotUnits(slot)==47 && s.unitsAt(3)==54);
    d.split(d.grid.pocket(5),d.grid.pocket(4));
    d.wheel(-3);
    d.redraw();
    d.mouse(d.grid.pocket(4),SDL_EVENT_MOUSE_BUTTON_UP);
    CHECK(app.slotUnits(slot)==27 && app.pocket(slot)->units(4)==20);
    d.drag(d.grid.pocket(4),d.grid.carried(readyCount));
    CHECK(g.count(VesperRibbon)==20 && app.slotUnits(slot)==27 && g.cargo()==1);
    app.popBag(true);
    float worn=items[Courier].kg+20*items[VesperRibbon].kg;
    CHECK(std::abs(app.bagWeight({P::Wear,Backpack})-worn)<.0001f);
    d.click(d.shelf(2),SDL_KMOD_LALT);
    CHECK(g.arms[Sling].charge==12 && s.unitsAt(2)==12 && !g.count(LumenShard));
    d.click(d.shelf(2),SDL_KMOD_LCTRL);
    CHECK(g.count(LumenShard)==12 && g.count(VesperRibbon)==20);
    auto before=g.quick;
    d.drag(d.shelf(1),d.grid.key(5));
    CHECK(g.quick==before && s.unitsAt(1)==32);
    d.drag(d.shelf(1),d.grid.wear(Sling));
    CHECK(g.arms[Sling].charge==12 && s.unitsAt(1)==32);
    CHECK(app.user().valid());
}

void cancellation() {
    Desk d;
    auto &app=d.app;
    auto &s=app.user().stash;
    CHECK(s.putStack(KiteSpark,32,5) && s.putStack(KiteSpark,15,6));
    d.mouse(d.shelf(6),SDL_EVENT_MOUSE_BUTTON_DOWN);
    d.mouse(d.shelf(7));
    d.key(SDL_SCANCODE_LSHIFT,SDL_KMOD_LSHIFT);
    CHECK(app.inv.quantity==7);
    d.key(SDL_SCANCODE_ESCAPE);
    CHECK(app.inv.held==None && s.unitsAt(6)==15 && !s.unitsAt(7));
    d.split(d.shelf(6),d.shelf(7));
    CHECK(s.pullStack(KiteSpark,15,6)); // Another player took this pile.
    d.mouse(d.shelf(7),SDL_EVENT_MOUSE_BUTTON_UP);
    CHECK(s.unitsAt(5)==32 && s.unitsAt(7)==0 && app.inv.held==None);
    d.click(d.shelf(5));
    d.key(SDL_SCANCODE_R);
    CHECK(s.unitsAt(5)==32 && !s.turned(KiteSpark));
    CHECK(app.user().valid());
}
void refusedLot() {
    Desk d;
    auto &app=d.app;
    auto &s=app.user().stash;
    const int cash=app.user().stash[Credits];
    CHECK(s.putStack(KiteSpark,1,13));
    d.mouse(d.shelf(13),SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_BUTTON_RIGHT);
    d.mouse(d.shelf(13),SDL_EVENT_MOUSE_BUTTON_UP,SDL_BUTTON_RIGHT);
    d.key(SDL_SCANCODE_UP);
    d.key(SDL_SCANCODE_RETURN);
    CHECK(app.inv.panel==ItemPanel::Buyers && !app.inv.quote);
    d.key(SDL_SCANCODE_RIGHT);
    d.key(SDL_SCANCODE_RETURN);
    CHECK(app.inv.panel==ItemPanel::Offer && app.inv.buyer==0 && !app.inv.quote);
    d.redraw();
    d.key(SDL_SCANCODE_LEFT);
    d.key(SDL_SCANCODE_RETURN); // The alternative to asking again is keeping the lot.
    CHECK(app.inv.panel==ItemPanel::Closed && s.unitsAt(13)==1 && app.user().stash[Credits]==cash);
    CHECK(!app.game.command(0,{Action::Sell,KiteSpark,0,{Place::Store,KiteSpark,14},{},0,1,None,0}));
    CHECK(s.unitsAt(13)==1 && app.user().stash[Credits]==cash && app.user().valid());
}
void saleAndPrime() {
    Desk d;
    auto &app=d.app;
    auto &s=app.user().stash;
    auto &g=app.user().gear;
    CHECK(s.putStack(LumenShard,24,2) && s.putStack(LumenShard,7,13));
    d.click(d.shelf(13));
    CHECK(app.inv.chosen.bag==14);
    int cash=app.user().stash[Credits], value=app.game.traderOffer(2,LumenShard,0,7);
    d.click({d.grid.right+343,532,20,14});
    d.redraw();
    CHECK(app.inv.panel==ItemPanel::Buyers && app.inv.buyer<0 && !app.inv.quote);
    auto choose=[&](int who) {
        CHECK(app.inv.panel==ItemPanel::Buyers && app.inv.quote==0);
        for(int i=0;i<=who;i++)d.key(SDL_SCANCODE_DOWN);
        d.key(SDL_SCANCODE_RETURN);
        CHECK(app.inv.panel==ItemPanel::Offer && app.inv.buyer==who);
        CHECK(app.inv.quote==app.game.traderOffer(who,LumenShard,0,7));
        CHECK(s.unitsAt(13)==7 && app.user().stash[Credits]==cash);
        d.redraw();
    };
    choose(0);
    CHECK(app.inv.quote<value);
    d.key(SDL_SCANCODE_DOWN);
    d.key(SDL_SCANCODE_RETURN); // Ask another trader. No previous offer is visible.
    choose(1);
    d.key(SDL_SCANCODE_ESCAPE);
    CHECK(app.inv.panel==ItemPanel::Closed && s.unitsAt(13)==7 && app.user().stash[Credits]==cash);
    auto popup=[&] {
        d.mouse(d.shelf(13),SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_BUTTON_RIGHT);
        d.mouse(d.shelf(13),SDL_EVENT_MOUSE_BUTTON_UP,SDL_BUTTON_RIGHT);
        CHECK(app.inv.panel==ItemPanel::Actions && !app.inv.quote);
        d.key(SDL_SCANCODE_UP); // Sell to trader is the last context action.
        d.key(SDL_SCANCODE_RETURN);
        choose(2);
    };
    popup();
    app.game.prices[LumenShard]=2;
    d.key(SDL_SCANCODE_UP);
    CHECK(app.inv.panel==ItemPanel::Closed && !app.inv.quote && s.unitsAt(13)==7 && app.user().stash[Credits]==cash);
    app.game.prices[LumenShard]=1;
    popup();
    CHECK(app.inv.quote==value);
    Bounds yes{std::floor((app.ui.w-598)/2)+304,443,278,41};
    d.mouse(yes,SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_BUTTON_LEFT,2);
    CHECK(s.unitsAt(13)==7 && app.user().stash[Credits]==cash);
    d.click(yes);
    CHECK(app.inv.panel==ItemPanel::Closed && !app.inv.quote);
    CHECK(s.unitsAt(2)==24 && !s.unitsAt(13) && app.user().stash[Credits]==cash+value);
    auto frame=d.grid.wear(Sling);
    d.split(d.shelf(2),frame);
    d.wheel(-7);
    auto kg=g.weight();
    d.mouse(frame,SDL_EVENT_MOUSE_BUTTON_UP);
    CHECK(g.arms[Sling].charge==5 && s.unitsAt(2)==19);
    CHECK(std::abs(g.weight()-kg-5*items[LumenShard].kg)<.0001f);
    d.drag(d.shelf(2),frame);
    CHECK(g.arms[Sling].charge==12 && s.unitsAt(2)==12 && app.user().valid());
}
void chargeUI() {
    Desk d;
    auto &app=d.app;
    auto &u=app.user();
    auto &arm=u.gear.arms[Sling];
    CHECK(u.stash.add(LumenCinder,15));
    arm.charge=5;
    app.show(Bench);
    app.mx=457;app.my=333;
    app.bench();
    CHECK(arm.ammo()==LumenShard && u.stash[LumenCinder]==15);
    d.click({457,333,1,1});
    app.bench();
    CHECK(!app.click && arm.ammo()==LumenCinder && arm.charge==12 && u.stash[LumenShard]==5);
    CHECK(app.moveItem(LumenShard,{P::Store,LumenShard},{P::Cell,readyCount}));
    app.show(Briefing);
    d.key(SDL_SCANCODE_RETURN);
    app.update(.016f);
    CHECK(app.alive && app.pack().kit().ammo()==LumenCinder);
    for(int i=clients;i<actors;i++) app.game.a[i].hp=0;
    d.key(SDL_SCANCODE_R);
    CHECK(!app.pack().reload);
    d.key(SDL_SCANCODE_R,SDL_KMOD_LSHIFT);
    CHECK(app.pack().reload && app.pack().changeLoad);
    for(int i=0;i<150;i++) app.game.step();
    CHECK(app.pack().kit().ammo()==LumenShard && app.pack().energy()==5 &&
          app.pack().gear.count(LumenCinder)==12);
}

void workshopOwnership() {
    Desk d;
    auto &app=d.app;
    auto &u=app.user();
    u=Profile{};
    auto &arm=u.gear.arms[Sling];
    app.show(Bench);

    // Tag glyphs so the headless UI can check the labels actually drawn,
    // including the comparison above the weapon and the socket names.
    for(auto *font:{&app.ui.body,&app.ui.display})
        for(int c=32;c<127;c++)font->glyph[c]={float(c),0,1,1,0,0,1};
    auto hover=[&](float y) {
        d.mouse({app.ui.w-100,y,1,1});
        app.ui.data.clear();
        app.bench();
        string text;
        for(size_t i=0;i<app.ui.data.size();i+=6) {
            const float u=app.ui.data[i].u;
            if(u>=32 && u<127)text+=char(u);
        }
        return text;
    };
    auto contains=[](const string &text,const string &name) {
        return text.find(name)!=string::npos;
    };
    // On a fresh profile, the old first and last visible catalogue rows
    // must not contribute a model, a hover comparison or a locked part.
    app.scroll=100;
    auto empty=hover(149);
    CHECK(app.scroll==0 && contains(empty,"NO LOOSE MODULES"));
    CHECK(!contains(empty,"PREVIEW") && !contains(empty,"Prism"));
    CHECK(hover(485)==empty);
    app.benchSlot=0;
    auto filtered=hover(149);
    CHECK(contains(filtered,"NO MODULES FOR THIS SOCKET") && !contains(filtered,"Oracle"));
    CHECK(contains(filtered,"FIELD SWAP"));
    app.benchSlot=coilSlot;
    auto coils=hover(149);
    CHECK(contains(coils,"WORKBENCH ONLY") && contains(coils,"Dusk Lv 2") && contains(coils,"Redline Lv 4"));
    // Opt in to compatible previews. A click on an unowned part can
    // neither fit the preview nor buy it, even after unlocking the offer.
    const float catalogue=(app.ui.w*.56f+app.ui.w-52)*.5f;
    d.click({catalogue,571,1,1});
    app.bench();
    CHECK(app.work.catalogue && !app.click);
    auto missing=hover(149);
    CHECK(contains(missing,"Dusk coil") && contains(missing,"Redline coil") && contains(missing,"PREVIEW"));
    CHECK(contains(missing,"weapon crates") && !contains(missing,"SWAP"));
#ifdef DC_FULL_DISTRICTS
    CHECK(contains(missing,"Ion Lv 2") && contains(missing,jobs[Ion2].name));
    CHECK(contains(hover(191),jobs[Ion4].name));
#endif
    for(int unlocked:{0,storyMask}) {
        u.done=unlocked;
        const auto cash=u.stash[Credits];
        d.click({app.ui.w-100,149,1,1});
        app.bench();
        CHECK(!app.click && !arm.has(DuskCoil) && !u.stash[DuskCoil] && u.stash[Credits]==cash);
    }
    u.done=0;
    app.benchSlot=4;
#ifdef DC_FULL_DISTRICTS
    CHECK(contains(hover(191),jobs[DeadSpot].name));
#endif
    d.click({catalogue,571,1,1});
    app.bench();
    CHECK(!app.work.catalogue && !app.click);
    app.benchSlot=0;
    CHECK(u.stash.add(Oracle));
    auto owned=hover(149);
    CHECK(contains(owned,"Oracle") && contains(owned,"PREVIEW") && !contains(owned,"Prism"));
    CHECK(arm.parts[0]==None && u.stash[Oracle]==1);
    d.click({app.ui.w-100,149,1,1});
    app.bench();
    CHECK(!app.click && arm.has(Oracle) && !u.stash[Oracle]);
    auto fitted=hover(149);
    CHECK(contains(fitted,"Oracle") && contains(fitted,"FITTED") && !contains(fitted,"PREVIEW"));
    CHECK(u.stash.add(Prism));
    CHECK(contains(hover(149),"SWAP"));
    CHECK(u.stash.take(Prism));
    auto removed=hover(149);
    CHECK(!contains(removed,"Prism") && !contains(removed,"PREVIEW"));
    // A part fitted to the sling is not a loose part for another weapon.
    d.click({100,104,1,1});
    app.bench();
    CHECK(u.gear.active==Holster && app.benchSlot==-1);
    auto other=hover(149);
    CHECK(!contains(other,"Oracle") && contains(other,"NO LOOSE MODULES"));
    CHECK(u.stash.add(Choke));
    auto locked=hover(149);
    CHECK(contains(locked,"Choke") && contains(locked,"LOCKED") && !contains(locked,"PREVIEW"));
    CHECK(arm.has(Oracle) && u.valid());
}

void workshopCopies() {
    Desk d;
    auto &app=d.app;
    auto &u=app.user();
    u.gear={};
    CHECK(u.stash.add(Lumen,2) && u.stash.add(DuskCoil));
    const auto item=d.shelf(u.stash.anchor(Lumen,1));
    d.mouse(item,SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_BUTTON_RIGHT);
    d.mouse(item,SDL_EVENT_MOUSE_BUTTON_UP,SDL_BUTTON_RIGHT);
    CHECK(app.inv.panel==ItemPanel::Actions);
    d.redraw();
    d.key(SDL_SCANCODE_DOWN); // Take
    d.key(SDL_SCANCODE_DOWN); // Mod weapon
    d.key(SDL_SCANCODE_RETURN);
    const Slot second{Place::Store,Lumen,1},first{Place::Store,Lumen,0};
    CHECK(app.page==Bench && app.work.target==second && app.work.frame==Lumen);
    const float right=app.ui.w-52;
    auto pick=[&](float x,float y) {
        d.click({x,y,1,1});
        app.bench();
        app.ui.data.clear();
        CHECK(app.page==Bench && !app.click && u.valid());
    };
    pick(90,420);
    CHECK(app.work.handling);
    pick(90,380);
    CHECK(!app.work.handling);
    pick(right-44,149);
    CHECK(u.weapon(second).has(DuskCoil) && !u.weapon(first).has(DuskCoil));
    auto save=[&] {
        pick(right-100,570);
        CHECK(app.work.naming);
        for(auto key:{SDL_SCANCODE_F,SDL_SCANCODE_O,SDL_SCANCODE_G,SDL_SCANCODE_SPACE,SDL_SCANCODE_1})
            d.key(key);
        CHECK(app.work.name=="FOG 1" && !app.benchSpin && !app.benchTilt);
        d.key(SDL_SCANCODE_RETURN);
    };
    save();
    CHECK(!app.work.naming && app.work.presets && string(u.builds[0].name.data())=="FOG 1");
    CHECK(u.builds[0].parts==u.weapon(second).parts);
    pick(right-100,152); // strip back to factory
    CHECK(!u.weapon(second).has(DuskCoil) && u.stash[DuskCoil]==1);
    pick(right-100,227); // apply the saved build
    CHECK(u.weapon(second).has(DuskCoil) && !u.stash[DuskCoil]);
    save();
    CHECK(app.work.naming && app.work.overwrite);
    d.key(SDL_SCANCODE_RETURN);
    CHECK(!app.work.naming && u.builds[1].frame==None);
    pick(right-26,227);
    CHECK(app.work.deleting==0);
    pick(right-100,227);
    CHECK(u.builds==BuildBook{} && u.weapon(second).has(DuskCoil));
    pick(app.ui.w*.51f,107);
    CHECK(app.work.rack);
    pick(140,210);
    CHECK(app.work.target==first && !app.work.rack);
    app.show(Pack);
    d.click(item);
    d.redraw();
    CHECK(app.inv.chosen==second);
    const float tx=d.grid.right+79;
    const auto tab=std::floor((d.grid.end-tx-12)/4)-4;
    d.click({tx+std::min(tab,111.f)+std::min(tab,96.f)+16,537,1,1});
    d.redraw();
    CHECK(app.page==Bench && app.work.target==second);
    app.show(Pack);
    d.twice(item);
    CHECK(app.page==Bench && app.work.target==second);
    app.show(Base);
    app.alive=true;
    app.modWeapon(second);
    CHECK(app.page==Base);
}
void workshopInspection() {
    Desk d;
    auto &app=d.app;
    auto &u=app.user();
    u.gear={};
    u.gear.active=Sling;
    auto &arm=u.gear.arms[Sling];
    arm.frame=Shrike;
    arm.parts[1]=Drum;
    arm.parts[6]=Rake;
    arm.choose(Fray);
    arm.charge=uint8_t(arm.capacity());
    CHECK(u.stash.add(QuickMag));
    app.show(Bench);
    auto choose=[&](float x,float y) {
        d.click({x,y,1,1});
        app.ui.data.clear();
        app.bench();
        CHECK(!app.click && u.valid());
    };
    const float mid=app.ui.w/2;
    const float tab=(app.ui.w*.56f-64)/6;
    const float fit=app.ui.w-100;
    const auto before=arm.parts;
    choose(mid-156,39); // Hands and explode are mutually exclusive.
    CHECK(app.inspection.mode==DeviceInspection::Hands && !app.benchLarge);
    choose(mid-53,39);
    CHECK(app.inspection.mode==DeviceInspection::Exploded);
    for(int i=0;i<22;i++)app.update(.016f);
    CHECK(app.inspection.spread==1 && arm.parts==before && u.stash[QuickMag]==1);
    choose(mid+52,39);
    CHECK(app.benchLarge);
    // Drag over the old stats and ammo area. The expanded preview consumes
    // the gesture, even when the cursor moves over the fit button.
    d.mouse({300,413,1,1},SDL_EVENT_MOUSE_BUTTON_DOWN);
    CHECK(app.benchDrag);
    SDL_Event e{};
    e.type=SDL_EVENT_MOUSE_MOTION;
    e.motion.x=fit;e.motion.y=148;e.motion.xrel=80;e.motion.yrel=-180;
    app.event(e);
    CHECK(app.inspection.yaw>DeviceInspection::startYaw+.5f && app.inspection.pitch<0);
    d.mouse({fit,148,1,1},SDL_EVENT_MOUSE_BUTTON_UP);
    app.bench();
    CHECK(!app.benchDrag && !app.click && arm.parts==before);
    choose(mid+155,39);
    CHECK(app.inspection.yaw==DeviceInspection::startYaw && app.inspection.pitch==DeviceInspection::startPitch);
    d.key(SDL_SCANCODE_UP);d.key(SDL_SCANCODE_D);app.update(.05f);
    CHECK(app.inspection.yaw>DeviceInspection::startYaw && app.inspection.pitch<DeviceInspection::startPitch);
    d.key(SDL_SCANCODE_UP,SDL_KMOD_NONE,false);
    d.key(SDL_SCANCODE_D,SDL_KMOD_NONE,false);
    CHECK(!app.benchSpin && !app.benchTilt);
    d.key(SDL_SCANCODE_HOME);
    CHECK(app.inspection.pitch==DeviceInspection::startPitch);
    d.mouse({238,240,1,1});
    d.wheel(1);
    CHECK(app.inspection.zoom>1 && app.inspection.panX>0 && app.inspection.panY>0 && !app.scroll);
    d.wheel(-1);
    CHECK(app.inspection.zoom==1 && app.inspection.panX==0 && app.inspection.panY==0);
    d.key(SDL_SCANCODE_EQUALS);
    CHECK(app.inspection.zoom>1 && !app.inspection.panX);
    d.key(SDL_SCANCODE_LSHIFT,SDL_KMOD_LSHIFT);
    d.mouse({228,314,1,1},SDL_EVENT_MOUSE_BUTTON_DOWN);
    app.event(e);
    d.mouse({fit,148,1,1},SDL_EVENT_MOUSE_BUTTON_UP);
    d.key(SDL_SCANCODE_LSHIFT,SDL_KMOD_NONE,false);
    CHECK(app.inspection.panX>0 && app.inspection.panY<0 && app.inspection.pitch==DeviceInspection::startPitch);
    d.key(SDL_SCANCODE_HOME);
    CHECK(app.inspection.zoom==1 && app.inspection.panX==0 && app.inspection.panY==0);
    choose(52+3.5f*tab,603);
    CHECK(app.benchSlot==9 && !arm.has(QuickMag));
    choose(fit,149);
    CHECK(arm.has(QuickMag) && arm.capacity()==36 && !u.stash[QuickMag] && u.stash[Fray]==2);
    choose(mid-156,39);
    for(int i=0;i<22;i++)app.update(.016f);
    CHECK(app.inspection.mode==DeviceInspection::Hands && app.inspection.spread==0);
    choose(fit,149);
    CHECK(!arm.has(QuickMag) && u.stash[QuickMag]==1 && arm.parts==before);
    d.key(SDL_SCANCODE_ESCAPE);
    CHECK(app.page==Bench && !app.benchLarge && app.benchSlot==9);
    d.key(SDL_SCANCODE_ESCAPE);
    CHECK(app.page==Base);
    app.show(Bench);
    CHECK(app.inspection.mode==DeviceInspection::Assembled && app.benchSlot==-1);
}

void workshopSockets() {
    Desk d;
    auto &app=d.app;
    auto &u=app.user();
    u.gear={};
    u.gear.active=Sling;
    auto &arm=u.gear.arms[Sling];
    arm.frame=Keel;
    arm.charge=uint8_t(arm.capacity());
    CHECK(u.stash.add(Lance) && u.stash.add(Stub) && u.stash.add(Flywheel));
    CHECK(u.stash.add(QuickMag) && u.stash.add(WellMag));
    app.show(Bench);
    auto choose=[&](float x,float y) {
        d.click({x,y,1,1});
        app.bench();
        app.ui.data.clear();
        CHECK(!app.click && u.valid());
    };
    const float edge=app.ui.w*.56f-16, rightColumn=(edge+52)/2+19;
    const float fit=app.ui.w-100;
    choose(rightColumn,524);
    CHECK(app.benchSlot==8);
    choose(fit,149);
    CHECK(arm.has(Lance) && !u.stash[Lance]);
    choose(fit,191);
    CHECK(arm.has(Stub) && u.stash[Lance]==1 && !u.stash[Stub]);
    choose(edge-32,524);
    CHECK(!arm.has(Stub) && u.stash[Stub]==1);
    choose(80,502);
    CHECK(app.benchSlot==1);
    choose(fit,149); // Flywheel is the only owned core.
    CHECK(arm.has(Flywheel) && arm.charge==4 && u.stash[LumenShard]==2);
    choose(rightColumn,553);
    CHECK(app.benchSlot==9);
    choose(fit,149); // Magazine and core changes accumulate.
    CHECK(arm.has(QuickMag) && arm.has(Flywheel) && arm.charge==2 && u.stash[LumenShard]==4);
    choose(fit,191);
    CHECK(arm.has(WellMag) && arm.capacity()==10 && arm.charge==2 && u.stash[QuickMag]==1);
    choose(edge-32,553);
    CHECK(!arm.has(WellMag) && arm.capacity()==4 && arm.charge==2 && u.stash[WellMag]==1);
    CHECK(u.stash.add(DuskCoil) && u.stash.add(RedlineCoil));
    choose(rightColumn,582);
    CHECK(app.benchSlot==coilSlot);
    choose(fit,149);
    CHECK(arm.has(DuskCoil) && !u.stash[DuskCoil] && kitLabel(arm).find("DUSK")!=string::npos);
    CHECK(arm.shots()==3 && arm.fullShots()==6);
    choose(fit,191);
    CHECK(arm.has(RedlineCoil) && u.stash[DuskCoil] && kitLabel(arm).find("REDLINE")!=string::npos);
    CHECK(arm.shots()==1 && arm.fullShots()==2);
    choose(edge-32,582);
    CHECK(arm.parts[coilSlot]==None && arm.shots()==2 && u.stash[RedlineCoil]);
    choose(fit,106);
    CHECK(app.benchSlot==-1 && app.scroll==0);
    // Paging is based on owned parts, including the fitted Flywheel.
    for(Item k:{Prism,Oracle,Pinpoint,Horizon,Reservoir,Flux,Drum,Hush,Surge,Choke,Veil,Echo,Glass})
        CHECK(u.stash.add(k));
    choose(app.ui.w-72,106);
    CHECK(app.scroll==9);
    choose(app.ui.w-210,106);
    CHECK(app.scroll==0);
}

void specimenControls() {
    Desk d;
    auto &app=d.app;
    auto &u=app.user();
    u.gear.arms[Sling].parts[0]=None;
    u.gear.set(readyCount,HaloEye,false,0,2);
    app.show(Briefing);
    d.key(SDL_SCANCODE_RETURN);
    app.update(.016f);
    auto &b=app.pack();
    auto &g=app.game;
    auto &arm=b.gear.arms[b.gear.active];
    CHECK(app.alive && arm.frame==Lumen && !arm.zoom());
    View v;
    v.menu=false;
    const float base=v.magnification(b);
    CHECK(std::abs(base-1.32f)<.001f);
    const auto eat=[&](bool keep) {
        d.key(SDL_SCANCODE_TAB);
        CHECK(app.page==Pack && !app.store());
        const auto cell=d.grid.carried(readyCount);
        d.mouse(cell,SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_BUTTON_RIGHT);
        d.mouse(cell,SDL_EVENT_MOUSE_BUTTON_UP,SDL_BUTTON_RIGHT);
        CHECK(app.inv.panel==ItemPanel::Actions);
        d.redraw();
        for(int i=0;i<1000;++i){
            auto test=g.rng;
            if((std::uniform_int_distribution<int>(0,99)(test)>=u.tolerance.risk())==keep)break;
            g.rng();
        }
        // Inspect is first, Eat is the second action for a carried part.
        d.key(SDL_SCANCODE_DOWN);
        d.key(SDL_SCANCODE_DOWN);
        d.key(SDL_SCANCODE_RETURN);
        app.update(.017f);
    };
    eat(false);
    CHECK(app.page==Raid && app.me().heave && u.tolerance.doses==1);
    CHECK(b.gear.units(readyCount)==1 && v.magnification(b)==base);
    for(int i=0;i<heaveFrames;++i)g.step();
    CHECK(!app.me().heave && !b.diet.pause);
    eat(true);
    CHECK(u.tolerance.doses==2 && !b.gear.units(readyCount));
    CHECK(std::abs(v.magnification(b)-1.80f)<.001f);
    arm.parts[0]=Prism;
    v.zoom=3.5f;
    CHECK(v.magnification(b)==3.5f);
    v.optic=false;
    CHECK(v.magnification(b)==base);
    arm.parts[0]=None;
    b.diet.remaining[int(Benefit::Sight)]=12;
    CHECK(std::abs(v.magnification(b)-1.56f)<.001f);
    for(int i=0;i<12;++i)b.diet.tick();
    CHECK(v.magnification(b)==base);
}
void field() {
    Desk d;
    auto &app=d.app;
    CHECK(app.user().stash.add(Credits,200));
    app.user().gear.set(readyCount,LumenShard,false,0,24);
    app.show(Briefing);
    d.key(SDL_SCANCODE_RETURN);
    app.update(.016f);
    CHECK(app.alive && app.pack().energy()==12 && app.pack().reserve()==12);
    CHECK(app.pack().kit().frame==Lumen && app.pack().kit().parts[coilSlot]==None);
    d.key(SDL_SCANCODE_U);
    d.key(SDL_SCANCODE_U,SDL_KMOD_NONE,false);
    CHECK(app.pack().kit().parts[coilSlot]==None && app.pack().energy()==12);
    d.key(SDL_SCANCODE_TAB);
    CHECK(app.page==Pack && !app.store());
    auto &g=app.pack().gear;
    g.arms[Sling].charge=4;
    auto cell=d.grid.carried(readyCount);
    d.drag(cell,d.grid.wear(Sling));
    CHECK(app.pack().energy()==4 && app.pack().reserve()==12);
    d.click(cell,SDL_KMOD_LCTRL);
    CHECK(!g.units(readyCount) && g.units(7)==12);
    d.click(d.grid.carried(7),SDL_KMOD_LCTRL);
    CHECK(g.units(readyCount)==12 && !g.units(7));
    auto ground=d.grid.region({P::Ground},0);
    d.split(cell,ground);
    d.mouse(ground,SDL_EVENT_MOUSE_BUTTON_UP);
    CHECK(app.pack().reserve()==6 && !app.store());
    CHECK(app.dispatch({Action::Inspect,int(app.game.loot.size())-1}));
    CHECK(app.store() && (*app.store())[LumenShard]==6);
    auto pos=app.store()->stackPos(LumenShard);
    d.click(d.shelf(pos),SDL_KMOD_LCTRL);
    CHECK(app.pack().reserve()==12 && !(*app.store())[LumenShard]);
    auto &pile=app.game.loot[app.pack().opened];
    CHECK(pile.bag.add(Shell,2) && pile.bag.place(Shell,17,false,1));
    pile.packs.setLoss(Pockets::storeKey(Shell,1),42);
    app.game.updateSearch(0);
    finishSearch(app.game);
    d.click(d.shelf(26),SDL_KMOD_LALT);
    CHECK(g.condition(Head)==58 && pile.bag[Shell]==1);
    d.drag(d.grid.wear(Head),d.shelf(29));
    CHECK(pile.bag.anchor(Shell,1)==29 && pile.packs.lossAt(Pockets::storeKey(Shell,1))==42);
    CHECK(pile.bag.putStack(Bandage,3,15));
    d.prompt(d.shelf(15),d.grid.carried(0),true);
    d.key(SDL_SCANCODE_2);
    d.key(SDL_SCANCODE_RETURN);
    CHECK(g.ready(Bandage)==3 && pile.bag.unitsAt(15)==1);

    // A full CR stack must survive both the dialog and a drag above 255.
    const int from=readyCount+1,to=readyCount+2;
    g.set(from,Credits,false,0,500);
    d.prompt(d.grid.carried(from),d.grid.carried(to));
    CHECK(app.inv.split.limit==500 && app.inv.quantity==250);
    d.key(SDL_SCANCODE_END);
    CHECK(app.inv.quantity==500);
    d.key(SDL_SCANCODE_3);
    d.key(SDL_SCANCODE_0);
    d.key(SDL_SCANCODE_1);
    CHECK(app.inv.quantity==301);
    d.key(SDL_SCANCODE_RETURN);
    CHECK(g.units(from)==199 && g.units(to)==301);
    d.drag(d.grid.carried(to),d.grid.carried(from));
    CHECK(g.units(from)==500 && !g.units(to) && g.count(Credits)==500);
    CHECK(app.user().stash[Credits]==200);
}
} // namespace

int main() {
    try {
        promptInput();
        supplies();
        fullPackPockets();
        cashStacks();
        tradeStacks();
        contractFlow();
        equipmentCopies();
        armourCopies();
        bagCopies();
        bagActions();
        sortingTable();
        directDeposits();
        directFitting();
        splitAndMerge();
        typedAndNested();
        cancellation();
        refusedLot();
        saleAndPrime();
        chargeUI();
        workshopOwnership();
        workshopCopies();
        workshopInspection();
        workshopSockets();
        specimenControls();
        field();
        std::cout<<"Stack prompts, separate equipment copies, supplies, reserves and bags passed\n";
    } catch (const std::exception &e) {
        std::cerr<<"Ammo UI check failed at "<<e.what()<<'\n';
        return 1;
    }
}
