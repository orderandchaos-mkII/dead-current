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
enum class Choice { Mod, Take, Store, Transfer, Open, Details, Read, Equip, Load, Fit, Select,
                    Use, Rotate, Drop, Sell, AskMara, AskVale, AskIon, AcceptOffer, Close };
struct Option {
    Choice action;
    string text;
    const char *key;
};
struct Options {
    array<Option,12> entries{};
    int count=0;
    Bounds panel{};
    bool details=false, buyers=false, offer=false;
    void add(Choice c,string label,const char *key="") {
        entries[count++]={c,std::move(label),key};
    }
    Bounds row(int i) const {
        if (buyers) return {panel.x+16+i*192.f,panel.y+88,182,162};
        if (offer) return {panel.x+16+i*288.f,panel.y+224,278,41};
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
bool saleable(App &app,Slot s,Item k) {
    if (app.alive || s.place!=P::Store || !isItem(k) || !items[k].value) return false;
    auto *inside=holdsItems(k) ? app.user().stored.get(Pockets::storeKey(k,s.bag)) : nullptr;
    return !inside || !inside->used();
}
void requestOffer(App &app,Slot s,Item k,int buyer) {
    if (!saleable(app,s,k) || app.itemAt(s)!=k) return;
    app.showItem(s,k,ItemPanel::Offer);
    auto &v=app.inv;
    v.buyer=buyer;
    v.quoteKit=app.itemKit(s);
    v.quoteWear=armourLoss(app,s);
    v.quote=app.game.traderOffer(buyer,k,v.quoteWear,v.panelUnits,v.quoteKit);
}
bool sameOffer(App &app) {
    const auto &v=app.inv;
    const auto k=v.selected;
    if (!saleable(app,v.chosen,k)) return false;
    const Kit kit=app.itemKit(v.chosen);
    const auto &was=v.quoteKit;
    return kit.frame==was.frame && kit.charge==was.charge && kit.payload==was.payload && kit.spent==was.spent && kit.parts==was.parts &&
        v.quoteWear==armourLoss(app,v.chosen) &&
        v.quote==app.game.traderOffer(v.buyer,k,v.quoteWear,v.panelUnits,kit);
}
bool currentItem(App &app) {
    const auto &v=app.inv;
    return v.selected!=None && v.panelSite==(app.alive ? app.pack().opened : -1) &&
           !copyChanged(v,app.stock(v.chosen.place)) && app.itemAt(v.chosen)==v.selected &&
           app.slotUnits(v.chosen)==v.panelUnits && (v.panel!=ItemPanel::Buyers || saleable(app,v.chosen,v.selected)) &&
           (v.panel!=ItemPanel::Offer || sameOffer(app));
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
    if (v.panel==ItemPanel::Buyers) {
        list.buyers=true;
        list.panel={std::floor((app.ui.w-598.f)*.5f),219,598,282};
        list.add(Choice::AskMara,traders[0]);
        list.add(Choice::AskVale,traders[1]);
        list.add(Choice::AskIon,traders[2]);
        return list;
    }
    if (v.panel==ItemPanel::Offer) {
        list.offer=true;
        list.panel={std::floor((app.ui.w-598.f)*.5f),219,598,282};
        list.add(Choice::Sell,"Ask another trader");
        if (v.quote>0) list.add(Choice::AcceptOffer,"Accept offer");
        else list.add(Choice::Close,"Keep item","ESC");
        return list;
    }
    list.details=v.panel==ItemPanel::Details;
    const bool fixed=app.alive && g.lockedMount(s);
    bool direct=app.bagTrail.empty() || !app.prioritizeBag;
    if (ext) list.add(Choice::Take,"Take",direct && (app.alive || !nested) ? "CTRL" : "");
    if (!fixed && (!ext || tableSlot(s.place) || (nested && !app.alive)) && app.store())
        list.add(Choice::Store,app.alive ? "Store" : "Send to stash",direct ? "CTRL" : "");
    if (isFrame(k) && !app.alive) list.add(Choice::Mod,"Mod weapon","2x LMB");
    if (holdsItems(k)) list.add(Choice::Open,"Open","2x LMB");
    if (scrap(k)) list.add(Choice::Read,"Unfold","2x LMB");
    if (!list.details) list.add(Choice::Details,"Inspect","MMB");
    if (isGear(k) && !worn) list.add(Choice::Equip,"Equip","ALT");
    if (isModule(k) && s.place!=P::Mount && (!app.alive || !g.needsBench(k,s,{P::Equip})))
        list.add(Choice::Fit,"Fit","ALT");
    if (isAmmo(k) && !app.alive && std::any_of(g.arms.begin(),g.arms.end(),
        [k](const Kit &arm){return compatibleCharge(arm.frame,k) &&
                                  (!arm.accepts(k) || arm.reloadRoom()>0);}))
        list.add(Choice::Load,"Load","ALT");
    if (worn && s.index<Head && g.active!=s.index) list.add(Choice::Select,"Draw");
    if (app.alive && usable(k) && s.place==P::Cell &&
        (!specimen(k) || !app.pack().diet.blockedFor(doseFor(k).benefit)))
        list.add(Choice::Use,specimen(k) ? "Eat / "+to_string(app.user().tolerance.risk())+"% rejection" : "Use");
    if (!fixed && !direct && s!=app.bagTrail.back().host) {
        const auto target=app.bagTrail.back().grid;
        bool inside=target.place==P::Cell ?
            s.place==P::Cell && s.index>=target.index && s.index<target.index+cargoSize(app.bagTrail.back().type) :
            target.place==s.place && target.bag==s.bag;
        if (!inside) list.add(Choice::Transfer,"Move to "+string(items[app.bagTrail.back().type].name),"CTRL");
    }
    auto size=footprint(k);
    if (size.w!=size.h && !worn && s.place!=P::Mount) list.add(Choice::Rotate,"Rotate","R");
    if (app.alive && !ext && !fixed) list.add(Choice::Drop,"Discard","DEL");
    if (saleable(app,s,k)) list.add(Choice::Sell,"Sell to trader");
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
    const int quote=app.inv.quote, buyer=app.inv.buyer;
    app.inv={};
    switch(action) {
    case Choice::Mod: app.modWeapon(s); break;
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
    case Choice::Sell: app.showItem(s,k,ItemPanel::Buyers); break;
    case Choice::AskMara: requestOffer(app,s,k,0); break;
    case Choice::AskVale: requestOffer(app,s,k,1); break;
    case Choice::AskIon: requestOffer(app,s,k,2); break;
    case Choice::AcceptOffer:
        app.dispatch({Op::Sell,k,quote,s,{},0,uint16_t(isStackable(k)?app.slotUnits(s):0),None,uint8_t(buyer)});
        break;
    case Choice::Close:break;
    }
}
void drawPopup(App &app) {
    if (!currentItem(app)) {
        if (app.inv.panel==ItemPanel::Offer) app.notify(explain(Problem::QuoteChanged));
        app.inv={}; return;
    }
    auto &ui=app.ui;
    const auto &v=app.inv;
    const auto list=choices(app);
    const auto p=list.panel;
    const auto s=v.chosen;
    const auto k=v.selected;
    const auto &item=items[k];
    const auto accent=itemColour(k);
    const auto kit=app.itemKit(s);
    if(list.details || list.offer || list.buyers)ui.rect(0,0,ui.w,720,ink,.77f);
    ui.rect(p.x+5,p.y+6,p.w,p.h,{0,0,0},.55f);
    box(ui,p,ink);
    outline(ui,p,edge);
    ui.rect(p.x,p.y,p.w,3,accent);
    ui.rect(p.x+1,p.y+3,p.w-2,40,plate);
    ui.icon(k,p.x+6,p.y+6,36,34,false,1,kit);
    caption(ui,p.x+51,p.y+14,uppercase(item.name),p.w-63,16,white);
    if (list.buyers) {
        caption(ui,p.x+16,p.y+56,"WHO DO YOU WANT TO SELL TO?",392,16,mint);
        caption(ui,p.x+p.w-16,p.y+57,"ESC   CANCEL",150,13,gray,1);
        for(int i=0;i<list.count;i++){
            const auto b=list.row(i);
            const bool on=i==v.row;
            box(ui,b,on ? selected : plate);
            ui.portrait(i,b.x+29,b.y+4,124,124);
            if(on)outline(ui,b,mint);
            ui.text(b.x+91,b.y+133,uppercase(list.entries[i].text),17,on ? mint : white,.5f);
        }
        return;
    }
    if (list.offer) {
        const int vendor=v.buyer;
        const float x=p.x+16;
        ui.rect(x,p.y+56,280,122,accent,.07f);
        ui.icon(k,x+4,p.y+60,272,114,false,1,kit);
        ui.portrait(vendor,x+294,p.y+56,91,91);
        caption(ui,x+398,p.y+64,uppercase(traders[vendor]),168,19,white);
        caption(ui,x+398,p.y+94,"TOTAL OFFER",168,12,gray);
        caption(ui,x+398,p.y+111,v.quote ? to_string(v.quote)+" CR" : "DECLINED",168,29,v.quote ? mint : gray);
        string summary=item.name;
        if (kit.frame!=None) summary=kitLabel(kit);
        else if (isStackable(k)) summary+="   x"+to_string(v.panelUnits);
        else if (isArmour(k)) summary+="   /   "+to_string(100-v.quoteWear)+"% CONDITION";
        caption(ui,x,p.y+189,summary,279,14,white);
        if (v.quote && kit.frame!=None) {
            caption(ui,x+294,p.y+161,"Includes all fitted modules",272,14,gray);
            caption(ui,x+294,p.y+181,"and loaded ammunition.",272,14,gray);
        } else if (!v.quote)caption(ui,x+294,p.y+161,"No bid for this lot.",272,14,gray);
        caption(ui,p.x+p.w-16,p.y+14,"ESC   KEEP ITEM",158,13,gray,1);
    }
    if (list.details) {
        const float x=p.x+16;
        ui.rect(x,p.y+55,379,149,accent,.068f);
        ui.icon(k,x+4,p.y+58,371,143,false,1,kit);
        ui.rect(p.x+411,p.y+50,1,p.h-61,edge);
        caption(ui,x,p.y+216,groupName[itemGroup(k)],189,14,accent);
        auto size=footprint(k,app.rotated(s));
        float kg=holdsItems(k) ? app.bagWeight(s) : item.kg*v.panelUnits+kit.extraWeight();
        const string weight=k==Credits ? decimal(kg*1000)+" G" : decimal(kg)+" KG";
        caption(ui,x+379,p.y+216,to_string(size.w)+" x "+to_string(size.h)+"    /    "+weight,179,14,white,1);
        if(!specimen(k))caption(ui,x,p.y+242,item.desc,379,15,white);
        string stats,second;
        if (kit.frame!=None) {
            auto pulse=kit.pulse();
            stats=to_string(kit.shots())+" / "+to_string(kit.fullShots())+" SHOTS   "+uppercase(items[kit.ammo()].name);
            if(hasCoil(kit.frame)) stats+="   /   "+string(kit.winding().label)+" COIL";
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
        } else if (isModule(k)) {
            const bool fixed=requiresBench(k) || (app.alive && app.equipment().lockedMount(s));
            stats=fixed?"SAFEHOUSE WORKBENCH":"FIELD FIT";
            second=fixed?"Fit or remove at the safehouse.":"Can be fitted and removed in a raid.";
        } else if (specimen(k)) {
            const auto dose=doseFor(k);
            const auto &info=benefitInfo[int(dose.benefit)];
            stats=string(info.name)+"   /   "+to_string(dose.seconds)+"s   /   "+
                to_string(app.user().tolerance.risk())+"% REJECTION";
            second="Scent draws Horrors. A rejected part is lost.";
            if(app.alive) {
                int wait=app.pack().diet.blockedFor(dose.benefit);
                if(wait)second="Available in "+to_string((wait+59)/60)+"s";
            }
            caption(ui,x,p.y+242,info.use,379,15,white);
        } else if (isStackable(k)) {
            stats=to_string(v.panelUnits)+" / "+to_string(maxStack(k))+(k==Credits?" CR PER STACK":packAmmo(k)?" E PER PACK":" PER STACK");
            second="Ctrl-drag to split a stack.";
        }
        caption(ui,x,p.y+274,stats,379,16,mint);
        caption(ui,x,p.y+302,second,379,14,gray);
    }
    for (int i=0;i<list.count;i++) {
        auto b=list.row(i);
        const auto &op=list.entries[i];
        bool on=i==v.row;
        Color hue=op.action==Choice::AcceptOffer ? mint : (op.action==Choice::Use && specimen(k)) || op.action==Choice::Drop || op.action==Choice::Sell ? orange : on ? mint : white;
        box(ui,b,on ? selected : plate,on ? 1 : .69f);
        if(on)ui.rect(b.x,b.y,2,b.h,hue);
        caption(ui,b.x+11,b.y+(list.offer?12:7),op.text,*op.key ? b.w-83 : b.w-18,15,hue);
        caption(ui,b.x+b.w-10,b.y+(list.offer?13:8),op.key,63,12,on ? hue : gray,1);
    }
}
} // namespace
static bool popupEvent(App &app,const SDL_Event &e) {
    auto &v=app.inv;
    app.click=false;
    if(!currentItem(app)) {
        app.notify(v.panel==ItemPanel::Offer ? explain(Problem::QuoteChanged) : "Item moved");
        v={}; return true;
    }
    const auto list=choices(app);
    const int row=list.hit(app.mx,app.my);
    if (e.type==SDL_EVENT_MOUSE_MOTION) v.row=row;
    if (e.type==SDL_EVENT_MOUSE_BUTTON_DOWN) {
        if ((list.offer||list.buyers) && e.button.button==SDL_BUTTON_LEFT && e.button.clicks>1) return true;
        if (e.button.button==SDL_BUTTON_LEFT && row>=0)
            actOnItem(app,list.entries[row].action);
        else if (!list.panel.hit(app.mx,app.my) || e.button.button==SDL_BUTTON_RIGHT)
            v={};
    } else if (e.type==SDL_EVENT_KEY_DOWN) {
        const auto key=e.key.scancode;
        if (key==SDL_SCANCODE_ESCAPE || key==SDL_SCANCODE_TAB) v={};
        else if ((list.offer || list.buyers) && (key==SDL_SCANCODE_LEFT || key==SDL_SCANCODE_RIGHT))
            v.row=v.row<0 ? (key==SDL_SCANCODE_RIGHT ? 0 : list.count-1) :
                (v.row+list.count+(key==SDL_SCANCODE_RIGHT?1:-1))%list.count;
        else if (key==SDL_SCANCODE_DOWN) v.row=(v.row+1)%list.count;
        else if (key==SDL_SCANCODE_UP) v.row=v.row<=0 ? list.count-1 : v.row-1;
        else if (!e.key.repeat && key==SDL_SCANCODE_RETURN && v.row>=0 && v.row<list.count)
            actOnItem(app,list.entries[v.row].action);
    }
    return true;
}
