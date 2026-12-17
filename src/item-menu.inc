// Every row acts on the same concrete square or stored copy as a drag.
// A host update, container change or renumbering cancels the entire menu.
void App::showItem(Slot source,Item k,ItemPanel panel) {
    inv={};
    inv.chosen=source;
    inv.selected=k;
    inv.panel=panel;
    inv.panelX=mx;
    inv.panelY=my;
    inv.panelSite=alive ? pack().opened : -1;
    inv.panelUnits=slotUnits(source);
    if (stockSlot(source.place) && !isStackable(k))
        inv.copyAnchor=stock(source.place)->anchor(k,source.bag);
    click=false;
    chime();
}
namespace {
enum class Choice { Take, Store, Transfer, Open, Details, Read, Equip, Load, Fit, Select,
                    Use, Rotate, Drop, Sell, Close };
struct Option {
    Choice action;
    string text;
    const char *key;
};
struct Options {
    array<Option,12> entries{};
    int count=0;
    Bounds panel{};
    bool details=false;
    void add(Choice c,string label,const char *key="") {
        entries[count++]={c,std::move(label),key};
    }
    Bounds row(int i) const {
        return {panel.x+(details ? panel.w-222 : 5),panel.y+49+32.f*i,details ? 213.f : panel.w-10,31};
    }
    int hit(int x,int y) const {
        for (int i=0;i<count;i++) if (row(i).hit(x,y)) return i;
        return -1;
    }
};
int armourLoss(App &app,Slot s) {
    const Item k=app.itemAt(s);
    if (!isArmour(k)) return 0;
    if (s.place==P::Wear) return app.equipment().wornLoss[s.index-Head];
    if (s.place==P::Cell) return app.equipment().loss[s.index];
    if (stockSlot(s.place)) return app.pockets(s.place)->lossAt(Pockets::storeKey(k,s.bag));
    if (auto grid=app.pocket(s)) return grid->loss[s.index];
    return 0;
}
bool currentItem(App &app) {
    const auto &v=app.inv;
    return v.selected!=None && v.panelSite==(app.alive ? app.pack().opened : -1) &&
           !copyChanged(v,app.stock(v.chosen.place)) && app.itemAt(v.chosen)==v.selected &&
           app.slotUnits(v.chosen)==v.panelUnits;
}
Options choices(App &app) {
    Options list;
    auto &v=app.inv;
    auto &g=app.equipment();
    const auto s=v.chosen;
    const auto k=v.selected;
    const bool ext=externalSlot(s.place);
    const bool nested=insideBag(s.place);
    const bool worn=s.place==P::Wear;
    list.details=v.panel==ItemPanel::Details;
    bool direct=app.bagTrail.empty() || !app.prioritizeBag;
    if (ext) list.add(Choice::Take,"Take",direct && (app.alive || !nested) ? "CTRL" : "");
    if ((!ext || tableSlot(s.place) || (nested && !app.alive)) && app.store())
        list.add(Choice::Store,app.alive ? "Store" : "Send to stash",direct ? "CTRL" : "");
    if (holdsItems(k)) list.add(Choice::Open,"Open","2x LMB");
    if (scrap(k)) list.add(Choice::Read,"Unfold","2x LMB");
    if (!list.details) list.add(Choice::Details,"Inspect","MMB");
    if (isGear(k) && !worn) list.add(Choice::Equip,"Equip","ALT");
    if (isModule(k) && s.place!=P::Mount) list.add(Choice::Fit,"Fit","ALT");
    if (isAmmo(k) && !app.alive && std::any_of(g.arms.begin(),g.arms.end(),
        [k](const Kit &arm){return compatibleCharge(arm.frame,k) &&
                                  (!arm.accepts(k) || arm.charge<arm.capacity());}))
        list.add(Choice::Load,"Load","ALT");
    if (worn && s.index<Head && g.active!=s.index) list.add(Choice::Select,"Draw");
    if (app.alive && usable(k) && s.place==P::Cell) list.add(Choice::Use,"Use");
    if (!direct && s!=app.bagTrail.back().host) {
        const auto target=app.bagTrail.back().grid;
        bool inside=target.place==P::Cell ?
            s.place==P::Cell && s.index>=target.index && s.index<target.index+cargoSize(app.bagTrail.back().type) :
            target.place==s.place && target.bag==s.bag;
        if (!inside) list.add(Choice::Transfer,"Move to "+string(items[app.bagTrail.back().type].name),"CTRL");
    }
    auto size=footprint(k);
    if (size.w!=size.h && !worn && s.place!=P::Mount) list.add(Choice::Rotate,"Rotate","R");
    if (app.alive && !ext) list.add(Choice::Drop,"Discard","DEL");
    if (!app.alive && s.place==P::Store && items[k].value) {
        const auto *contents=holdsItems(k) ? app.user().stored.get(Pockets::storeKey(k,s.bag)) : nullptr;
        if (!contents || !contents->used())
            list.add(Choice::Sell,"Sell for "+to_string(app.game.resale(k,armourLoss(app,s),v.panelUnits,app.itemKit(s)))+" CR");
    }
    if (list.details) list.add(Choice::Close,"Close","ESC");
    const float w=list.details ? 649.f : 222.f;
    const float h=std::max(list.details ? 345.f : 0.f,55.f+32*list.count);
    list.panel=list.details ? Bounds{std::floor((app.ui.w-w)*.5f),std::floor((720-h)*.5f),w,h} :
        Bounds{clamp(float(v.panelX)-5,7.f,std::max(7.f,app.ui.w-w-7)),clamp(float(v.panelY)-10,7.f,713-h),w,h};
    return list;
}
void actOnItem(App &app,Choice action) {
    auto s=app.inv.chosen;
    Item k=app.inv.selected;
    app.inv={};
    switch(action) {
    case Choice::Take: app.moveItem(k,s,{P::Auto});break;
    case Choice::Store: app.moveItem(k,s,{P::Store});break;
    case Choice::Transfer: app.quickMove(k,s,false);break;
    case Choice::Open: app.openBag(s);break;
    case Choice::Details: app.showItem(s,k,ItemPanel::Details);break;
    case Choice::Read:
        app.inv.reading=k;
        app.inv.paperSlot=s;
        app.inv.paperSite=app.alive ? app.pack().opened : -1;
        app.chime();
        break;
    case Choice::Select: app.command(Op::Select,s.index);break;
    case Choice::Fit: case Choice::Equip: case Choice::Load: app.quickMove(k,s,true);break;
    case Choice::Use: app.dispatch({Op::Use,k,0,s});break;
    case Choice::Rotate: {
        auto dest=s;
        if (stockSlot(s.place)) dest={s.place,app.stock(s.place)->anchor(k,s.bag)};
        app.moveItem(k,s,dest,!app.rotated(s));
        break;
    }
    case Choice::Drop: app.moveItem(k,s,{P::Ground});break;
    case Choice::Sell:
        app.dispatch({Op::Sell,k,0,s,{},0,uint8_t(isStackable(k)?app.slotUnits(s):0)});
        break;
    case Choice::Close:break;
    }
}
void drawPopup(App &app) {
    if (!currentItem(app)) {app.inv={}; return;}
    auto &ui=app.ui;
    const auto &v=app.inv;
    const auto list=choices(app);
    const auto p=list.panel;
    const auto s=v.chosen;
    const auto k=v.selected;
    const auto &item=items[k];
    const auto accent=itemColour(k);
    const auto kit=app.itemKit(s);
    if(list.details)ui.rect(0,0,ui.w,720,ink,.77f);
    ui.rect(p.x+5,p.y+6,p.w,p.h,{0,0,0},.55f);
    box(ui,p,ink);
    outline(ui,p,edge);
    ui.rect(p.x,p.y,p.w,3,accent);
    ui.rect(p.x+1,p.y+3,p.w-2,40,plate);
    ui.icon(k,p.x+6,p.y+6,36,34,false,1,kit);
    caption(ui,p.x+51,p.y+14,uppercase(item.name),p.w-63,16,white);
    if (list.details) {
        const float x=p.x+16;
        ui.rect(x,p.y+55,379,149,accent,.068f);
        ui.icon(k,x+4,p.y+58,371,143,false,1,kit);
        ui.rect(p.x+411,p.y+50,1,p.h-61,edge);
        caption(ui,x,p.y+216,groupName[itemGroup(k)],189,14,accent);
        auto size=footprint(k,app.rotated(s));
        float kg=holdsItems(k) ? app.bagWeight(s) : item.kg*v.panelUnits+kit.extraWeight();
        caption(ui,x+379,p.y+216,to_string(size.w)+" x "+to_string(size.h)+"    /    "+decimal(kg)+" KG",179,14,white,1);
        caption(ui,x,p.y+242,item.desc,379,15,white);
        string stats,second;
        if (kit.frame!=None) {
            auto pulse=kit.pulse();
            stats=to_string(kit.charge)+" / "+to_string(kit.capacity())+"   "+uppercase(items[kit.ammo()].name);
            second=to_string(int(pulse.range))+" M     /     "+decimal(pulse.arc)+" M DROP     /     "+to_string(kit.fitted())+" MODS";
        } else if (holdsItems(k)) {
            int occupied=0;
            auto grid=app.bagGrid(s);
            if (auto pack=app.pocket(grid)) occupied=pack->used();
            else if (s.place==P::Wear) {
                for (int i=grid.index;i<grid.index+cargoSize(k);i++) {
                    const auto &g=app.equipment();
                    if(g.cells[i]!=None)occupied+=footprint(g.cells[i],g.turned(i)).area();
                }
            }
            stats=to_string(occupied)+" / "+to_string(cargoSize(k))+" SLOTS USED";
            second="Double-click to open the "+string(k==Webbing ? "rig" : "bag")+".";
        } else if (isArmour(k)) {
            const int wear=armourLoss(app,s);
            bool lined=s.place==P::Wear && app.equipment().armourMod==Liner;
            stats=to_string(100-wear)+"% CONDITION";
            second=to_string(protection(k,wear,lined,Impact::Militia))+"% PROTECTION AGAINST WATCH ROUNDS";
        } else if (isStackable(k)) {
            stats=to_string(v.panelUnits)+" / "+to_string(maxStack(k))+" PER STACK";
            second="Ctrl-drag to split a stack.";
        }
        caption(ui,x,p.y+274,stats,379,16,mint);
        caption(ui,x,p.y+302,second,379,14,gray);
    }
    for (int i=0;i<list.count;i++) {
        auto b=list.row(i);
        const auto &op=list.entries[i];
        bool on=i==v.row;
        Color hue=op.action==Choice::Drop || op.action==Choice::Sell ? orange : on ? mint : white;
        box(ui,b,on ? selected : plate,on ? 1 : .69f);
        if(on)ui.rect(b.x,b.y,2,b.h,hue);
        caption(ui,b.x+11,b.y+7,op.text,*op.key ? b.w-83 : b.w-18,15,hue);
        caption(ui,b.x+b.w-10,b.y+8,op.key,63,12,on ? hue : gray,1);
    }
}
} // namespace
static bool popupEvent(App &app,const SDL_Event &e) {
    auto &v=app.inv;
    app.click=false;
    if(!currentItem(app)) {v={};app.notify("Item moved");return true;}
    const auto list=choices(app);
    const int row=list.hit(app.mx,app.my);
    if (e.type==SDL_EVENT_MOUSE_MOTION) v.row=row;
    if (e.type==SDL_EVENT_MOUSE_BUTTON_DOWN) {
        if (e.button.button==SDL_BUTTON_LEFT && row>=0)
            actOnItem(app,list.entries[row].action);
        else if (!list.panel.hit(app.mx,app.my) || e.button.button==SDL_BUTTON_RIGHT)
            v={};
    } else if (e.type==SDL_EVENT_KEY_DOWN) {
        const auto key=e.key.scancode;
        if (key==SDL_SCANCODE_ESCAPE || key==SDL_SCANCODE_TAB) v={};
        else if (key==SDL_SCANCODE_DOWN) v.row=(v.row+1)%list.count;
        else if (key==SDL_SCANCODE_UP) v.row=v.row<=0 ? list.count-1 : v.row-1;
        else if (!e.key.repeat && key==SDL_SCANCODE_RETURN && v.row>=0 && v.row<list.count)
            actOnItem(app,list.entries[v.row].action);
    }
    return true;
}
