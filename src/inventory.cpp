#include "app.hpp"
#include "locks.hpp"
#include "item_art.hpp"
#include "archive.hpp"
#include <cstdio>

namespace dc {
using P = Place;
using Op = Action;
using std::to_string;

InventoryLayout::InventoryLayout(float width) {
    float size = std::min(1176.f, width - 54.f);
    left = std::round((width - size) / 2);
    end = width - left;
    cell = std::floor((size - 388) / 14);
    right = end - 8 * cell - 16;
    mid = right - 24 - 6 * cell;
    kitWidth = mid - 24 - left;
}
Bounds InventoryLayout::wear(int i) const {
    if (i >= Head && i < WearCount)
        return {left, 118.f + (i - Head) * 57, kitWidth - (i <= Body ? 57 : 0), 51};
    if (i >= Holster && i <= Back)
        return {left, 375.f + (i == Holster ? 2 : i - 1) * 65, kitWidth, 59};
    return {};
}
Bounds InventoryLayout::socket(int i) const {
    if (i == headMount || i == chestMount)
        return {left + kitWidth - 51, i == headMount ? 118.f : 175.f, 51, 51};
    if (i < 0 || i >= headMount) return {};
    float span = (cell * 6 + 4) / partCount;
    return {mid + span * (i % partCount), 510, span - 4, 54};
}
Bounds InventoryLayout::carried(int i) const {
    if (i < 0 || i >= cellCount) return {};
    if (i < pocketCount) return {mid + i * cell, 118, cell, 48};
    if (i < readyCount) return {mid + (i - pocketCount) * cell, 200, cell, 48};
    return {mid + ((i - readyCount) % packWidth) * cell, 282.f + ((i - readyCount) / packWidth) * 48, cell, 48};
}
Bounds InventoryLayout::storage(int index, int scroll) const {
    return {right + index % storeWidth * cell, 118.f + (index / storeWidth - scroll) * 49, cell, 49};
}
Bounds InventoryLayout::key(int index) const {
    float step = (end - left + 5) / 10;
    return {left + step * index, 609, step - 5, 55};
}
Bounds InventoryLayout::region(Slot s, int scroll) const {
    switch (s.place) {
    case P::Wear: return wear(s.index);
    case P::Mount: return socket(s.index);
    case P::Cell: return carried(s.index);
    case P::Store: return storage(s.index, scroll);
    case P::Quick: return key(3 + s.index);
    case P::Ground: return {right, 397, end - right, 64};
    default: return {};
    }
}
Slot InventoryLayout::slotAt(int x, int y, const Loadout &gear, bool store, int scroll) const {
    for (int i = 0; i < WearCount; i++)
        if (wear(i).hit(x, y)) return {P::Wear, i};
    for (int i : {headMount, chestMount})
        if (socket(i).hit(x, y)) return {P::Mount, i};
    for (int i = 0; i < partCount; i++) {
        int m = mount(gear.active, i);
        if (socket(m).hit(x, y)) return {P::Mount, m};
    }
    for (int i = 0; i < readyCount + gear.capacity(); i++)
        if ((i < pocketCount || i >= readyCount || gear.wear(Rig) != None) && carried(i).hit(x, y))
            return {P::Cell, i};
    for (int i = 0; i < 10; i++)
        if (key(i).hit(x, y)) return i < 3 ? Slot{P::Wear, i} : Slot{P::Quick, i - 3};
    if (store && x >= right && x < right + storeWidth * cell && y >= 118 && y < 118 + 49 * visible)
        return {P::Store, (scroll + (y - 118) / 49) * storeWidth + int((x - right) / cell)};
    if (!store && region({P::Ground}, 0).hit(x, y)) return {P::Ground};
    return {};
}
bool App::closeTable() {
    if (!tableOpen) return true;
    if (user().table.slots()) {
        if (online) {
            auto preview=user();
            if (!preview.clearTable()) {notify("Make room in the stash first"); return false;}
        }
        if (!dispatch({Op::Tidy})) {notify("Make room in the stash first"); return false;}
    }
    tableOpen=false;
    tableScroll=0;
    if (!bagTrail.empty() && tableSlot(bagTrail.front().host.place)) popBag(true);
    inv={};
    return true;
}
const Bag *App::store() {
    if (!alive) return &user().stash;
    int n = pack().opened;
    return n >= 0 && n < int(game.loot.size()) ? &game.visibleBag(id) : nullptr;
}
const Pockets *App::pockets(Place p) {
    if (tableSlot(p)) return alive ? nullptr : &user().staged;
    if (!externalSlot(p)) return alive ? &game.carried[id] : &user().packed;
    if (!alive) return &user().stored;
    return store() ? &game.visiblePacks(id) : nullptr;
}
const Pocket *App::pocket(Slot grid) {
    auto set = pockets(grid.place);
    return set && insideBag(grid.place) ? set->get(grid.bag) : nullptr;
}
Slot App::bagGrid(Slot host) {
    Item k = itemAt(host);
    if (!holdsItems(k)) return {};
    if (host.place == P::Wear) return {P::Cell,host.index==Rig ? pocketCount : readyCount};
    if (host.place == P::Cell) return {P::CarriedBag,-1,Pockets::cellKey(host.index)};
    if (stockSlot(host.place)) return {host.place==P::Table ? P::TableBag : P::StoredBag,-1,Pockets::storeKey(k,host.bag)};
    if (auto parent = pocket(host)) return {host.place,-1,parent->children[host.index]};
    return {};
}
void App::openBag(Slot host) {
    auto grid = bagGrid(host);
    if (grid.place == P::Invalid) return;
    bool fromWindow = !bagTrail.empty() && (insideBag(host.place) ||
        (bagTrail.back().grid.place==P::Cell && host.place==P::Cell));
    if (!fromWindow) bagTrail.clear();
    bagTrail.push_back({host,grid,itemAt(host)});
    inv = {};
    const auto *layer=pocket(grid);
    const bool searching=alive && grid.place==P::StoredBag && layer && layer->partial;
    const uint32_t tag=host.place==P::Wear?equipment().unsearched[host.index-Rig]:layer?layer->searchTag:0;
    prioritizeBag = !searching && !tag;
    if (searching) dispatch({Op::Search,1,pack().opened,grid});
    if (alive && tag) dispatch({Op::Search,1,-1,host.place==P::Wear ? host : grid});
    click = false;
    chime();
}
void App::popBag(bool all) {
    if (!bagTrail.empty()) bagTrail.pop_back();
    if (all) bagTrail.clear();
    prioritizeBag=!bagTrail.empty();
    inv = {};
    click = false;
}
void App::checkBags() {
    if (bagTrail.empty()) return;
    // A second player can take the bag or leave the cache while we inspect it.
    const auto &b = bagTrail.back();
    if (itemAt(b.host)!=b.type || bagGrid(b.host)!=b.grid) popBag(true);
}
uint32_t App::selectedCopy(Item k) const {
    if (!bagTrail.empty()) {
        auto root = bagTrail.front().host;
        if (root.place==P::Store && root.index==k) return root.bag;
    }
    if (inv.chosen.place==P::Store && inv.chosen.index==k && !isStackable(k)) return inv.chosen.bag;
    return 0;
}
void App::selectBag(int direction) {
    if (bagTrail.empty()) return;
    auto s = bagTrail.front().host;
    if (s.place!=P::Store || !store() || !holdsItems(s.index)) return;
    int n = (*store())[s.index];
    if (n<2) return;
    s.bag = uint32_t((int(s.bag)+n+direction)%n);
    int row=store()->anchor(s.index,s.bag)/storeWidth;
    int rows=footprint(Item(s.index),store()->turned(s.index,s.bag)).h;
    scroll=clamp(scroll,row+rows-InventoryLayout::visible,row);
    openBag(s);
}
float App::bagWeight(Slot host) {
    Item k = itemAt(host);
    if (!holdsItems(k)) return 0;
    float kg = items[k].kg;
    if (host.place==P::Wear) {
        const auto &l = equipment();
        const int start=host.index==Rig ? pocketCount : readyCount;
        for (int i=start; i<start+cargoSize(k); ++i)
            if (isItem(l.cells[i])) kg+=items[l.cells[i]].kg*l.units(i);
        return host.index==Rig ? kg : kg+l.packedKg;
    }
    Slot grid = bagGrid(host);
    auto tree = pockets(grid.place);
    if (!tree) return kg;
    vector<uint32_t> visit{grid.bag};
    for (size_t i=0; i<visit.size(); ++i) {
        const Pocket *p = tree->get(visit[i]);
        if (!p) continue;
        kg+=p->kitWeight();
        for (int j=0; j<p->capacity(); ++j) {
            if (isItem(p->cells[j])) kg+=items[p->cells[j]].kg*p->units(j);
            if (p->children[j]) visit.push_back(p->children[j]);
        }
    }
    return kg;
}
Slot App::inventorySlot(const InventoryLayout &l) {
    checkBags();
    if (!bagTrail.empty() && l.window().hit(mx,my)) {
        auto bag = bagTrail.back();
        for (int i=0; i<cargoSize(bag.type); ++i) if (l.pocket(i).hit(mx,my)) {
            if (bag.grid.place==P::Cell) return {P::Cell,bag.grid.index+i};
            return {bag.grid.place,i,bag.grid.bag};
        }
        return {};
    }
    if (tableOpen) {
        SortingLayout t(l,tableMiddle || !bagTrail.empty());
        if (t.panel.hit(mx,my)) return t.slotAt(mx,my,tableScroll);
    }
    return l.slotAt(mx,my,equipment(),store()!=nullptr,scroll);
}
Slot App::owner(Slot where) {
    if (insideBag(where.place)) {
        auto grid = pocket(where);
        return {where.place,grid ? grid->owner(where.index) : -1,where.bag};
    }
    if (stockSlot(where.place)) {
        auto bag = stock(where.place);
        int k = bag ? bag->owner(where.index) : -1;
        if (!isItem(k)) return {where.place,-1};
        // Source commands identify a physical supply stack by its one-based
        // square. Equipment uses the ordinal of this exact copy, including
        // clicks on any continuation square of a rotated item.
        if (isStackable(k)) return {where.place,k,uint32_t(where.index+1)};
        int copy=bag->copyAt(where.index);
        return copy<0 ? Slot{} : Slot{where.place,k,uint32_t(copy)};
    }
    if (where.place == P::Cell) return {P::Cell, equipment().owner(where.index)};
    return where;
}
Item App::itemAt(Slot where) {
    if (insideBag(where.place)) {
        auto grid = pocket(where);
        return grid && where.index>=0 && where.index<grid->capacity() ? grid->cells[where.index] : None;
    }
    if (stockSlot(where.place)) {
        auto bag = stock(where.place);
        if (!bag || !isItem(where.index)) return None;
        Item k = Item(where.index);
        if (isStackable(k)) return bag->stackPos(k,where.bag)>=0 ? k : None;
        return bag->hasCopy(k,where.bag) ? k : None;
    }
    return equipment().at(where);
}
Kit App::itemKit(Slot source) {
    Item k=itemAt(source);
    if (!isFrame(k)) return {};
    const auto *data=pockets(source.place);
    return data ? data->assembly(source,k,equipment()) : Kit{};
}
string kitLabel(const Kit &kit) {
    if (kit.frame==None) return "Stock";
    string label=to_string(kit.shots())+"/"+to_string(kit.fullShots())+" shots";
    if(hasCoil(kit.frame))label+="  /  "+string(kit.winding().label)+" COIL";
    for (Item part:kit.parts)
        if (part!=None && !isCoil(part)) label+="  /  "+string(items[part].name);
    if (!kit.fitted()) label+="  /  No mods";
    return label;
}
int App::slotUnits(Slot where) {
    if (where.place==P::Cell) return equipment().units(where.index);
    if (stockSlot(where.place)) {
        auto bag=stock(where.place);
        if (!bag || !isItem(where.index)) return 0;
        Item k=Item(where.index);
        return isStackable(k) ? bag->unitsAt(bag->stackPos(k,where.bag)) : int(bag->hasCopy(k,where.bag));
    }
    if (auto grid=pocket(where)) return grid->units(where.index);
    return itemAt(where)==None ? 0 : 1;
}
bool App::rotated(Slot where) {
    if (insideBag(where.place)) {
        auto grid = pocket(where);
        return grid && grid->turned(where.index);
    }
    if (stockSlot(where.place)) return stock(where.place) && isItem(where.index) && !isStackable(where.index) &&
                                      stock(where.place)->turned(where.index,where.bag);
    return where.place == P::Cell && equipment().turned(where.index);
}
Slot App::dropTarget(Slot over) {
    if (stockSlot(over.place) || over.place == P::Cell || insideBag(over.place)) {
        Slot dest = owner(over);
        if (isModule(inv.held) && isFrame(itemAt(dest))) return over;
        if (dest!=inv.source && holdsItems(itemAt(dest)))
            return bagGrid(dest);
        bool stash = stockSlot(over.place);
        int start = over.place != P::Cell ? 0 : over.index < pocketCount ? 0 : over.index < readyCount ? pocketCount : readyCount;
        int cols = stash ? storeWidth : over.place==P::Cell && over.index < pocketCount ? pocketCount : packWidth;
        int n = over.index - start;
        if (inv.grabX > n % cols || inv.grabY > n / cols) return {};
        over.index -= inv.grabX + inv.grabY * cols;
    }
    return over;
}
Command App::moveRequest(Item k, Slot from, Slot to, bool turn, uint16_t quantity) {
    Command c{Op::Move,k,alive ? pack().opened : -1,from,to,uint8_t(turn),quantity};
    if (isModule(k) && to.index>=0 && (to.place==P::Wear || stockSlot(to.place) ||
            to.place==P::Cell || insideBag(to.place))) {
        Slot host=owner(to);
        if (isFrame(itemAt(host))) {
            c.to=host;
            c.target=itemAt(host);
        }
    }
    return c;
}
bool App::moveItem(Item k, Slot from, Slot to, bool turn, uint16_t quantity) {
    if (to.place == P::Quick)
        return dispatch({Op::Bind, k, to.index, from});
    return dispatch(moveRequest(k,from,to,turn,quantity));
}
bool App::moveToBag(Item k,Slot from,const OpenBag &bag) {
    if (bag.host==from) return false;
    const auto grid=bag.grid;
    if (grid.place!=P::Cell) {
        if (from.place==grid.place && from.bag==grid.bag) return false;
        moveItem(k,from,grid);
        return true;
    }
    // The modal for a worn rig or backpack mirrors part of the live grid.
    // Only try squares in that region, including compatible partial stacks.
    int end=grid.index+cargoSize(bag.type);
    if (from.place==P::Cell && from.index>=grid.index && from.index<end) return false;
    const auto &g=equipment();
    if (isStackable(k))
        for (int i=grid.index;i<end;i++)
            if (g.cells[i]==k && g.units(i)<maxStack(k)) {
                moveItem(k,from,{P::Cell,i});
                return true;
            }
    for (int i=grid.index;i<end;i++)
        for (bool turn:{false,true}) if (g.fitsAt(i,k,turn)) {
            moveItem(k,from,{P::Cell,i},turn);
            return true;
        }
    notify("No space in "+string(items[bag.type].name));
    return true;
}
void App::quickMove(Item k, Slot from, bool equip) {
    checkBags();
    if (!equip && prioritizeBag && !bagTrail.empty() && moveToBag(k,from,bagTrail.back())) return;
    Slot dest{P::Auto};
    if (equip && (stockSlot(from.place) || from.place == P::Cell || insideBag(from.place))) {
        dest = {P::Equip};
    } else if (from.place != P::Store && !(alive && from.place==P::StoredBag)) {
        if (store())
            dest = {P::Store};
        else if (from.place == P::Cell && isFrame(k))
            dest={P::Equip};
        else if (from.place == P::Cell) {
            auto &g = equipment();
            int lo = from.index < readyCount ? readyCount : 0;
            int hi = lo == 0 ? readyCount : readyCount + g.capacity();
            int partial=-1;
            if (isStackable(k)) {
                for (int j=lo; j<hi; ++j) {
                    if (g.cells[j]!=k || g.units(j)>=maxStack(k)) continue;
                    if (g.units(j)+g.units(from.index)<=maxStack(k)) {
                        moveItem(k,from,{P::Cell,j});
                        return;
                    }
                    if (partial<0 || g.units(j)<g.units(partial)) partial=j;
                }
            }
            for (int j = lo; j < hi; j++)
                for (bool turn : {false, true})
                    if (g.fitsAt(j, k, turn)) {
                        moveItem(k, from, {P::Cell, j}, turn);
                        return;
                    }
            if (partial>=0) moveItem(k,from,{P::Cell,partial});
            else notify(!g.capacity() && lo ? explain(Problem::NeedPack) : "No compatible space");
            return;
        }
    }
    moveItem(k, from, dest);
}
namespace {
// Removing one copy can renumber another without changing its physical
// square. Never let that replacement inherit a selection or pending drag.
bool copyChanged(const InventoryInput &inv,const Bag *bag) {
    return inv.copyAnchor>=0 && (!bag || bag->anchor(inv.selected,inv.chosen.bag)!=inv.copyAnchor);
}
void wheelQuantity(InventoryInput &inv, float delta, int limit) {
    inv.wheel+=delta;
    int steps=int(inv.wheel);
    inv.wheel-=steps;
    inv.quantity=uint16_t(clamp(int(inv.quantity)+steps,1,limit));
}
// Ask the same transfer preview as a real drop. The last unit can fail on
// weight even when the destination has room, including in a nested bag.
void beginSplit(App &app,Slot to) {
    auto &inv=app.inv;
    int available=app.slotUnits(inv.source);
    int opened=app.alive ? app.pack().opened : -1;
    int lo=0,hi=available;
    auto oldProblem=app.game.problem;
    while (lo<hi) {
        int n=(lo+hi+1)/2;
        if (app.game.transfer(app.id,{Op::Move,inv.held,opened,inv.source,to,0,uint16_t(n)},true))
            lo=n;
        else hi=n-1;
    }
    if (!lo) {
        app.notify(explain(app.game.problem));
        inv={};
    } else {
        inv.split={to,available,lo,opened};
        inv.dragging=false;
        inv.quantity=uint16_t(std::min(lo,available/2));
        inv.wheel=0;
        app.click=false;
    }
    app.game.problem=oldProblem;
}
bool splitChanged(App &app) {
    auto &inv=app.inv;
    return inv.split.limit && (app.itemAt(inv.source)!=inv.held ||
        app.slotUnits(inv.source)!=inv.split.available ||
        (app.alive && (externalSlot(inv.source.place) || externalSlot(inv.split.target.place)) &&
         inv.split.opened!=app.pack().opened));
}
void splitEvent(App &app,const SDL_Event &e) {
    auto &inv=app.inv;
    auto &s=inv.split;
    SplitLayout l(app.ui.w);
    app.click=false;
    auto accept=[&] {
        if (!inv.quantity) return;
        app.moveItem(inv.held,inv.source,s.target,false,inv.quantity);
        inv={};
    };
    auto slide=[&] {
        float t=clamp((app.mx-l.slider.x)/l.slider.w,0.f,1.f);
        inv.quantity=uint16_t(1+std::lround(t*(s.limit-1)));
        s.typing=false;
        inv.wheel=0;
    };
    if (e.type==SDL_EVENT_MOUSE_BUTTON_DOWN) {
        if (e.button.button==SDL_BUTTON_RIGHT) inv={};
        else if (e.button.button==SDL_BUTTON_LEFT) {
            if (l.cancel.hit(app.mx,app.my)) inv={};
            else if (l.accept.hit(app.mx,app.my)) accept();
            else if (l.slider.hit(app.mx,app.my)) { s.sliding=true; slide(); }
            else if (l.number.hit(app.mx,app.my)) s.typing=false;
        }
    } else if (e.type==SDL_EVENT_MOUSE_MOTION && s.sliding) slide();
    else if (e.type==SDL_EVENT_MOUSE_BUTTON_UP && e.button.button==SDL_BUTTON_LEFT) s.sliding=false;
    else if (e.type==SDL_EVENT_MOUSE_WHEEL) {
        s.typing=false;
        wheelQuantity(inv,e.wheel.y,s.limit);
    } else if (e.type==SDL_EVENT_KEY_DOWN) {
        auto c=e.key.scancode;
        if (c==SDL_SCANCODE_ESCAPE) { inv={}; return; }
        if (c==SDL_SCANCODE_RETURN || c==SDL_SCANCODE_KP_ENTER) { accept(); return; }
        int digit=-1;
        if (c>=SDL_SCANCODE_1 && c<=SDL_SCANCODE_0) digit=(c-SDL_SCANCODE_1+1)%10;
        if (c>=SDL_SCANCODE_KP_1 && c<=SDL_SCANCODE_KP_0) digit=(c-SDL_SCANCODE_KP_1+1)%10;
        if (digit>=0) {
            int value=(s.typing ? 10*inv.quantity : 0)+digit;
            inv.quantity=uint16_t(std::min(value,s.limit));
            s.typing=true;
        } else if (c==SDL_SCANCODE_BACKSPACE || c==SDL_SCANCODE_DELETE) {
            inv.quantity=c==SDL_SCANCODE_DELETE ? 0 : inv.quantity/10;
            s.typing=true;
        } else {
            int delta=(c==SDL_SCANCODE_UP || c==SDL_SCANCODE_RIGHT)-
                      (c==SDL_SCANCODE_DOWN || c==SDL_SCANCODE_LEFT);
            if (c==SDL_SCANCODE_HOME) inv.quantity=1;
            else if (c==SDL_SCANCODE_END) inv.quantity=uint16_t(s.limit);
            else if (delta) inv.quantity=uint16_t(clamp(int(inv.quantity)+delta,1,s.limit));
            else return;
            s.typing=false;
        }
        inv.wheel=0;
    }
}
} // namespace
static bool popupEvent(App &app,const SDL_Event &e);
bool App::inventoryEvent(const SDL_Event &e) {
    if (inv.panel!=ItemPanel::Closed) return popupEvent(*this,e);
    if(inv.reading!=None) {
        // Keep mouse-up and escape inside the folded sheet. A second
        // click must never transfer a stack through to the grid below.
        if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN ||
           (e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat &&
            (e.key.scancode==SDL_SCANCODE_ESCAPE || e.key.scancode==SDL_SCANCODE_RETURN))) {
            inv={};
            chime();
        }
        click=false;
        return true;
    }
    if (inv.split.limit) {
        if (splitChanged(*this)) { inv={};notify("Stack changed"); }
        else splitEvent(*this,e);
        return true;
    }
    InventoryLayout layout(ui.w);
    Slot over = inventorySlot(layout);
    if (tableOpen) {
        SortingLayout t(layout,tableMiddle || !bagTrail.empty());
        if (e.type==SDL_EVENT_MOUSE_WHEEL && t.panel.hit(mx,my)) {
            if (e.wheel.y) tableScroll=clamp(tableScroll+(e.wheel.y<0?1:-1),0,storeRows-t.visible);
            return true;
        }
        if (e.type==SDL_EVENT_MOUSE_BUTTON_DOWN && t.panel.hit(mx,my) && over.place!=P::Table) {
            click=false;
            if(e.button.button!=SDL_BUTTON_LEFT)inv={};
            else if(t.close.hit(mx,my))closeTable();
            else if(t.dock.hit(mx,my) && bagTrail.empty())tableMiddle=!tableMiddle;
            return true;
        }
    }
    Slot source = owner(over);
    Item k = itemAt(source);
    bool key = e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat;
    if (copyChanged(inv,stock(inv.chosen.place))) {
        bool dragging=inv.held!=None;
        inv={};
        if (dragging) { notify("Item moved"); return true; }
    }
    // A replicated loot update can consume this specific stack while the
    // player is choosing a quantity. Never substitute a different stack.
    if (isStackable(inv.held) && (itemAt(inv.source)!=inv.held || slotUnits(inv.source)<inv.quantity)) {
        inv={};
        notify("Stack changed");
        return true;
    }
    if (inv.held != None && (std::abs(mx - inv.startX) + std::abs(my - inv.startY) > 4))
        inv.dragging = true;
    if (key) {
        auto c = e.key.scancode;
        if ((c==SDL_SCANCODE_LSHIFT || c==SDL_SCANCODE_RSHIFT) && isStackable(inv.held)) {
            if (!inv.quantity) inv.quantity=uint16_t(slotUnits(inv.source)/2);
            return true;
        }
        if (c == SDL_SCANCODE_ESCAPE && inv.held != None) {
            inv = {};
            return true;
        }
        if (!bagTrail.empty() && c == SDL_SCANCODE_ESCAPE) {
            popBag();
            return true;
        }
        if (tableOpen && c==SDL_SCANCODE_ESCAPE) {
            closeTable();
            return true;
        }
        if (!bagTrail.empty() && (c == SDL_SCANCODE_LEFT || c == SDL_SCANCODE_RIGHT)) {
            selectBag(c == SDL_SCANCODE_RIGHT ? 1 : -1);
            return true;
        }
        if (c == SDL_SCANCODE_R) {
            if (isStackable(inv.held==None ? k : inv.held)) return true;
            if (inv.held != None) {
                inv.dragging = true;
                std::swap(inv.grabX, inv.grabY);
                inv.rotated = !inv.rotated;
            } else if (k != None && (source.place == P::Cell || stockSlot(source.place) || insideBag(source.place))) {
                Slot target=source;
                if (stockSlot(source.place)) target={source.place,stock(source.place)->anchor(k,source.bag)};
                moveItem(k,source,target,!rotated(source));
            }
            return true;
        }
        if (c >= SDL_SCANCODE_4 && c <= SDL_SCANCODE_0) {
            if (inv.held != None) {
                source = inv.source;
                k = inv.held;
                inv = {};
            }
            if (!usable(k) || source.place != P::Cell || source.index >= readyCount)
                notify(explain(Problem::NeedReady));
            else
                moveItem(k, source, {P::Quick, c - SDL_SCANCODE_4});
            return true;
        }
        if (c >= SDL_SCANCODE_1 && c <= SDL_SCANCODE_3) {
            command(Op::Select, c - SDL_SCANCODE_1);
            return true;
        }
        if (c == SDL_SCANCODE_DELETE || c == SDL_SCANCODE_BACKSPACE) {
            if (isStackable(inv.held)) {
                if (alive && !externalSlot(inv.source.place))
                    moveItem(inv.held,inv.source,{P::Ground},false,inv.quantity);
            } else if (source.place == P::Quick)
                command(Op::Bind, None, source.index);
            else if (alive && !externalSlot(source.place) && k != None)
                moveItem(k, source, {P::Ground});
            inv = {};
            return true;
        }
    }
    if (e.type == SDL_EVENT_MOUSE_WHEEL && inv.quantity && isStackable(inv.held)) {
        wheelQuantity(inv,e.wheel.y,slotUnits(inv.source));
        return true;
    }
    if (e.type == SDL_EVENT_MOUSE_WHEEL && store()) {
        if (e.wheel.y != 0)
            scroll = clamp(scroll + (e.wheel.y < 0 ? 1 : -1), 0, store()->rowLimit - InventoryLayout::visible);
        return true;
    }
    if (e.type == SDL_EVENT_MOUSE_BUTTON_UP && e.button.button == SDL_BUTTON_LEFT && inv.held != None) {
        if (inv.dragging) {
            Slot target = dropTarget(over);
            bool ctrl=inv.control || ((modifiers|SDL_GetModState())&SDL_KMOD_CTRL);
            if (ctrl && isStackable(inv.held) && slotUnits(inv.source)>1 &&
                target.place!=P::Invalid && target.place!=P::Quick && source!=inv.source) {
                beginSplit(*this,target);
                return true;
            }
            if (target.place != P::Invalid)
                moveItem(inv.held,inv.source,target,inv.rotated,inv.quantity);
            inv = {};
        } else if (inv.shift && tableOpen) {
            moveItem(inv.held,inv.source,{tableSlot(inv.source.place) ? P::Store : P::Table});
            inv={};
        } else if (inv.control) {
            quickMove(inv.held,inv.source,false);
            inv={};
        } else {
            if (inv.source.place == P::Wear && inv.source.index < Head)
                command(Op::Select, inv.source.index);
            inv.held = None;
            inv.quantity=0;
            inv.wheel=0;
        }
        return true;
    }
    if (e.type != SDL_EVENT_MOUSE_BUTTON_DOWN) return false;
    bool left = e.button.button == SDL_BUTTON_LEFT;
    bool right = e.button.button == SDL_BUTTON_RIGHT;
    bool middle=e.button.button==SDL_BUTTON_MIDDLE;
    if (!left && !right && !middle) return false;
    if (!alive && left && inv.held==None && layout.cash().hit(mx,my)) {
        const auto &stash=user().stash;
        int pos=stash.stackPos(Credits);
        if (pos>=0) {
            // Click again to step through split stacks without moving them.
            if (inv.selected==Credits && inv.chosen.place==P::Store)
                for (int i=int(inv.chosen.bag);i<storeSize;++i)
                    if (stash.stackAt(i)==Credits) { pos=i; break; }
            inv={};
            inv.selected=Credits;
            inv.chosen={P::Store,Credits,uint32_t(pos+1)};
            const int row=pos/storeWidth;
            if (row<scroll || row>=scroll+layout.visible)
                scroll=clamp(row-layout.visible/2,0,stash.rowLimit-layout.visible);
        } else if (user().legacyCredits) notify("Free a stash square to receive pending CR");
        else notify("Move cash to the stash to spend it");
        click=false;
        return true;
    }
    if (right && inv.held != None) {
        inv = {};
        return true;
    }
    if (!bagTrail.empty() && layout.window().hit(mx,my) && k==None) {
        auto b = layout.window();
        auto keyHit = [&](float x,float y,float w) { return Bounds{x,y,w,30}.hit(mx,my); };
        if (keyHit(b.x+b.w-42,97,31)) popBag(true);
        else if (keyHit(b.x+12,97,63)) popBag();
        else if (keyHit(b.x+b.w-118,137,30)) selectBag(-1);
        else if (keyHit(b.x+b.w-42,137,30)) selectBag(1);
        else if (keyHit(b.x+b.w-133,520,119)) {
            auto &current=bagTrail.back();
            bool worn=current.host.place==P::Wear;
            auto grid=pocket(current.grid);
            uint32_t tag=worn?equipment().unsearched[current.host.index-Rig]:grid?grid->searchTag:0;
            if(alive && tag)dispatch({Op::Search,pack().searchTag==tag?0:1,-1,worn?current.host:current.grid});
            else if(alive && grid && grid->partial) {
                bool active=pack().searchUntil && pack().searchPocket==current.grid.bag;
                dispatch({Op::Search,active?0:1,pack().opened,current.grid});
            } else prioritizeBag=!prioritizeBag;
        }
        else if (keyHit(b.x+14,520,109)) {
            auto current = bagTrail.back();
            if (current.host.place!=P::Wear) {
                if (moveItem(current.type,current.host,{P::Wear,fits(current.type)})) popBag(true);
            } else if (store() && moveItem(current.type,current.host,{P::Store})) popBag(true);
        }
        click=false;
        return true;
    }
    if (source.place == P::Quick) {
        if (k != None && !middle) command(Op::Bind, None, source.index);
        return true;
    }
    if (k == None) return tableOpen && over.place==P::Table;
    const bool doubleClick=left && e.button.clicks==2;
    click = false;
    inv = {};
    auto mods = modifiers | SDL_GetModState();
    if(alive && left && (equipment().lockedMount(source) ||
       ((mods&SDL_KMOD_ALT) && equipment().needsBench(k,source,{P::Equip})))) {
        showItem(source,k,ItemPanel::Details);
        notify(explain(Problem::Workbench));
        return true;
    }
    // Ctrl+click transfers a stack, Ctrl+drag opens an amount prompt on
    // release. For a stack, mouse-down alone cannot distinguish them.
    bool defer=left && (mods & SDL_KMOD_CTRL) && isStackable(k) && slotUnits(source)>1;
    if (left && (mods & SDL_KMOD_CTRL) && !defer)
        quickMove(k, source, false);
    else if (left && (mods & SDL_KMOD_ALT) && !defer)
        quickMove(k, source, true);
    else if (doubleClick && isFrame(k) && !alive) modWeapon(source);
    else if (doubleClick && holdsItems(k)) openBag(source);
    else if (doubleClick && scrap(k)) {
        inv.reading=k;
        inv.paperSlot=source;
        inv.paperSite=alive ? pack().opened : -1;
        chime();
    } else if (right || doubleClick || middle) {
        showItem(source,k,right ? ItemPanel::Actions : ItemPanel::Details);
    } else {
        inv.chosen = inv.source = source;
        inv.selected = inv.held = k;
        inv.startX = mx;
        inv.startY = my;
        inv.rotated = rotated(source);
        inv.control=defer;
        inv.shift=tableOpen && !defer && (mods & SDL_KMOD_SHIFT);
        if (!defer && isStackable(k) && (mods & SDL_KMOD_SHIFT)) inv.quantity=uint16_t(slotUnits(source)/2);
        if (over.place == P::Cell || stockSlot(over.place) || insideBag(over.place)) {
            int anchor=source.index;
            if (stockSlot(over.place)) {
                auto bag=stock(over.place);
                anchor=isStackable(k) ? bag->stackPos(k,source.bag) : bag->anchor(k,source.bag);
                if (!isStackable(k)) inv.copyAnchor=anchor;
            }
            int delta = over.index - anchor;
            int cols = stockSlot(over.place) ? storeWidth : packWidth;
            inv.grabX = delta % cols;
            inv.grabY = delta / cols;
        }
    }
    return true;
}

