#include "app.hpp"
#include "relay.hpp"
#include <cstdio>

namespace dc {
using std::to_string;
namespace {
void fitText(Ui &ui,float x,float y,const string &s,float size,float width,Color c=white) {
    ui.text(x,y,s,std::min(size,width/std::max(.01f,ui.measure(s,1))),c);
}
float wrapped(Ui &ui,float x,float y,const string &s,float size,float width,Color c=white) {
    string row;
    for(size_t i=0;i<s.size();) {
        size_t end = std::min(s.size(),s.find(' ',i));
        string word=s.substr(i,end-i);
        if(!row.empty() && ui.measure(row+" "+word,size)>width) {
            ui.text(x,y,row,size,c);
            y+=size+5;
            row.clear();
        }
        row+=(row.empty()?"":" ")+word;
        i=end+1;
    }
    ui.text(x,y,row,size,c);
    return y+size+5;
}
}
// Each contact has a memory to offer. Keep a line for a full raid so
// switching contracts and returning to this screen can't shuffle it away.
void App::trade() {
    const char *departments[]={"MARA    /    SUPPLIES","VALE    /    EQUIPMENT","ION    /    MODULES + AMMO"};
    float left=52, right=ui.w-52, step=(right-left+8)/3;
    for(int i=0;i<3;i++) {
        if(button(left+i*step,87,step-8,departments[i],vendor==i,39)) {
            vendor=i;
            contract=recommended(i);
            chime();
        }
    }
    float w=std::min(380.f,ui.w*.302f), sx=left+w+25, span=(right-sx+8)*.5f;
    ui.rect(left,141,w,472,ink,.91f);
    ui.portrait(vendor,left,141,140,140);
    float bio=left+155;
    const char *title[]={"Field medic","Salvage mechanic","Radio dealer"};
    ui.text(bio,157,traders[vendor],27);
    fitText(ui,bio,192,title[vendor],15,w-167,mint);
    if(button(bio,227,w-170,"VIEW PROFILE",false,36)) {
        archiveId=vendor;
        archiveView=0;
        show(Archive);
        return;
    }
    float p=left+14, inner=w-28;
    int n=0;
    for(int j=0;j<jobCount;j++) if(jobs[j].vendor==vendor) n++;
    float width=(inner+6)/n;
    int slot=0;
    for(int j=0;j<jobCount;j++) if(jobs[j].vendor==vendor) {
        float dx=p+slot++*width;
        if(button(dx,293,width-6,jobs[j].name,false,32)) contract=j;
        if(j==contract) ui.rect(dx,323,width-6,2,orange);
        if(user().secured&(1<<j)) ui.rect(dx+5,299,5,5,mint);
    }
    if(contract < 0 || contract>=jobCount || jobs[contract].vendor!=vendor) contract=recommended(vendor);
    int mask=1<<contract;
    const auto &job=jobs[contract];
    auto &d = districts[job.district];
    bool accepted=user().accepted&mask, ready=user().secured&mask, done=user().done&mask;
    ui.text(p,343,done?"DELIVERED":ready?"READY TO HAND IN":accepted?"ACTIVE CONTRACT":"NEW CONTRACT",14,
            ready || done ? mint : orange);
    ui.text(left+w-14,343,to_string(job.reward)+" CR",15,mint,1);
    wrapped(ui,p,371,job.brief,15,inner);
    ui.rect(p,435,inner,1,gray,.32f);
    ui.icon(job.item,p,445,51,52);
    string loc=string(d.name)+"   /   "+d.rooms[job.building].name;
    fitText(ui,p+65,449,loc,14,inner-65,mint);
    string objective=string(d.sites[job.site].name)+"   /   "+items[job.item].name;
    fitText(ui,p+65,474,objective,15,inner-65);
    if (accepted && online && !done && !ready && game.bits.district!=job.district)
        wrapped(ui,p,509,"Connect to a host running this district.",14,inner,gray);
    else if(ready && !done)
        wrapped(ui,p,509,"Held for delivery. Hand it over for payment.",14,inner,gray);
    else {
        struct Aside {const char *a,*b;};
        constexpr Aside memories[][3]={
            {{"He'd chalk seven dots on the boxes.","Same little circle on the studio floor."},
             {"I heard him sobbing on the line.","I could hear him breathe behind me."},
             {"He'd get wax all over his boots.","Never did find out where he prayed."}},
            {{"Spindle's lift bell went in '89.","We'd wait for the little green glass."},
             {"That crane still takes a load.","I oiled the jaws last winter."},
             {"I've seen those holes in the reel.","Two switch boxes, same pattern."}},
            {{"I rang the booth on my way home.","The damn thing rang back at work."},
             {"Two rings for a local call.","Three meant somebody patched you in."},
             {"The night shift used to call ahead.","No sense waiting in the rain."}},
            {{"Seven stubs in the chapel wax.","I scraped that floor myself."},
             {"The ferryman kept a red spool.","He wouldn't let it on the boat."},
             {"I saw my brother's mark in the reeds.","Seven dots on a switch box."}},
            {{"That bell at Drain Works is dead.","Green glass still lights, some nights."},
             {"Three rings. Then the line goes dead.","A minute later the mill starts up."},
             {"A woman called from the mill.","She could hear the ferry phone."}}
        };
        static_assert(std::size(memories)==jobCount);
        const auto &line=memories[contract][user().runs%3];
        ui.rect(p,508,2,34,mint,.56f);
        fitText(ui,p+11,506,line.a,14,inner-14,white);
        fitText(ui,p+11,525,line.b,14,inner-14,gray);
    }
    float actionWidth=inner;
    if(accepted && !ready && !done) {
        const Item note=enclosure[contract];
        const float box=std::min(144.f,inner*.47f);
        actionWidth=inner-box-6;
        const float rightSide=p+actionWidth+6;
        if(user().canIssue(note)) {
            if(button(rightSide,561,box,"GET COPY",false,40))command(Action::Issue,note);
        } else {
            ui.rect(rightSide,561,box,40,ink,.73f);
            ui.icon(note,rightSide+2,563,34,35);
            fitText(ui,rightSide+40,573,items[note].name,13,box-43,mint);
        }
    }
    if(button(p,561,actionWidth,done?"READ RELAY LOG":ready?"HAND IN    /    "+to_string(job.reward)+" CR":
             accepted?"DEPLOYMENT":"ACCEPT CONTRACT",!done,40)) {
        if(done) { leaf=relay::openLeaves+contract; show(Relay); }
        else if(ready) command(Action::Deliver,contract,vendor);
        else if(accepted) {
            if(!online) chooseDistrict(job.district);
            show(Briefing);
        } else command(Action::Accept,contract,vendor);
    }
    auto department=[](int i) {
        return i==EchoLure ? 2 : i==TanglePad || i==FogCapsule ? 1 : usable(i) ? 0 : isGear(i) ? 1 : 2;
    };
    int hover=-1;
    n=0;
    for(int i=0;i<Count;i++) n+=sold(i) && department(i)==vendor;
    const float pitch=std::min(68.f,408.f/((n+1)/2)),height=pitch-5,cy=height*.5f;
    n=0;
    for(int i=0;i<Count;i++) {
        if(!sold(i) || department(i)!=vendor) continue;
        float x=sx+(n%2)*span,y=141+(n/2)*pitch,cellW=span-8;
        n++;
        bool over=mx>=x && mx<x+cellW && my>=y && my<y+height;
        if(over) hover=i;
        ui.rect(x,y,cellW,height,over?Color{.115f,.193f,.204f}:Color{.056f,.093f,.12f},.95f);
        float iconSize=std::min(50.f,height-6);
        ui.icon(Item(i),x+32-iconSize*.5f,y+cy-iconSize*.5f,iconSize,iconSize);
        fitText(ui,x+63,y+cy-19,items[i].name,16,cellW-159);
        string lot=isAmmo(i) ? "x"+to_string(stockLot(i))+"    /    " : "";
        fitText(ui,x+63,y+cy+3,lot+"Stash   "+to_string(user().stash[i]),13,cellW-159,isAmmo(i)?mint:gray);
        const int price=game.lotPrice(i);
        if(button(x+cellW-91,y+cy-18,83,to_string(price)+" CR",false,36)) command(Action::Buy,i);
        if(user().cash<price) ui.rect(x+cellW-91,y+cy+18,83,1,orange);
    }
    ui.rect(sx,554,right-sx,59,ink,.84f);
    if(hover>=0) {
        ui.text(sx+14,564,items[hover].name,15,mint);
        ui.text(sx+14,586,items[hover].desc,14);
        ui.text(right-14,574,user().cash>=game.lotPrice(hover)?"CLICK PRICE TO BUY":"INSUFFICIENT CREDIT",13,
            user().cash>=game.lotPrice(hover)?mint:orange,1);
    } else {
        ui.text(sx+14,564,"TRADER STOCK",14,mint);
        fitText(ui,sx+14,586,"Select a price to buy. Sell stored items from Gear + Stash.",14,right-sx-28,gray);
    }
}

namespace {
const char *const slots[] = {"SIGHT", "CORE", "WAVE", "CHIP", "LIGHT"};

const char *conflict(const Kit &trial) {
    if (trial.frame == None)
        return "Equip a frame in Gear + Stash.";
    if (trial.frame == Kite)
        return "The Kite accepts a torch only.";
    if (trial.frame == Vesper && trial.has(Oracle))
        return "Oracle requires a Lumen frame.";
    if (trial.has(Echo) && !trial.has(Flux))
        return "Echo needs the Flux core.";
    if (trial.has(Hush) && trial.has(Flux))
        return "Hush and Flux cannot be fitted together.";
    if (trial.has(Glass) && trial.parts[0] == None)
        return "Glass needs a fitted optic.";
    return explain(Problem::Incompatible);
}

void benchStats(Ui &ui, float left, float w, const Kit &arm, const Kit &trial) {
    auto metric = [&](int col,const char *label,const char *fmt,double before,double after,bool lower=false) {
        char a[24], b[24];
        std::snprintf(a,sizeof(a),fmt,before);
        std::snprintf(b,sizeof(b),fmt,after);
        float x=left+(col%4)*w/4,y=358+(col/4)*46;
        ui.rect(x,y,w/4-2,44,ink,.92f);
        fitText(ui,x+10,y+5,label,12,w/4-16,gray);
        const bool changed=string(a)!=b;
        string value=changed ? string(a)+"  >  "+b : string(a);
        fitText(ui,x+10,y+21,value,16,w/4-16,
                !changed ? white : (after>before)!=lower ? mint : gold);
    };
    auto a=arm.pulse(),b=trial.pulse();
    metric(0,"POWER","%.0f",a.power,b.power);
    metric(1,"CAPACITY","%.0f",arm.capacity(),trial.capacity());
    metric(2,"PULSES / S","%.1f",1./arm.cooldown(),1./trial.cooldown());
    metric(3,"MAX ZOOM","%.0fx",std::max(1.f,arm.zoom()),std::max(1.f,trial.zoom()));
    metric(4,"90% RANGE","%.0f m",a.range,b.range);
    metric(5,"POWER / 100 m","%.1f",a.power*a.retained(100),b.power*b.retained(100));
    metric(6,"DROP / 50 m","%.0f cm",a.drop(50)*100,b.drop(50)*100,true);
    metric(7,"DROP / 100 m","%.0f cm",a.drop(100)*100,b.drop(100)*100,true);
}
} // namespace

void App::bench() {
    auto &u = user();
    auto &g = u.gear;
    float left = 52, right = ui.w - 52, rx = ui.w * .56f, edge = rx - 16;
    float w = edge - left, step = (w + 6) / 3;
    for (int i = 0; i < 3; i++) {
        Item k = g.wear(i);
        float x = left + i * step;
        string name = to_string(i + 1) + "    " + (k == None ? "EMPTY" : items[k].name);
        if (k == None) {
            ui.rect(x, 87, step - 6, 39, ink, .7f);
            ui.text(x + (step - 6) / 2, 99, name, 14, gray, .5f);
        } else if (button(x, 87, step - 6, name, g.active == i, 39)) {
            command(Action::Select, i);
            benchSlot = -1;
        }
    }
    auto &arm = g.arms[g.active];
    if (benchSlot >= partCount || (benchSlot >= 0 && arm.parts[benchSlot] == None))
        benchSlot = -1;
    int selected = benchSlot;
    if (!benchDrag && mx >= left && mx < edge && my >= 453 && my < 453 + 34 * partCount) {
        int slot = (my - 453) / 34;
        if (arm.parts[slot] != None && click && mx < edge - 96) {
            benchSlot = benchSlot == slot ? -1 : slot;
            click = false;
        }
        selected = slot;
    }

    // The visual comparison is always a copy. A real fit goes through the
    // usual inventory transaction, including swap space and load checks.
    Kit display = arm;
    string hint =
        arm.frame == None ? conflict(arm) : "Hover to preview. Select a fitted slot to highlight it.";
    Color hintColor = gray;
    ui.rect(rx, 87, right - rx, 39, ink, .93f);
    ui.text(rx + 12, 97, "MODULES", 17, mint);
    ui.text(right - 110, 100, "STASH", 12, gray, 1);
    bool inList = !benchDrag && mx >= rx && mx < right;
    int row = 0;
    for (int i = 0; i < Count; i++) {
        if (!isModule(i) || items[i].slot < 0)
            continue;
        Item k = Item(i);
        int slot = items[i].slot;
        float y = 129 + row++ * 42;
        bool over = inList && my >= y && my < y + 40;
        bool fitted = arm.parts[slot] == k, swap = arm.parts[slot] != None;
        Kit trial = arm;
        trial.parts[slot] = k;
        bool compatible = trial.valid(), stocked = u.stash[k] > 0;
        bool enabled = compatible && stocked && !fitted;
        Slot from{Place::Store, i}, to{Place::Wear, g.active};
        if (enabled && over) {
            auto problem = game.problem;
            enabled = game.transfer(id, {Action::Move, i, -1, from, to}, true);
            if (!enabled) {
                hint = explain(game.problem);
                hintColor = gold;
            }
            game.problem = problem;
        }
        if (over) {
            selected = slot;
            if (!compatible) {
                hint = conflict(trial);
                hintColor = gold;
                selected = -1;
            } else {
                display = trial;
                if (fitted)
                    hint = "Already fitted. Select REMOVE to return it to the stash.";
                else if (!stocked)
                    hint = "Preview only. Find this module in a raid or visit Ion.";
                else if (enabled)
                    hint = swap ? "Swap returns the fitted module to the stash."
                                : "Preview only. Choose FIT to install this module.";
            }
        }
        ui.rect(rx, y, right - rx, 40, over ? steel : ink, over ? .83f : .76f);
        if (over || (!inList && selected == slot))
            ui.rect(rx, y, 3, 40, compatible ? mint : gold);
        ui.icon(k, rx + 9, y + 4, 42, 32, false, fitted || stocked || over ? 1 : .6f);
        float space = right - rx - 220;
        fitText(ui, rx + 60, y + 4, items[i].name, 15, space,
                fitted            ? mint
                : stocked || over ? white
                                  : gray);
        fitText(ui, rx + 60, y + 22, items[i].desc, 12, space + 6, gray);
        ui.text(right - 124, y + 12, to_string(u.stash[k]), 14, stocked ? white : gray, .5f);
        if (enabled) {
            if (button(right - 94, y + 4, 89, swap ? "SWAP" : "FIT", over, 32) && moveItem(k, from, to))
                benchSlot = slot;
        } else {
            ui.text(right - 49, y + 13,
                    fitted                   ? "FITTED"
                    : !compatible || stocked ? "LOCKED"
                                             : "PREVIEW",
                    12, fitted ? mint : gray, .5f);
        }
    }

    ui.rect(left, 134, w, 172, ink, .92f);
    if (arm.frame == None) {
        ui.text(left + w / 2, 220, "NO FRAME EQUIPPED", 20, gray, .5f);
        ui.text(left + w / 2, 253, "Equip one in Gear + Stash.", 15, white, .5f);
    } else {
        for (float x = left + w / 2; x < edge; x += 32) {
            ui.rect(x, 134, 1, 172, steel, .23f);
            if (x > left + w / 2)
                ui.rect(left + edge - x, 134, 1, 172, steel, .23f);
        }
        for (int i = -2; i <= 2; i++)
            ui.rect(left, 220 + i * 32, w, 1, steel, .23f);
        for (float x : {left, edge - 1})
            for (float y : {134.f, 305.f}) {
                ui.rect(x == left ? x : x - 13, y, 14, 1, mint, .74f);
                ui.rect(x, y == 134 ? y : y - 13, 1, 14, mint, .74f);
            }
        // Compare even an undiscovered payload. Only a real stack can load.
        for (int n=0;n<2;n++) {
            const Item fuel=n ? rareAmmo(arm.frame) : ammoFor(arm.frame);
            const float span=(w-6)*.5f,x=left+n*(span+6);
            bool loaded=fuel==arm.ammo();
            bool hover=!benchDrag && mx>=x && mx<x+span && my>=310 && my<354;
            bool enabled=u.stash[fuel] && (!loaded || arm.charge<arm.capacity());
            if (hover) {
                display.choose(fuel);
                hint=!enabled ? (loaded && arm.charge==arm.capacity() ? "Fully charged." :
                       "Preview only. Recover a stack in a raid or visit the exchange.") :
                     loaded ? "Click to top up from your stash." :
                       "Click to switch. Unused charges return to your stash.";
                if (enabled && click) {
                    moveItem(fuel,{Place::Store,fuel},{Place::Wear,g.active});
                    click=false;
                }
            }
            ui.rect(x,310,span,44,hover?steel:ink,.9f);
            if (loaded) ui.rect(x,310,3,44,mint);
            ui.icon(fuel,x+8,314,39,36);
            fitText(ui,x+52,315,items[fuel].name,15,span-57,loaded?mint:white);
            string stock="Stash  "+to_string(u.stash[fuel]);
            if (loaded) stock="Loaded  "+to_string(arm.charge)+"    /    "+stock;
            fitText(ui,x+52,335,stock,12,span-57,gray);
        }
        bool preview = display.parts != arm.parts || display.payload != arm.payload;
        ui.text(left + 13, 146, preview ? "PREVIEW" : "FITTED", 13, preview ? gold : gray);
        if (selected >= 0 && display.parts[selected] != None)
            ui.text(left + 13, 164, items[display.parts[selected]].name, 15, mint);
        ui.text(edge - 13, 271, "A / D", 13, mint, 1);
        ui.text(edge - 13, 287, "DRAG TO TURN", 12, gray, 1);
        if (scene.program && ui.program && scene.displayWidth > 0 && scene.displayHeight > 0) {
            ui.flush();
            scene.devicePreview(display, benchYaw, left, 134, w, 172, selected);
        } else {
            ui.icon(arm.frame, left + 80, 152, w - 160, 135,false,1,display);
        }
        benchStats(ui, left, w, arm, display);
        for (int i = 0; i < partCount; i++) {
            float y = 453 + i * 34;
            Item k = arm.parts[i];
            bool active = selected == i;
            ui.rect(left, y, w, 32, active ? steel : ink, .81f);
            if (active)
                ui.rect(left, y, 3, 32, mint);
            ui.text(left + 12, y + 9, slots[i], 13, active ? mint : gray);
            Item shown = display.parts[i];
            if (shown != None)
                ui.icon(shown, left + 75, y + 2, 40, 28);
            string label = k == None ? "Empty" : items[k].name;
            if (shown != k)
                label += string("   >   ") + items[shown].name;
            fitText(ui, left + 126, y + 8, label, 15, w - 230,
                    shown != k  ? mint
                    : k == None ? gray
                                : white);
            if (k == None)
                continue;
            Kit without = arm;
            without.parts[i] = None;
            if (!without.valid()) {
                ui.text(edge - 49, y + 9, "LOCKED", 12, gray, .5f);
                if (mx >= left && mx < edge && my >= y && my < y + 32) {
                    hint = conflict(without);
                    hintColor = gold;
                }
            } else if (button(edge - 94, y + 1, 89, "REMOVE", false, 30) &&
                       moveItem(k, {Place::Mount, mount(g.active, i)}, {Place::Store})) {
                benchSlot = -1;
            }
        }
    }

    ui.rect(rx, 510, right - rx, 36, ink, .93f);
    fitText(ui, rx + 12, 521, hint, 14, right - rx - 24, hintColor);
    ui.text(rx, 554, "TRAINING", 15, mint);
    const char *skills[] = {"Endurance", "Speed", "Jump", "Search"};
    for (int i = 0; i < 4; i++) {
        float x = rx + i * (right - rx) / 4;
        ui.text(x, 577, skills[i], 14, gray);
        char stat[24];
        if (i==3) {
            std::snprintf(stat,sizeof(stat),"%.2fs",searchTicks(u.xp[3])/60.);
            const float w=(right-rx)*.21f;
            ui.rect(x,619,w,3,gray,.25f);
            ui.rect(x,619,w*(u.xp[3]/searchMastery),3,mint);
        } else std::snprintf(stat, sizeof(stat), "+%.1f%%",
                      double(u.xp[i] / (i == 0   ? 50.f
                                        : i == 1 ? 240.f
                                                 : 11.1111f)));
        ui.text(x, 597, stat, 15);
    }
}
} // namespace dc