namespace {
constexpr Color plate{.064f,.104f,.118f}, edge{.205f,.27f,.286f}, ash{.45f,.55f,.56f},
    selected{.105f,.201f,.207f}, pale{.81f,.87f,.84f};
void box(Ui &ui, Bounds b, Color c, float a = 1) { ui.rect(b.x,b.y,b.w,b.h,c,a); }
void outline(Ui &ui, Bounds b, Color c, float n = 1, float a = 1) {
    ui.rect(b.x,b.y,b.w,n,c,a);
    ui.rect(b.x,b.y+b.h-n,b.w,n,c,a);
    ui.rect(b.x,b.y,n,b.h,c,a);
    ui.rect(b.x+b.w-n,b.y,n,b.h,c,a);
}
string decimal(float v) {
    char buf[32];
    std::snprintf(buf,sizeof(buf),"%.2f",double(v));
    return buf;
}
string reserveName(Item k) {
    if(packAmmo(k))return string("E  ")+items[k].name;
    return k==Buck ? "BUCK" : k==Slug ? "SLUGS" : k==SaltShot ? "SALT" :
           k==Furnace ? "FURNACE" : "";
}
int occupiedCells(const Bag &bag) {
    int cells=0;
    for (int k=0; k<Count; ++k) {
        if (!bag[k]) continue;
        cells+=isStackable(k) ? bag.stackCount(Item(k)) : bag[k]*footprint(Item(k)).area();
    }
    return cells;
}
void caption(Ui &ui, float x, float y, string txt, float maxWidth, float size = 14, Color col = white, float align = 0) {
    float len = ui.measure(txt,size);
    if (len > maxWidth) size *= maxWidth/len;
    ui.text(x,y,txt,size,col,align);
}
string uppercase(string str) {
    for (char &k : str)
        if (k >= 'a' && k <= 'z') k = char(k - 'a' + 'A');
    return str;
}
const char *wearNames[] = {"HOLSTER", "ON SLING", "ON BACK", "HELMET", "BODY ARMOUR", "CHEST RIG", "BACKPACK"};
constexpr Item ghosts[] = {Kite,Lumen,Vesper,Shell,Weave,Webbing,Courier};

void drawSplit(App &app) {
    auto &inv=app.inv;
    auto &s=inv.split;
    auto &ui=app.ui;
    SplitLayout l(ui.w);
    float x=l.panel.x,y=l.panel.y;
    auto hover=[&](Bounds b) { return b.hit(app.mx,app.my); };
    ui.rect(0,0,ui.w,720,ink,.74f);
    ui.rect(x+6,y+8,l.panel.w,l.panel.h,ink,.8f);
    box(ui,l.panel,plate);
    outline(ui,l.panel,edge);
    ui.rect(x,y,l.panel.w,3,mint);
    ui.text(x+22,y+19,"SPLIT STACK",18);
    ui.text(x+394,y+21,to_string(s.available)+" AVAILABLE",14,mint,1);
    ui.rect(x+22,y+48,372,1,edge);
    ui.icon(inv.held,x+22,y+58,64,64);
    caption(ui,x+98,y+67,items[inv.held].name,183,19);
    ui.text(x+98,y+96,to_string(s.available-inv.quantity)+" LEFT IN STACK",13,gray);
    box(ui,l.number,ink);
    outline(ui,l.number,hover(l.number) ? white : mint);
    ui.text(l.number.x+l.number.w*.5f,y+73,inv.quantity ? to_string(inv.quantity) : "_",30,mint,.5f);
    float t=s.limit>1 ? float(std::max(0,int(inv.quantity)-1))/(s.limit-1) : 1;
    float rail=l.slider.x, reach=t*l.slider.w, cy=l.slider.y+l.slider.h*.5f;
    ui.rect(rail,cy-3,l.slider.w,6,ink);
    ui.rect(rail,cy-3,reach,6,mint);
    if (s.limit>1 && s.limit<=24)
        for (int i=0;i<s.limit;++i)
            ui.rect(rail+std::round(l.slider.w*i/(s.limit-1)),cy+6,1,4,gray);
    ui.rect(rail+reach-5,cy-10,10,20,s.sliding || hover(l.slider) ? white : mint);
    ui.text(x+22,y+180,"TYPE, SCROLL OR DRAG",13,gray);
    ui.text(x+394,y+180,"MAX "+to_string(s.limit),13,pale,1);
    auto action=[&](Bounds b,const string &name,bool primary,bool enabled) {
        bool on=enabled && hover(b);
        box(ui,b,primary && enabled ? (on ? white : mint) : on ? selected : ink);
        if (!primary || !enabled) outline(ui,b,on ? mint : edge);
        ui.text(b.x+b.w*.5f,b.y+13,name,14,!enabled ? ash : primary ? ink : pale,.5f);
    };
    action(l.cancel,"ESC   CANCEL",false,true);
    action(l.accept,"ENTER   MOVE",true,inv.quantity>0);
}
} // namespace
#include "item-menu.inc"
void App::hotbar() {
    auto &g = equipment();
    InventoryLayout layout(ui.w);
    for (int i = 0; i < 10; i++) {
        Item k = i < 3 ? g.wear(i) : g.quick[i-3];
        bool active = i == g.active && k != None && (!alive || !pack().holstered);
        bool ready = k != None && (i < 3 || g.ready(k) > 0);
        Bounds b = layout.key(i);
        bool hover = b.hit(mx,my);
        box(ui,b,hover ? selected : ink,.94f);
        outline(ui,b,active ? orange : hover ? mint : edge,active ? 2 : 1,.85f);
        if (active) ui.rect(b.x+2,b.y+2,b.w-4,2,orange,.87f);
        ui.icon(k,b.x+19,b.y+4,b.w-38,45,false,ready ? 1.f : .19f,i<3 ? g.arms[i] : Kit{});
        ui.text(b.x+6,b.y+4,to_string((i+1)%10),13,active ? orange : ready ? white : ash);
        if (i >= 3 && k != None) {
            string count = to_string(g.ready(k));
            ui.text(b.x+b.w-5,b.y+4,count,12,ready ? mint : orange,1);
        }
    }
}
void App::stashSpace() {
#ifdef DC_FULL_DISTRICTS
    const auto &u=user();
    const auto &s=u.stash;
    const int used=occupiedCells(s), cells=s.capacity();
    const float w=std::min(1120.f,ui.w-80), left=(ui.w-w)*.5f, right=left+w;
    const float column=std::min(400.f,w*.37f), x=left+column+32, width=right-x;
    const Color dark{.047f,.078f,.106f}, rail{.12f,.208f,.239f};
    ui.rect(0,0,ui.w,720,{.012f,.022f,.043f},.958f);
    for(int i=0;i<3;i++)ui.rect(left+i*7,31,4,23,orange);
    ui.text(left+34,26,"STASH EXTENSIONS",29);
    ui.text(right,33,to_string(s[Credits])+" CR    /    IN STASH",16,mint,1);
    for(int y:{72,631})ui.rect(left,y,w,1,gray,.45f);
    ui.rect(left,98,column,507,dark);
    // Each square is one actual stash cell, including the rest of a
    // multi-cell object. Spare space and future rows have different inks.
    const float step=14, gx=left+23, gy=128, dx=gx+storeWidth*step+24;
    const float textW=left+column-dx-16;
    for(int k=0;k<storeSize;++k) {
        const float xx=gx+(k%storeWidth)*step, yy=gy+(k/storeWidth)*step;
        const bool live=k<cells;
        ui.rect(xx,yy,step-2,step-2,live?(s.owner(k)>=0?mint:rail):ink);
        if(!live)ui.rect(xx+4,yy+5,4,2,gray,.5f);
    }
    ui.rect(gx-8,gy,3,step*s.rowLimit-2,mint);
    ui.text(dx,129,"CAPACITY",14,mint);
    caption(ui,dx,153,to_string(cells),textW,50);
    caption(ui,dx,209,"of "+to_string(storeSize)+" cells",textW,16,gray);
    auto key=[&](float y,Color colour,int total,const char *name){
        ui.rect(dx,y+3,10,10,colour);
        caption(ui,dx+19,y,to_string(total)+" "+name,textW-19,15,white);
    };
    key(270,mint,used,"used");
    key(301,rail,cells-used,"free");
    key(332,ink,storeSize-cells,"locked");
    ui.rect(dx,389,textW,1,gray,.23f);
    ui.text(dx,412,"PERMANENT",14,orange);
    int bought=u.shelves*rowsPerShelf*storeWidth, baseCells=starterRows*storeWidth;
    auto source=[&](float y,const char *title,int total) {
        caption(ui,dx,y,title,textW-39,15,gray);
        ui.text(dx+textW,y,to_string(total),15,white,1);
    };
    source(451,"Starting",baseCells);
    source(485,"Bought",bought);
    source(519,"Earned",cells-baseCells-bought);
    ui.text(x,99,"BUY SHELVES",15,orange);
    ui.text(right,99,to_string(u.shelves)+" / "+to_string(paidShelves)+" INSTALLED",14,gray,1);
    ui.rect(x,128,width,107,dark);
    ui.rect(x,128,3,107,orange);
    const int next=u.shelves;
    const int price=next<paidShelves?shelfPrices[next]:0;
    const int amount=rowsPerShelf*storeWidth;
    if(price) {
        const bool funds=s[Credits]>=price, armed=confirmShelf==next && funds;
        caption(ui,x+20,150,"+"+to_string(amount)+" stash cells",width-245,24);
        caption(ui,x+20,189,funds?"Two permanent rows":to_string(price-s[Credits])+" CR short",width-245,15,funds?gray:orange);
        const string label=to_string(price)+" CR";
        if(funds) {
            if(button(right-214,157,194,(armed?"CONFIRM   ":"BUY   ")+label,true,48)) {
                if(armed) {command(Op::ExpandStash,next,price);confirmShelf=-1;}
                else confirmShelf=next;
            }
        } else {
            ui.rect(right-214,157,194,48,rail,.65f);
            ui.text(right-117,172,label,17,gray,.5f);
        }
    } else {
        ui.text(x+20,149,"Both shelves installed",23,white);
        ui.text(x+20,189,"+"+to_string(bought)+" permanent cells",15,mint);
    }
    ui.text(x,269,"CONTRACT REWARDS",15,mint);
    ui.text(right,269,"OPTIONAL",14,gray,1);
    float y=300;
    for(int j=storyCount;j<jobCount;++j) {
        if(!extraRows(j))continue;
        const auto &job=jobs[j];
        const int bit=1<<j;
        const bool done=u.done&bit, ready=u.secured&bit, available=jobOpen(j,u.done);
        const string status=done?"EARNED":ready?"HAND IN":u.accepted&bit?"TRACKED":available?"VIEW JOB":"LOCKED";
        const float textSpace=width-279;
        if(button(x,y,width,"",false,81)) {visit(j);return;}
        ui.rect(x,y,3,80,done?mint:ready?orange:gray);
        ui.text(x+19,y+20,"+"+to_string(extraRows(j)*storeWidth),24,done?mint:white);
        ui.text(x+19,y+49,"CELLS",11,gray);
        caption(ui,x+108,y+15,job.name,textSpace,20,white);
        caption(ui,x+108,y+46,string(traders[job.vendor])+"   /   "+districts[job.district].name,textSpace,14,gray);
        ui.text(right-19,y+32,status+"   >",14,done?mint:ready?orange:gray,1);
        y+=90;
    }
    caption(ui,x,588,"Contract rewards add space even if both shelves are installed.",width,15,gray);
    if(button(left,647,186,"ESC    LOADOUT",false,40))show(Pack);
    if(confirmShelf==next && price && button(right-170,647,170,"CANCEL",false,40))confirmShelf=-1;
#else
    show(Pack);
#endif
}

void App::inventory() {
    InventoryLayout l(ui.w);
    const float x = l.left, mid = l.mid, right = l.right, end = l.end, width = end - x;
    auto &g = equipment();
    const Bag *bag = store();
    const SortingLayout tray(l,tableMiddle || !bagTrail.empty());
    if (bag) scroll = clamp(scroll, 0, bag->rowLimit - InventoryLayout::visible);
    else scroll = 0;
    if(inv.panel!=ItemPanel::Closed) click=false;
    if(inv.reading!=None) {
        if(itemAt(inv.paperSlot)!=inv.reading ||
           (alive && externalSlot(inv.paperSlot.place) && inv.paperSite!=pack().opened))inv={};
        click=false;
    }
    Slot over = inv.reading==None ? inventorySlot(l) : Slot{};
    if (splitChanged(*this)) { inv={};notify("Stack changed"); }
    if (inv.split.limit) click=false;
    Slot hovered = inv.split.limit || inv.panel!=ItemPanel::Closed ? Slot{} : owner(over);
    if (inv.selected != None && (itemAt(inv.chosen) != inv.selected || copyChanged(inv,stock(inv.chosen.place)))) inv = {};
    bool movingStack=inv.dragging && isStackable(inv.held);
    int sourceCount=movingStack ? slotUnits(inv.source) : 0;
    bool splitting=movingStack && sourceCount>1 && (inv.control || (modifiers & SDL_KMOD_CTRL));
    int moving=inv.quantity ? inv.quantity : sourceCount;
    bool merging=movingStack && hovered.place!=P::Quick && hovered!=inv.source && itemAt(hovered)==inv.held;
    bool loading=movingStack && hovered.place==P::Wear && hovered.index>=0 && hovered.index<Head &&
                 compatibleCharge(itemAt(hovered),inv.held) && !alive;
    if (!inv.quantity) {
        if (merging) moving=std::min(moving,maxStack(inv.held)-slotUnits(hovered));
        if (loading) {
            auto &arm=g.arms[hovered.index];
            moving=std::min(moving,arm.accepts(inv.held)?arm.reloadRoom():arm.capacity());
        }
    }
    auto chosen = [&](Slot location) {
        return (inv.selected != None && inv.chosen == location) ||
               (!bagTrail.empty() && bagTrail.front().host==location);
    };
    auto hot = [&](Slot location) {
        return hovered == location && !inv.dragging;
    };
    auto section = [&](float x1,float x2,float y,string name,string stat,Color c = gray) {
        ui.text(x1,y,name,14,pale);
        ui.text(x2,y+1,stat,12,c,1);
    };
    ui.rect(0,0,ui.w,720,{.012f,.031f,.043f},.91f);
    ui.rect(0,0,ui.w,76,ink,.76f);
    const bool inspectFit=Bounds{x,11,52,52}.hit(mx,my) && inv.held==None && !inv.dragging &&
                          inv.panel==ItemPanel::Closed && !inv.split.limit && inv.reading==None;
    ui.rect(x,11,52,52,inspectFit?steel:plate);
    characterPreview(x,11,52,52);
    ui.rect(x,61,52,2,mint);
    ui.rect(x+42,11,10,2,mint);
    ui.rect(x+50,11,2,10,mint);
    const int body=alive && bagTrail.empty() ? game.luggageBody(pack().opened) : -1;
    const bool compact=body>=0 && width<1100;
    const bool shortTitle=compact && width<1020;
    const float healthX=x+(shortTitle ? 120 : 211);
    const float barX=end-(compact ? 355 : 430);
    int inspectNext=-1;
    ui.text(x+63,alive?12:23,alive ? (shortTitle ? "KIT" : "FIELD KIT") : "LOADOUT",25);
    if (alive) {
        const int cash=game.carried[id].credits(g);
        caption(ui,x+64,43,to_string(cash)+(shortTitle?" CR":" CR CARRIED"),healthX-x-70,13,cash?mint:gray);
        if (button(healthX,18,115,"X  HEALTH",false,39)) { show(Triage); return; }
        // Direct aim opens the exact pocket. A shoulder can land underneath
        // the body, so the rest of this one kill is also accessible here.
        if(body>=0) {
            constexpr const char *tags[]{"DUFFEL","CASE","LEFT","RIGHT","BODY"};
            const float start=healthX+125, w=std::floor((barX-6-start)/(carriedBags+1));
            for(int i=0;i<=carriedBags;++i) {
                int k=body-carriedBags+i;
                bool current=k==pack().opened;
                if(button(start+i*w,18,w-4,tags[i],current,39) && !current && !inv.dragging)
                    inspectNext=k;
            }
        }
    } else {
        if (button(x+211,19,178,"ESC    SAFEHOUSE",false,38)) show(Base);
    }
    if (page != Pack) return;
    const float kg = g.weight();
    const float limitKg=alive ? pack().loadLimit() : maxLoad;
    const bool heavy = kg >= limitKg*5/6;
    caption(ui,barX,20,decimal(kg)+" / "+to_string(int(limitKg))+" KG",111,14,heavy ? orange : white);
    ui.rect(barX,45,105,5,edge);
    ui.rect(barX,45,105*std::min(1.f,kg/limitKg),5,heavy ? orange : mint);
    if (alive)
        ui.text(end-(compact ? 173 : 186),28,pack().health.danger()?"CRITICAL":pack().health.vitality()<maxHealth?"HURT":"STABLE",15,pack().health.danger()?orange:mint,1);
    else {
        const auto &u=user();
        const bool hover=l.cash().hit(mx,my) && inv.panel==ItemPanel::Closed &&
                         !inv.split.limit && inv.reading==None && inv.held==None;
        if (hover) box(ui,l.cash(),selected);
        ui.text(end-186,19,to_string(u.stash[Credits])+" CR",17,hover?white:mint,1);
        const bool next=inv.selected==Credits && inv.chosen.place==P::Store && u.stash.stackCount(Credits)>1;
        const string label=u.legacyCredits ? to_string(u.legacyCredits)+" CR PENDING" :
            hover && u.stash[Credits] ? (next?"NEXT STACK":"FIND IN STASH") : "IN STASH";
        caption(ui,end-186,41,label,116,11,u.legacyCredits?orange:hover?mint:gray,1);
    }
    if (button(end-163,17,163,alive ? "RESUME RAID" : "DEPLOYMENT",true,42)) {
        if (alive) show(Raid);
        else show(Briefing);
        return;
    }
    ui.rect(x,75,width,1,edge,.78f);
    auto wear=[&](Slot s){ return armourLoss(*this,s); };
    auto conditionInk=[](int damage) { return damage>=75 ? pink : damage>=45 ? orange : mint; };
    auto conditionText=[](int damage) { return damage==100 ? string("BROKEN") : to_string(100-damage)+"%"; };
    section(x,x+l.kitWidth,92,"EQUIPMENT","CONDITION",gray);
    section(x,x+l.kitWidth,350,"WEAPONS","1   /   2   /   3");
    for (int i = 0; i < WearCount; i++) {
        auto b = l.wear(i);
        Slot s{P::Wear,i};
        Item k = g.wear(i);
        bool hover = hot(s), active = i < Head && i == g.active && k != None;
        box(ui,b,hover ? selected : plate,.90f);
        outline(ui,b,chosen(s) ? mint : active ? orange : edge,1,hover||chosen(s)||active ? 1 : .48f);
        float imageWidth = i < Head ? b.w*.43f : 62;
        ui.icon(k != None ? k : ghosts[i],b.x+3,b.y+4,imageWidth,b.h-8,false,k == None ? .14f : 1,
                i<Head ? g.arms[i] : Kit{});
        float tx = b.x+imageWidth+13;
        bool armed=i<Head && k!=None;
        ui.text(tx,b.y+(armed ? 6 : i<Head ? 11 : 8),wearNames[i],11,active ? orange : gray);
        ui.text(tx,b.y+(armed ? 20 : i<Head ? 29 : 24),k == None ? "Empty" : items[k].name,16,k == None ? ash : white);
        if (i < Head) {
            ui.text(b.x+b.w-13,b.y+10,to_string(i+1),15,active ? orange : gray,1);
            if (k != None) {
                Item fuel=g.reserveType(i);
                int spare=g.count(fuel);
                string load=to_string(g.arms[i].shots())+"/"+to_string(g.arms[i].fullShots())+" shots"+
                            "  +  "+to_string(spare)+" "+reserveName(fuel);
                caption(ui,tx,b.y+40,load,b.x+b.w-tx-8,12,spare ? mint : orange);
                for (int j=0; j<partCount; j++)
                    ui.rect(b.x+b.w-10-(partCount-j)*5,b.y+27,3,4,g.arms[i].parts[j] == None ? edge : mint);
            }
        } else if (k != None) {
            if (isArmour(k)) {
                int damage=wear(s);
                ui.text(b.x+b.w-11,b.y+8,conditionText(damage),12,conditionInk(damage),1);
                ui.rect(tx,b.y+b.h-7,b.w-86,3,edge);
                ui.rect(tx,b.y+b.h-7,(b.w-86)*(100-damage)*.01f,3,conditionInk(damage));
            } else {
                string val = i == Rig ? "6 SLOTS" : to_string(g.capacity())+" SLOTS";
                ui.text(b.x+b.w-11,b.y+20,val,12,gray,1);
            }
        }
    }
    if (!alive) {
        for (int i : {Holster,Backpack}) {
            Item k = i == Holster ? Kite : Satchel;
            auto b = l.wear(i);
            if (user().canIssue(k) && button(b.x+b.w-104,b.y+11,92,"ISSUE",false,32))
                command(Op::Issue, k);
        }
    }
    auto cell = [&](Bounds r, bool enabled = true) {
        box(ui,{r.x+1,r.y+1,r.w-2,r.h-2},enabled ? plate : ink,enabled ? .86f : .45f);
        outline(ui,{r.x+1,r.y+1,r.w-2,r.h-2},edge,1,enabled ? .46f : .15f);
        if (enabled && r.hit(mx,my) && !inv.dragging)
            box(ui,r,gray,.08f);
    };
    auto tile = [&](Slot s,Bounds b,Item k,int amount,bool turn) {
        bool on = hot(s), highlight = chosen(s);
        b.x++; b.y++; b.w-=2; b.h-=2;
        box(ui,b,on ? selected : Color{.091f,.142f,.152f});

        outline(ui,b,highlight ? mint : on ? white : edge,highlight ? 2 : 1);
        bool origin=inv.dragging && inv.source==s;
        const Kit kit=isFrame(k) ? itemKit(s) : Kit{};
        ui.icon(k,b.x+1,b.y+1,b.w-2,b.h-(k==Credits?16:2),turn,origin ? .25f : 1.f,kit);
        if (kit.frame==k) {
            const int n=kit.fitted();
            const string power=to_string(kit.shots())+"/"+to_string(kit.fullShots());
            const float bw=std::min(b.w-4,ui.measure(power,12)+10);
            ui.rect(b.x+b.w-2-bw,b.y+b.h-19,bw,15,ink,.92f);
            caption(ui,b.x+b.w-2-bw*.5f,b.y+b.h-18,power,bw-4,12,kit.shots() ? white : orange,.5f);
            if (n) {
                const string label=to_string(n)+(n==1 ? " MOD" : " MODS");
                const float w=std::min(b.w-4,ui.measure(label,11)+10);
                ui.rect(b.x+2,b.y+2,w,15,ink,.92f);
                caption(ui,b.x+2+w*.5f,b.y+3,label,w-5,11,mint,.5f);
            }
        }
        if (highlight || on) outline(ui,b,highlight ? mint : white,2);
        if (isStackable(k)) {
            int cap=maxStack(k);
            int n=origin && !splitting && hovered.place!=P::Quick ? std::max(0,amount-moving) : amount;
            Color tone=origin ? orange : k==Credits || n==cap ? mint : white;
            const float y=b.y+b.h-16;
            float badge=cap<10 ? 29.f : b.w-2;
            ui.rect(b.x+b.w-1-badge,y,badge,15,ink,.94f);
            const string label=k==Credits ? to_string(n)+" CR" : to_string(n)+"/"+to_string(cap);
            caption(ui,b.x+b.w-1-badge*.5f,y,label,badge-2,12,tone,.5f);
            ui.rect(b.x+1,y+13,b.w-2,2,edge);
            ui.rect(b.x+1,y+13,(b.w-2)*n/cap,2,tone);
        }
        if (isArmour(k)) {
            int damage=wear(s);
            float y=b.y+b.h-19;
            ui.rect(b.x+1,y,b.w-2,18,ink,.88f);
            ui.text(b.x+5,y+1,conditionText(damage),11,conditionInk(damage));
            ui.rect(b.x+2,y+15,(b.w-4)*.01f*(100-damage),2,conditionInk(damage));
        }
        if (holdsItems(k)) {
            auto grid = bagGrid(s);
            auto p = pocket(grid);
            int total = p ? p->used() : 0;
            bool pending=p && (p->partial || p->searchTag);
            bool active=pending && (p->searchTag ? p->searchTag==pack().searchTag :
                                    pack().searchPocket==grid.bag && pack().searchUntil);
            string tag = pending ? (active ? "SEARCHING" : "UNSEARCHED") :
                         total ? to_string(total)+"/"+to_string(cargoSize(k)) : "OPEN";
            float w = ui.measure(tag,11)+9;
            ui.rect(b.x,b.y+b.h-16,w,16,ink,.92f);
            caption(ui,b.x+4,b.y+b.h-15,tag,b.w-7,11,pending ? gold : total ? mint : itemColour(k));
        }
        if (s.place == P::Cell && s.index < readyCount)
            for (int index = 0; index < keyCount; index++)
                if (g.quick[index] == k) {
                    ui.rect(b.x,b.y,16,16,ink,.89f);
                    ui.text(b.x+4,b.y+1,to_string((index+4)%10),12,mint);
                }
    };
    for (int m : {headMount,chestMount}) {
        Slot s{P::Mount,m};
        Bounds r = l.socket(m);
        Item k = g.at(s);
        if (k != None) tile(s,r,k,1,false);
        else {
            cell(r);
            ui.text(r.x+r.w/2,r.y+4,"+",21,g.wear(m==headMount?Head:Body)==None ? ash : mint,.5f);
            ui.text(r.x+r.w/2,r.y+30,m==headMount?"MOUNT":"LINER",10,gray,.5f);
        }
    }
    section(mid,mid+6*l.cell,92,"POCKETS","ANY 1x1 ITEM");
    for(int slot:{Rig,Backpack}) {
        const bool rig=slot==Rig;
        float y=rig?176:258;
        const auto tag=g.unsearched[slot-Rig];
        const string label=rig ? (g.wear(Rig)==None?"NO RIG":"QUICK USE") :
            g.capacity()?to_string(g.cargo())+" / "+to_string(g.capacity())+" SLOTS":"NO PACK";
        section(mid,mid+6*l.cell,y,rig?"CHEST RIG":"BACKPACK",tag?"":label,
                rig?gray:g.capacity()?mint:orange);
        if(tag) {
            bool active=tag==pack().searchTag;
            if(button(mid+6*l.cell-92,y-6,92,active?"STOP":"SEARCH",false,25))
                dispatch({Op::Search,active?0:1,-1,{P::Wear,slot}});
            float f=active?clamp(1.f-(pack().carryUntil-game.time)/float(searchTicks(pack().xp[3])),0.f,1.f):0.f;
            if(active)ui.rect(mid,y+18,(6*l.cell-97)*f,2,mint);
        }
    }
    for (int j = 0; j < cellCount; j++) {
        bool enabled = j < pocketCount || (j < readyCount ? g.wear(Rig)!=None : j < readyCount+g.capacity());
        cell(l.carried(j),enabled && !g.pending(j));
    }
    if (!g.capacity())
        ui.text(mid+l.cell*3,363,"Equip a backpack to carry loot",15,gray,.5f);
    if (g.wear(Rig) == None)
        ui.text(mid+l.cell*3,217,"Equip a web rig",14,gray,.5f);
    for (int j = 0; j < cellCount; j++) {
        Item k = g.cells[j];
        if (k == None) continue;
        Bounds r = l.carried(j);
        auto sz = footprint(k,g.turned(j));
        r.w*=sz.w; r.h*=sz.h;
        tile({P::Cell,j},r,k,g.units(j),g.turned(j));
    }
    if (alive) {
        ui.text(mid+6*l.cell,125,"WATER  "+to_string(int(pack().water)),12,pack().water<25?orange:mint,1);
        ui.text(mid+6*l.cell,146,"FOOD  "+to_string(int(pack().food)),12,pack().food<25?orange:mint,1);
    } else if (g.cargo() && button(mid+l.cell*4+6,124,l.cell*2-6,"UNLOAD",false,36))
        command(Op::Unload);
    else if (!g.cargo()) {
        ui.text(mid+6*l.cell,125,"CARGO",11,ash,1);
        ui.text(mid+6*l.cell,143,"EMPTY",13,gray,1);
    }
    auto active = g.wear(g.active);
    auto weapon=active==None?string("UNARMED"):uppercase(items[active].name);
    if(hasCoil(active))weapon+="   /   "+string(g.arms[g.active].winding().label)+" COIL";
    section(mid,mid+6*l.cell,486,"MODULES",weapon,orange);
    for (int n=0;n<partCount;n++) {
        int m = mount(g.active,n);
        Slot s{P::Mount,m};
        Bounds r=l.socket(m);
        Item k=g.at(s);
        const bool locked=alive && g.lockedMount(s);
        if (k!=None) {
            tile(s,r,k,1,false);
            if(locked)ui.rect(r.x+3,r.y+r.h-4,r.w-6,2,gold);
        } else {
            bool available = frameSlot(active,n);
            cell(r,available);
            ui.text(r.x+r.w/2,r.y+4,available && !locked ? "+" : "-",20,available ? gray : edge,.5f);
            if(locked && available)ui.rect(r.x+3,r.y+r.h-4,r.w-6,2,gold);
            caption(ui,r.x+r.w/2,r.y+32,socketNames[n],r.w-2,10,available ? gray : ash,.5f);
        }
    }
    auto stockGrid=[&](const Bag &shelf,P place,int offset,int rows,float top,float bottom,auto square) {
        ui.clipTop=top;
        ui.clipBottom=bottom;
        for (int i=0;i<storeWidth*rows;i++)
            cell(square(i,0));
        for (int k=0;k<Count;k++) {
            if (isStackable(k)) continue;
            for (int copy=0;copy<shelf[k];++copy) {
                int pos=shelf.anchor(k,copy);
                if (pos<0 || pos/storeWidth>=offset+rows) continue;
                bool turn=shelf.turned(k,copy);
                auto dims=footprint(Item(k),turn);
                if (pos/storeWidth+dims.h<=offset) continue;
                auto r=square(pos,offset);
                r.w*=dims.w; r.h*=dims.h;
                tile({place,k,uint32_t(copy)},r,Item(k),1,turn);
            }
        }
        // One icon per physical stack. places[k] is only the first anchor.
        for (int pos=offset*storeWidth; pos<(offset+rows)*storeWidth; ++pos) {
            Item k=shelf.stackAt(pos);
            if (k!=None)
                tile({place,k,uint32_t(pos+1)},square(pos,offset),k,shelf.unitsAt(pos),false);
        }
        ui.clipTop=0;
        ui.clipBottom=720;
    };
    if (bag) {
        const auto &sites = world(game.bits).sites;
        string name = !alive ? "STASH" : pack().opened < int(sites.size()) ?
            uppercase(sites[pack().opened].name) : game.loot[pack().opened].type == 1 ? "BODY" : "GROUND BAG";
        if(alive)if(auto tag=game.loot[pack().opened].luggageName())name=uppercase(tag);
        const bool searching=alive && pack().searching();
        const bool paused=alive && pack().searchPaused;
        const float progress=searching && !paused ?
            clamp(1.f-(pack().searchUntil-game.time)/float(searchTicks(pack().xp[3])),0.f,1.f) : 0;
        string cells=to_string(occupiedCells(*bag))+" / "+to_string(bag->capacity())+" CELLS";
        if (searching && pack().searchPocket) {
            auto grid=pocket({P::StoredBag,-1,pack().searchPocket});
            if (grid) name+="    /    "+uppercase(items[grid->type].name);
        }
        int task=-1;
        if(alive && !searching)for(int j=0;j<jobCount;++j)
            if((user().accepted&(1<<j)) && jobs[j].district==game.bits.district &&
               jobs[j].site==pack().opened){task=j;break;}
        bool handoff=task>=0 && jobs[task].objective==Objective::Supply;
        if(task>=0 && !locks::eligible(pack(),task)){
            name="CONTRACT   /   DEPLOY WITH KEY";
            handoff=false;
        }
        if(task>=0 && (handoff || jobs[task].objective==Objective::Survey) && (pack().found&(1<<task))) {
            name="LOGGED    /    EXTRACT";
            handoff=false;
        }
        if(handoff && button(end-254,84,154,"LEAVE "+uppercase(items[jobs[task].item].name),true,28))
            command(Op::Supply,task);
#ifdef DC_FULL_DISTRICTS
        if(!alive) {
            const float w=end-right-186;
            if(button(right,84,w,"",false,28) && inv.held==None){show(StashSpace);return;}
            caption(ui,right+7,91,"STASH   "+to_string(occupiedCells(*bag))+"/"+to_string(bag->capacity()),w-37,14,white);
            ui.text(right+w-9,89,bag->rowLimit<storeRows?"+":">",18,mint,1);
        } else
#endif
        caption(ui,right,92,searching || task>=0 ? name : name+"    "+cells,
                end-right-(handoff?264:alive?105:195),15,white);
        if (!alive && button(end-179,84,82,"TABLE",tableOpen,28)) {
            if (tableOpen) closeTable();
            else {tableOpen=true;inv={};}
        }
        if (searching) {
            if (button(end-91,84,91,paused ? "RESUME" : "STOP",false,26))
                dispatch({Op::Search,paused?1:0,pack().opened});
            ui.rect(end-91,111,91,3,edge);
            ui.rect(end-91,111,91*progress,3,mint);
        } else if (button(end-91,84,91,"SORT",false,28))
            command(Op::Sort,0,alive ? pack().opened : -1);
        stockGrid(*bag,P::Store,scroll,InventoryLayout::visible,118,461,
                  [&](int i,int offset){return l.storage(i,offset);});
        float sy=118;
        ui.rect(end-8,sy,5,343,edge,.7f);
        ui.rect(end-8,sy+343.f*scroll/bag->rowLimit,5,343.f*InventoryLayout::visible/bag->rowLimit,mint,.85f);
        if (click && mx >= end-16 && mx < end+4 && my >= sy && my < sy+343) {
            scroll=clamp(int((my-sy)*bag->rowLimit/343)-3,0,bag->rowLimit-InventoryLayout::visible);
            click=false;
        }
        if (!bag->slots() || scroll >= bag->rows()) {
            float cx = (right+end-16)/2;
            ui.rect(cx-113,261,226,51,ink,.95f);
            if (searching && !bag->slots()) {
                ui.text(cx,273,paused ? "SEARCH PAUSED" : "RUMMAGING",14,white,.5f);
                ui.rect(cx-88,296,176,3,edge);
                ui.rect(cx-88,296,176*progress,3,mint);
            } else ui.text(cx,278,scroll ? "SCROLL UP FOR ITEMS" : "EMPTY",14,gray,.5f);
        }
    } else {
        section(right,end,92,"FIELD STATUS", game.night ? "BLACKOUT" : "DUSK",orange);
        box(ui,{right,118,end-right,267},plate,.76f);
        const auto &diet=pack().diet;
        if(diet.odour || diet.rebound || pack().overloaded() ||
           std::any_of(diet.remaining.begin(),diet.remaining.end(),[](int n){return n>0;})) {
            const char *scent=diet.odour==101 ? "DELAYED" : !diet.odour ? "CLEAR" :
                              diet.odour<24 ? "FAINT" : diet.odour<55 ? "STRONG" : "INTENSE";
            caption(ui,right+15,130,"SCENT   /   "+string(scent),.5f*(end-right)-16,14,diet.odour>=24?orange:mint);
            caption(ui,end-15,130,pack().overloaded()?"OVERLOADED":
                to_string(user().tolerance.risk())+"% REJECTION",.5f*(end-right)-16,14,pack().overloaded()?pink:gray,1);
            int count=0;
            auto row=[&](const char *effect,int ticks,Color col) {
                if(!ticks)return;
                float w=(end-right-40)*.5f, x=right+15+count%2*(w+10),y=155+18*int(count/2);
                ++count;
                caption(ui,x,y,effect,w-42,13,col);
                ui.text(x+w,y,to_string((ticks+59)/60)+"s",13,white,1);
            };
            row("REBOUND",diet.rebound,pink);
            for(int i=0;i<benefits;++i)row(benefitInfo[i].name,diet.remaining[i],
                (i==int(Benefit::Clot) || i==int(Benefit::Strength)) && diet.remaining[i]<=600 ? orange:mint);
            if(!count)caption(ui,right+15,163,pack().overloaded()?"Unload to sprint or jump.":"Horrors can follow a fresh trail.",end-right-30,14,gray);
        } else if (active != None)
            ui.icon(active,right+18,136,end-right-36,120,false,1,g.arms[g.active]);
        else
            ui.text((right+end)/2,185,"NO FRAME EQUIPPED",16,gray,.5f);
        ui.text(right+16,272,active == None ? "Unarmed" : items[active].name,21);
        if (active!=None)
            caption(ui,end-16,276,to_string(pack().energy())+" / "+to_string(pack().kit().fullShots())+" shots"+
                    "   +   "+to_string(pack().reserve())+" "+reserveName(g.reserveType(g.active)),end-right-145,14,mint,1);
        ui.rect(right+16,308,end-right-32,1,edge);
        ui.text(right+16,322,pack().health.bleeding() && diet.has(Benefit::Clot)?"BLEED PAUSED  /  X": pack().health.bleeding() ? (pack().health.worst()==Bleed::Heavy ? "HEAVY BLEED  /  X" : "LIGHT BLEED  /  X") : "NO BLEEDING",14,pack().health.bleeding()?orange:mint);
        if (pack().venom || pack().slick)
            ui.text(end-16,322,pack().venom ? "VENOM  /  X" : "SLOWED",14,pink,1);
        string torch = !g.lamp() ? "No torch" : pack().torch ? "Torch on" : "Torch off";
        string nv = g.helmetMod != NightGlass ? "No night vision" : pack().vision ? "Night vision on" : "Night vision off";
        ui.text(right+16,351,"L   "+torch+"         G   "+nv,14,gray);
        Bounds ground = l.region({P::Ground},0);
        box(ui,ground,ink,.6f);
        outline(ui,ground,edge);
        ui.text((right+end)/2,421,"DROP ON GROUND",14,gray,.5f);
    }

    Slot inspect = itemAt(hovered)!=None && hovered.place!=P::Quick ? hovered : inv.chosen;
    if (inv.dragging) inspect = inv.source;
    Item k = itemAt(inspect);
    float infoW=end-right;
    ui.rect(right,471,infoW,93,plate,.95f);
    if (k != None) {
        auto &def=items[k];
        bool turn = inv.dragging ? inv.rotated : rotated(inspect);
        auto dims=footprint(k,turn);
        int count=isStackable(k) ? slotUnits(inspect) : 1;
        const int damage=wear(inspect);
        const Kit build=itemKit(inspect);
        ui.icon(k,right+4,478,67,77,false,1,build);
        float tx = right+79;
        caption(ui,tx,479,def.name,infoW-232,18);
        float massKg=holdsItems(k) ? bagWeight(inspect) : def.kg*count;
        massKg+=build.extraWeight();
        string mass=k==Credits ? decimal(massKg*1000)+" G" : isAmmo(k) ? to_string(int(std::lround(massKg*1000)))+" G" : decimal(massKg)+" KG";
        string size = to_string(dims.w)+"x"+to_string(dims.h)+"   /   "+mass;
        ui.text(end-10,482,size,12,itemColour(k),1);
        const auto *contents = !alive && stockSlot(inspect.place) && holdsItems(k)
            ? pockets(inspect.place)->get(Pockets::storeKey(k,inspect.bag)) : nullptr;
        const bool packed = contents && contents->used();
        if (isArmour(k)) {
            const string area=fits(k)==Head ? "Head" : k==Weave ? "Chest" : "Chest + abdomen";
            bool lined=inspect.place==P::Wear && g.armourMod==Liner;
            string rating=area+"   /   "+conditionText(damage);
            if (damage<100) rating+="   /   "+to_string(protection(k,damage,lined,Impact::Militia))+"% vs militia";
            caption(ui,tx,502,rating,infoW-87,13,conditionInk(damage));
        } else if (build.frame!=None) {
            caption(ui,tx,502,kitLabel(build),infoW-87,13,mint);
        } else if (k==Credits) {
            const char *hint=alive ? "Extract to stash" :
                inspect.place==P::Store ? "Available to spend" : "Move to stash to spend";
            caption(ui,tx,502,to_string(count)+" CR    /    "+hint,infoW-87,13,mint);
        } else if (specimen(k)) {
            const auto dose=doseFor(k);
            const auto &info=benefitInfo[int(dose.benefit)];
            caption(ui,tx,502,to_string(dose.seconds)+"s   "+info.use,infoW-87,14,mint);
        } else if (isStackable(k)) {
            string stack=to_string(count)+" / "+to_string(maxStack(k))+" "+(isAmmo(k) ? reserveName(k) : "STACK");
            string unit=isAmmo(k) ? to_string(int(std::lround(def.kg*1000)))+" G EACH" : def.desc;
            caption(ui,tx,502,stack+"     "+unit,infoW-87,13,mint);
        } else caption(ui,tx,502,packed ? "Empty this bag before trading." : def.desc,infoW-87,13,gray);
        if(alive && g.lockedMount(inspect)) {
            caption(ui,tx,533,"FITTED   /   SAFEHOUSE WORKBENCH",infoW-87,13,gold);
        } else if (inv.selected == k && inv.chosen==inspect && !inv.dragging) {
            float bx=tx;
            auto act=[&](float w, const string &label) {
                bool yes=button(bx,525,w,label,false,32);
                bx+=w+5;
                return yes;
            };
            bool external = inspect.place==P::Store;
            bool loadable=!alive && isAmmo(k) && std::any_of(g.arms.begin(),g.arms.end(),
                    [k](const Kit &arm) { return compatibleCharge(arm.frame,k) && (!arm.accepts(k) || arm.reloadRoom()>0); });
            bool equip = (isGear(k)||isModule(k)||loadable) && (!alive || !g.needsBench(k,inspect,{P::Equip})) &&
                         (stockSlot(inspect.place)||inspect.place==P::Cell||insideBag(inspect.place));
            bool ready = usable(k) && inspect.place==P::Cell && alive;
            bool sell = external && !alive && def.value && !packed;
            const bool canMod=!alive && isFrame(k);
            float each = std::floor((end-tx-12)/(1+int(equip)+int(ready)+int(sell)+int(canMod)+int(holdsItems(k))))-4;
            if (act(std::min(each,111.f),external?"TAKE": !alive?"STASH":bag?"STORE":"DROP")) {
                if (alive && !bag) moveItem(k,inspect,{P::Ground});
                else quickMove(k,inspect,false);
            }
            if (holdsItems(k) && act(std::min(each,86.f),"OPEN")) openBag(inspect);
            if (equip && act(std::min(each,96.f),isAmmo(k)?"LOAD":isModule(k)?"FIT":"EQUIP"))
                quickMove(k,inspect,true);
            if (ready) {
                const int wait=specimen(k)?pack().diet.blockedFor(doseFor(k).benefit):0;
                if(wait)caption(ui,bx+4,533,"WAIT   "+to_string((wait+59)/60)+"s",each-4,13,gray);
                else {
                    const auto action=specimen(k) ? "EAT / "+to_string(user().tolerance.risk())+"% RISK" : string("USE");
                    if(act(std::min(each,specimen(k)?166.f:88.f),action))dispatch({Op::Use,k,0,inspect});
                }
            }
            if (canMod && act(std::min(each,84.f),"MOD")) {
                modWeapon(inspect);
                return;
            }
            if (sell && act(std::min(each,115.f),build.fitted() ? "SELL KIT" : "SELL"))
                showItem(inspect,k,ItemPanel::Buyers);
        } else {
            if(specimen(k))caption(ui,tx,533,to_string(user().tolerance.risk())+"% REJECTION",infoW-226,13,orange);
            else caption(ui,tx,533,requiresBench(k)?"WORKBENCH":groupName[itemGroup(k)],infoW-226,13,requiresBench(k)?gold:itemColour(k));
            string action=inv.dragging ? "R   ROTATE" : !alive && isFrame(k) ? "2x LMB   MOD" : "RMB   ACTIONS";
            if (isStackable(k) && count>1) action=inv.quantity ? "WHEEL   ADJUST" : "CTRL + DRAG   SPLIT";
            else if (isStackable(k) && inv.dragging) action="MOVE STACK";
            caption(ui,end-12,533,action,134,12,gray,1);
        }
    } else {
        ui.text(right+15,484,alive && pack().health.bleeding() ? (pack().health.worst()==Bleed::Heavy ? "HEAVY BLEED  /  X" : "LIGHT BLEED  /  X") :
                !g.capacity() ? "BACKPACK REQUIRED" : "ITEM INSPECTOR",14,
                (alive && pack().health.bleeding()) || !g.capacity() ? orange : mint);
        if(alive && bag) {
            caption(ui,right+15,511,"Ctrl-click to take one item or stack. Drag to place it.",infoW-30,14);
            caption(ui,right+15,535,"Double-click to open a bag. Right-click for actions.",infoW-30,13,gray);
        } else {
            caption(ui,right+15,511,"Right-click for actions. Drag to move or fit.",infoW-30,14);
            caption(ui,right+15,535,bag ? "Double-click a weapon to mod it, or a bag to open it." :
                    "Aim at a container or body and press F to search.",infoW-30,13,gray);
        }
    }
    section(x,end,584,"QUICK ACCESS","HOVER OVER A SUPPLY IN POCKETS OR RIG + PRESS 4-0     /     CLICK A SHORTCUT TO CLEAR");
    hotbar();
    ui.rect(x,677,width,1,edge);
    string hint="CTRL + CLICK   Transfer     ALT + CLICK   Equip     CTRL + DRAG   Split     R   Rotate     DOUBLE-CLICK   ";
    hint+=alive ? "Open bag or rig       DEL   Drop" : "Mod weapon or open bag";
    caption(ui,x,692,hint,width-205,13,gray);
    ui.text(end,691,alive?"TAB    RESUME":"ESC    SAFEHOUSE",14,mint,1);
    if (click && mx >= end-166 && mx < end && my >= 680 && my <= 716) show(alive ? Raid : Base);
    if (tableOpen) {
        auto panel=tray.panel;
        ui.rect(panel.x+6,panel.y+7,panel.w,panel.h,{0,0,0},.5f);
        box(ui,panel,ink);
        outline(ui,panel,edge);
        ui.rect(panel.x,panel.y,panel.w,3,mint);
        caption(ui,panel.x+10,102,"SORTING TABLE",panel.w-104,16,mint);
        auto tool=[&](Bounds b,string label){
            bool on=b.hit(mx,my);
            box(ui,b,on?selected:plate);
            outline(ui,b,on?mint:edge);
            ui.text(b.x+b.w*.5f,b.y+6,label,14,on?mint:white,.5f);
        };
        tool(tray.close,"X");
        if(bagTrail.empty())tool(tray.dock,tableMiddle ? "<" : ">");
        stockGrid(user().table,P::Table,tableScroll,tray.visible,tray.top,tray.bottom,
                  [&](int i,int offset){return tray.square(i,offset);});
        const float rail=panel.x+panel.w-10,height=tray.bottom-tray.top;
        ui.rect(rail,tray.top,4,height,edge);
        ui.rect(rail,tray.top+height*tableScroll/storeRows,4,height*tray.visible/storeRows,mint);
        caption(ui,panel.x+11,505,"SHIFT + CLICK    Move to or from table",panel.w-22,14,white);
        caption(ui,panel.x+11,531,"Close to return items to the stash.",panel.w-22,13,gray);
    }
    if (!bagTrail.empty()) {
        auto current = bagTrail.back();
        Bounds panel = l.window();
        float x1 = panel.x+14, x2 = panel.x+panel.w-14;
        int capacity = cargoSize(current.type);
        const auto *contents = pocket(current.grid);
        bool worn = current.host.place==P::Wear;
        const bool rig=current.type==Webbing;
        int used = contents ? contents->used() : 0;
        if (worn) for (int i=current.grid.index;i<current.grid.index+capacity;++i)
            if (g.cells[i]!=None) used+=footprint(g.cells[i]).area();
        const Color accent = itemColour(current.type);
        ui.rect(panel.x+6,panel.y+7,panel.w,panel.h,{0,0,0},.52f);
        box(ui,panel,{.033f,.068f,.079f});
        outline(ui,panel,edge);
        ui.rect(panel.x,panel.y,panel.w,3,prioritizeBag ? gold : accent);
        auto control = [&](Bounds b, const string &label, bool on=true) {
            bool over = on && b.hit(mx,my);
            box(ui,b,over ? selected : plate);
            outline(ui,b,over ? mint : edge,1,on ? 1 : .23f);
            ui.text(b.x+b.w*.5f,b.y+7,label,13,over ? mint : on ? white : ash,.5f);
        };
        control({panel.x+12,97,63,30},bagTrail.size()>1 ? "< BACK" : "CLOSE");
        control({panel.x+panel.w-42,97,31,30},"X");
        auto root = bagTrail.front().host;
        string origin = root.place==P::Store ? (alive ? "LOOT" : "STASH") : root.place==P::Table ? "TABLE" : "GEAR";
        if (bagTrail.size()>1) origin += "   /   "+uppercase(items[bagTrail[bagTrail.size()-2].type].name);
        caption(ui,panel.x+87,105,origin,x2-panel.x-130,12,gray);
        ui.icon(current.type,x1,137,48,45);
        caption(ui,x1+58,138,uppercase(items[current.type].name),panel.w-158,19);
        ui.text(x1+58,162,decimal(bagWeight(current.host))+" KG",12,gray);
        int copies = root.place == P::Store && bag ? (*bag)[root.index] : 1;
        if (copies>1 && bagTrail.size()==1) {
            control({panel.x+panel.w-118,137,30,30},"<");
            control({panel.x+panel.w-42,137,30,30},">");
            ui.text(x2-51,145,to_string(root.bag+1),12,mint,.5f);
        }
        string where = copies>1 ? (rig ? "RIG " : "BAG ")+to_string(root.bag+1)+" OF "+to_string(copies) :
                         worn ? "WORN" : "INSIDE";
        if (bagTrail.size()>1) where = "LAYER "+to_string(bagTrail.size());
        ui.text(x1,191,where,12,accent);
        ui.text(x2,191,to_string(used)+" / "+to_string(capacity)+" SLOTS",12,mint,1);
        for (int i=0; i<capacity; ++i) cell(l.pocket(i));
        for (int i=0; i<capacity; ++i) {
            Slot s = current.grid;
            s.index = (worn ? current.grid.index : 0)+i;
            Item item = itemAt(s);
            if (item==None) continue;
            auto r = l.pocket(i);
            auto shape = footprint(item,rotated(s));
            r.w*=shape.w; r.h*=shape.h;
            tile(s,r,item,slotUnits(s),rotated(s));
        }
        float divider = 225.f+48*(capacity/packWidth);
        ui.rect(x1,divider,x2-x1,1,edge);
        const auto heldTag=worn?g.unsearched[current.host.index-Rig]:contents?contents->searchTag:0;
        bool pending=heldTag || (contents && contents->partial);
        bool active=heldTag?heldTag==pack().searchTag:pack().searchPocket==current.grid.bag && pack().searchUntil;
        if (pending) {
            caption(ui,(x1+x2)*.5f,divider+10,active ? "SEARCHING" : pack().searchPaused ? "SEARCH PAUSED" :
                    "WAITING TO SEARCH",x2-x1,13,gold,.5f);
            if(active) {
                float f=clamp(1.f-((heldTag?pack().carryUntil:pack().searchUntil)-game.time)/float(searchTicks(pack().xp[3])),0.f,1.f);
                ui.rect(x1,divider,x2-x1,2,edge);
                ui.rect(x1,divider,(x2-x1)*f,2,mint);
            }
        } else if (!used) ui.text((x1+x2)*.5f,divider+10,"EMPTY",13,gray,.5f);
        ui.text(x1,461,prioritizeBag ? "CTRL + CLICK   Move items here" : "CTRL + CLICK   Quick transfer",13,prioritizeBag ? gold : white);
        ui.text(x1,484,bagTrail.size()>1?"ESC   Back one layer":"ESC   Close window",13,gray);
        control({panel.x+14,520,109,30},worn ? (rig ? "STOW RIG" : "STOW BAG") : (rig ? "EQUIP RIG" : "EQUIP BAG"),!worn||bag);
        Bounds target{x2-119,520,119,30};
        control(target,pending?(active?"STOP":"SEARCH"):prioritizeBag?"PRIORITY   ON":"PRIORITY   OFF");
        if((prioritizeBag && !pending) || (pending && !active))outline(ui,target,gold);
    }
    if (inv.dragging && inv.held != None) {
        Slot to=dropTarget(over);
        auto size=footprint(inv.held,inv.rotated);
        auto move=moveRequest(inv.held,inv.source,to,inv.rotated,uint16_t(splitting ? 1 : inv.quantity));
        const auto previous=game.problem;
        bool fit = to.place==P::Quick ?
                inv.source.place==P::Cell && inv.source.index<readyCount && usable(inv.held) :
                to.place!=P::Invalid && game.transfer(id,move,true);
        const auto reason=game.problem;
        game.problem=previous;
        const bool fitting=move.target!=None;
        const bool deposit=(insideBag(to.place) && to.index<0) ||
            (to.place==P::Wear && holdsItems(itemAt(hovered)) && fits(inv.held)!=to.index);
        const bool window=!bagTrail.empty() && bagTrail.back().grid.place==P::Cell &&
                          over.place==P::Cell && l.window().hit(mx,my);
        Color tint = fit ? mint : orange;
        Bounds b = to.place==P::Table ? tray.square(to.index,tableScroll) : l.region(to,scroll);
        if (my >= 609 && to.place == P::Wear && to.index < 3) b=l.key(to.index);
        if (to.place!=P::Wear && (fitting || deposit)) {
            Slot host = owner(over);
            if (host.place==P::Table) b=tray.square(user().table.anchor(host.index,host.bag),tableScroll);
            else if (host.place==P::Store) b=l.storage(store()->anchor(host.index,host.bag),scroll);
            else if (insideBag(host.place)) b=l.pocket(host.index);
            else if (window) b=l.pocket(host.index-bagTrail.back().grid.index);
            else b=l.carried(host.index);
            auto dims=footprint(itemAt(host),rotated(host));
            b.w*=dims.w; b.h*=dims.h;
        } else if (stockSlot(to.place) || to.place == P::Cell || insideBag(to.place)) {
            if (insideBag(to.place)) b=l.pocket(to.index);
            if (window) b=l.pocket(to.index-bagTrail.back().grid.index);
            b.w *= size.w;
            b.h *= size.h;
        }
        if (b.w && b.h) {
            if (to.place == P::Store) { ui.clipTop=118; ui.clipBottom=461; }
            if (over.place==P::Table) {ui.clipTop=tray.top; ui.clipBottom=tray.bottom;}
            box(ui,b,tint,.2f);
            outline(ui,b,tint,2);
            ui.clipTop=0;
            ui.clipBottom=720;
        }
        float w = size.w*l.cell, h=size.h*48;
        ui.icon(inv.held,mx-(.5f+inv.grabX)*l.cell+3,my-(.5f+inv.grabY)*48+3,w-6,h-6,inv.rotated,.9f,itemKit(inv.source));
        if ((fitting || deposit) && !splitting) {
            string action=fit ? (fitting ? "FIT TO  " : "PACK IN  ")+uppercase(items[itemAt(hovered)].name)
                              : reason==Problem::SocketFull ? "SOCKET OCCUPIED" :
                                reason==Problem::Overweight ? "TOO HEAVY" : fitting ? "INCOMPATIBLE" : "NO ROOM";
            const float width=ui.measure(action,13)+22;
            const float x=clamp(mx-width*.5f,4.f,ui.w-width-4);
            const float y=my<74 ? my+43.f : my-66.f;
            box(ui,{x,y,width,28},ink,.97f);
            ui.rect(x,y,3,28,tint);
            ui.text(x+10,y+6,action,13,tint);
        } else if (movingStack && to.place!=P::Quick) {
            string text=inv.quantity ? "SPLIT  " : loading ? "LOAD  " : merging ? "MERGE  " : "MOVE  ";
            text+=to_string(moving)+" / "+to_string(sourceCount);
            string note=inv.quantity ? "WHEEL  +/-" : "CTRL  SPLIT";
            if (splitting) {
                text="SPLIT STACK";
                note="DROP TO SET";
            }
            bool help=sourceCount>1;
            if (!fit && hovered!=inv.source && (merging || loading)) {
                note=(loading ? "LOAD LIMIT" : slotUnits(hovered)==maxStack(inv.held) ? "STACK FULL" : "NO ROOM");
                help=true;
            }
            float bw=std::max(126.f,ui.measure(text,13)+22);
            float bx=mx+bw+38<ui.w ? mx+33.f : mx-33.f-bw;
            float by=clamp(my-20.f,2.f,668.f);
            box(ui,{bx,by,bw,help?47.f:28.f},ink,.97f);
            ui.rect(bx,by,3,help?47.f:28.f,tint);
            ui.text(bx+10,by+6,text,13,tint);
            if (help) ui.text(bx+10,by+26,note,12,pale);
        }
    }
    if(inspectFit) {
        // The loadout is the place to check worn equipment. Leave the
        // equipment column visible so its slots line up with the model.
        const float left=l.mid,top=83,w=std::min(695.f,l.end-left),half=(w-3)*.5f;
        ui.rect(left-5,top-5,w+10,519,ink);
        const auto turn=(mx-x-26.f)*.021f;
        for(int i=0;i<2;++i) {
            const float at=left+i*(half+3);
            ui.rect(at,top,half,508,plate);
            for(int j=-4;j<5;++j)ui.rect(at,top+266+j*49,half,1,steel,.25f);
            ui.text(at+13,top+11,i?"BACK":"FRONT",14,mint);
            characterPreview(at,top+31,half,474,true,turn+(i?pi:0.f));
        }
    }
    if (inv.panel!=ItemPanel::Closed) drawPopup(*this);
    if (inv.split.limit) drawSplit(*this);
    if (scrap(inv.reading)) {
        const float side=std::min(554.f,ui.w-70.f), left=(ui.w-side)*.5f, top=(720-side)*.5f;
        ui.rect(0,0,ui.w,720,ink,.89f);
        ui.rect(left-2,top-2,side+4,side+4,ink);
        ui.text(left,top-31,uppercase(items[inv.reading].name),16,white);
        ui.text(left+side,top-31,"ESC   /   FOLD",14,mint,1);
        if(!ui.plate(inv.reading-RelaySlip,folio::paper,left,top,side,side))
            ui.text(ui.w*.5f,344,"Print unavailable",16,orange,.5f);
    }
    // Keep this frame's grid and selection together until drawing is complete.
    if (inspectNext>=0 && dispatch({Op::Inspect,inspectNext})) {
        inv={};
        scroll=0;
        chime();
    }
}
} // namespace dc
