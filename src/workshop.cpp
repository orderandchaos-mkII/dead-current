#include "app.hpp"
#include "device-inspection.hpp"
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
            scroll=0;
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
    string loc=string(d.name)+"   /   "+d.rooms[job.building].name+(d.sites[job.site].level?" upstairs":"");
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
            {{"The union hall is in the north-west.","Start at the estate, block A01."},
             {"They held meetings on the ground floor.","The chair kept a travel case there."},
             {"Keep the recording in your pack.","Bring it back through extraction."}},
            {{"Outpatients is north of the station.","Take the stairs to the blood bank."},
             {"The staff split the samples up.","You want the eastern first aid kit."},
             {"One of the teeth had a filling.","I want to know who put it there."}},
            {{"Start at the north-west timber yard.","Find Dispatch Scales, building A01."},
             {"The survey office is over the scales.","Check the cash drawer in the desk."},
             {"The box keeps a copy of each punch.","I still have the old shift register."}},
            {{"The barracks are east of the tracks.","Follow the fence to block H01."},
             {"The guard kept the courier's duffel.","Look for it on the ground floor."},
             {"Look for the salt idol.","Bring it back in your pack."}},
            {{"Find the shops west of the rail line.","Kerr's place is C01."},
             {"Check the fittings on the workbench.","The flat upstairs belongs to Kerr."},
             {"He salvaged it from a warning bell.","It should be wound in green wire."}},
#ifdef DC_FULL_DISTRICTS
            {{"Cross the avenue from Control.","Records is on the west side."},
             {"The clerk never took the case home.","Try the ground floor at C03."},
             {"They used to pay him by the word.","My notice came to three credits."}},
            {{"Follow the avenue north of the tracks.","Control is on the right."},
             {"I rang the driver at the next stop.","He was still waiting to leave."},
             {"Take the circuit out of the register.","It's down on the ground floor."}},
            {{"Head west along the viaduct.","Look for the loading yard."},
             {"Check the unclaimed mail.","Look for the piece of amber."},
             {"Check the returns before the vans.","The post never went out that day."}},
            {{"From the tracks, follow the chimneys.","Control is south of the melt shop."},
             {"Find the little two-storey office.","It's between the furnaces and the forge."},
             {"Look for the furnace recorder.","I need the board from inside it."}},
            {{"Try the south checkpoint.","Then head east to Sight Assembly."},
             {"See the long range behind the lab?","The fitting bench is just south of it."},
             {"That Prism stays on the standard.","Bring it back loose in your pack."}},
#endif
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
    int hover=-1;
    n=0;
    for(int i=0;i<Count;i++) n+=stockist(i)==vendor;
    constexpr int pageSize=14;
    const int pages=(n+pageSize-1)/pageSize;
    scroll=clamp(scroll,0,pages-1);
    const float pitch=std::min(68.f,408.f/((std::min(n,pageSize)+1)/2)),height=pitch-5,cy=height*.5f;
    n=0;
    for(int i=0;i<Count;i++) {
        if(stockist(i)!=vendor) continue;
        if(n++/pageSize!=scroll) continue;
        const int index=(n-1)%pageSize;
        float x=sx+(index%2)*span,y=141+(index/2)*pitch,cellW=span-8;
        bool over=mx>=x && mx<x+cellW && my>=y && my<y+height;
        if(over) hover=i;
        ui.rect(x,y,cellW,height,over?Color{.115f,.193f,.204f}:Color{.056f,.093f,.12f},.95f);
        float iconSize=std::min(50.f,height-6);
        ui.icon(Item(i),x+32-iconSize*.5f,y+cy-iconSize*.5f,iconSize,iconSize);
        fitText(ui,x+63,y+cy-19,items[i].name,16,cellW-159);
        string lot=isAmmo(i) ? "x"+to_string(stockLot(i))+"    /    " : "";
        fitText(ui,x+63,y+cy+3,lot+"Stash   "+to_string(user().stash[i]),13,cellW-159,isAmmo(i)?mint:gray);
        const int price=game.lotPrice(i);
        if(button(x+cellW-91,y+cy-18,83,to_string(price)+" CR",false,36)) command(Action::Buy,i,vendor);
        if(user().stash[Credits]<price) ui.rect(x+cellW-91,y+cy+18,83,1,orange);
    }
    ui.rect(sx,554,right-sx,59,ink,.84f);
    if(hover>=0) {
        ui.text(sx+14,564,items[hover].name,15,mint);
        ui.text(sx+14,586,items[hover].desc,14);
        ui.text(right-14,574,user().stash[Credits]>=game.lotPrice(hover)?"CLICK PRICE TO BUY":"INSUFFICIENT CREDIT",13,
            user().stash[Credits]>=game.lotPrice(hover)?mint:orange,1);
    } else {
        ui.text(sx+14,564,"TRADER STOCK",14,mint);
        fitText(ui,sx+14,586,"Select a price to buy. Request an offer in Gear + Stash.",14,right-sx-(pages>1?184:28),gray);
        if(pages>1) {
            ui.text(right-86,576,to_string(scroll+1)+" / "+to_string(pages),15,mint,.5f);
            if(button(right-159,565,40,"<",false,36))scroll=(scroll+pages-1)%pages;
            if(button(right-52,565,40,">",false,36))scroll=(scroll+1)%pages;
        }
    }
}

namespace {
const char *conflict(const Kit &trial) {
    if (trial.frame == None)
        return "Equip a frame in Gear + Stash.";
    for (Item k:trial.parts) if (k!=None && !frameAccepts(trial.frame,k)) {
        if(isMagazine(k)) {
            if(isShotgun(trial.frame))return "Breaker and Toll take shells directly.";
            if(k==WellMag)return "Deep well fits Lumen and Keel.";
            if(k==SpineMag)return "Spine fits Vesper and Shrike.";
            return "Heel fits Kite and Morrow.";
        }
        if(k==Choke) return "Choke fits the Breaker and Toll shotguns.";
        if(k==Oracle || k==Horizon) return "This scope fits Lumen and Keel.";
        if(isSidearm(trial.frame)) return "Pistols take Pinpoint, wave, chip, rail, grip and magazine modules.";
        return "Shotguns have no core socket.";
    }
    if (trial.has(Echo) && !trial.has(Flux))
        return "Echo needs the Flux core.";
    if ((trial.has(Hush) || trial.has(Veil)) && trial.has(Flux))
        return "Remove the Flux core before fitting a suppressor.";
    if (trial.has(Glass) && !trial.has(Prism) && !trial.has(Oracle))
        return "Glass needs a Prism or Oracle optic.";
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
    metric(5,"FULL RELOAD","%.2f s",arm.reloadSeconds(arm.capacity()),trial.reloadSeconds(trial.capacity()),true);
    metric(6,"DROP / 50 m","%.0f cm",a.drop(50)*100,b.drop(50)*100,true);
    metric(7,"RECOIL","%.0f%%",arm.recoilScale()*100,trial.recoilScale()*100,true);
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
            inspection.reset();
            benchSlot = -1;
            scroll=0;
        }
    }
    auto &arm = g.arms[g.active];
    if (benchSlot >= partCount || !frameSlot(arm.frame,benchSlot))
        benchSlot = -1;
    if(arm.frame==None)benchLarge=false;
    else {
        // Use the header for view controls so a click can never also
        // begin an orbit or install the part currently under comparison.
        const float x=ui.w*.5f-206;
        auto mode=[&](int col,const char *label,DeviceInspection::Mode next) {
            bool active=inspection.mode==next;
            if(button(x+104*col,20,100,label,active,38))
                inspection.mode=active?DeviceInspection::Assembled:next;
        };
        mode(0,"HANDS",DeviceInspection::Hands);
        mode(1,"EXPLODE",DeviceInspection::Exploded);
        if(button(x+208,20,100,benchLarge?"STATS":"ENLARGE",false,38))benchLarge=!benchLarge;
        if(button(x+312,20,100,"RESET VIEW",false,38))inspection.reset();
    }
    constexpr int rows=(partCount+1)/2;
    const float strip=benchLarge?(w+4)/rows-4:(w-6)*.5f;
    auto stripX=[&](int i){return benchLarge?left+(strip+4)*(i%rows):left+(strip+6)*(i/rows);};
    auto stripY=[&](int i){return benchLarge?550.f+(i/rows)*37:453.f+(i%rows)*34;};
    int selected = benchSlot;
    if (!benchDrag && arm.frame!=None) for(int slot=0;slot<partCount;slot++) {
        const float x=stripX(slot),y=stripY(slot);
        if(mx>=x && mx<x+strip && my>=y && my<y+32 && frameSlot(arm.frame,slot)) {
            if (click && (benchLarge || arm.parts[slot]==None || mx<x+strip-67)) {
                benchSlot = benchSlot == slot ? -1 : slot;
                scroll=0;
                click=false;
            }
            selected=slot;
        }
    }

    // The visual comparison is always a copy. A real fit goes through the
    // usual inventory transaction, including swap space and load checks.
    Kit display = arm;
    auto removed=[&](int slot) {
        Kit copy=arm;
        copy.parts[slot]=None;
        copy.charge=uint8_t(std::min<int>(copy.charge,copy.capacity()));
        return copy;
    };
    ui.rect(rx, 87, right - rx, 39, ink, .93f);
    // Ten physical sockets occupy the two strips. Keep filter and
    // selector controls in the header, outside the drag-to-turn viewport.
    if(benchSlot>=0 && button(right-94,91,89,"ALL",false,31)) {
        benchSlot=selected=-1;
        scroll=0;
    }
    // Filter before paging and hit testing. Fitting the last copy keeps
    // the part visible on this weapon even when its stash count is zero.
    std::vector<Item> modules;
    for (int slot=0;slot<partCount;slot++) {
        if (benchSlot>=0 && benchSlot!=slot) continue;
        for (int i=0;i<Count;i++)
            if (isModule(i) && items[i].slot==slot && (u.stash[i]>0 || arm.parts[slot]==i))
                modules.push_back(Item(i));
    }
    string hint = arm.frame == None ? conflict(arm)
        : modules.empty() ? "Only fitted modules and parts in your stash appear here."
                          : "Choose a socket to filter parts. Hover to preview a build.";
    Color hintColor = gray;
    if(hasCoil(arm.frame)) {
        const float x=rx+102,span=std::min(164.f,right-x-179);
        const string label=string("COIL   ")+coilNames[arm.mode]+"  >";
        if(button(x,91,span,label,false,31)) {
            command(Action::CoilMode,g.active);
            display=arm;
        }
        if(mx>=x && mx<x+span && my>=91 && my<122)
            hint="Cycle the coil. Dusk softens the shot. Redline adds power and kick.";
    }
    constexpr int visible=9;
    int end=std::max(0,int(modules.size())-visible);
    scroll=clamp(scroll,0,end);
    ui.text(rx + 12, 97, benchSlot<0?"MODULES":socketNames[benchSlot], 17, mint);
    if (modules.empty()) {
        const float mid=(rx+right)*.5f;
        ui.rect(rx,129,right-rx,visible*42-2,ink,.76f);
        ui.text(mid,288,benchSlot<0 ? "NO MODULES IN STASH" : "NO MODULES FOR THIS SOCKET",18,gray,.5f);
        ui.text(mid,318,benchSlot<0 ? "Find parts in raids or visit the traders."
                                    : "Choose ALL to check the other sockets.",14,white,.5f);
    } else if (end) {
        if(button(right-174,91,34,"<",false,31))scroll=scroll ? std::max(0,scroll-visible) : end;
        if(button(right-39,91,34,">",false,31))scroll=scroll==end ? 0 : std::min(end,scroll+visible);
        fitText(ui,right-131,99,to_string(scroll+1)+"-"+to_string(scroll+visible)+" / "+to_string(modules.size()),14,85,mint);
    } else ui.text(right - 110, 100, "STASH", 12, gray, 1);
    bool inList = !benchDrag && mx >= rx && mx < right;
    int row = 0;
    for (int i=scroll; i<int(modules.size()) && row<visible; ++i) {
        Item k=modules[i];
        int slot = items[k].slot;
        float y = 129 + row++ * 42;
        bool over = inList && my >= y && my < y + 40;
        bool fitted = arm.parts[slot] == k, swap = arm.parts[slot] != None;
        Kit trial = arm;
        trial.parts[slot] = k;
        // A core or magazine swap returns excess charge through the normal
        // inventory transaction. The bench compares the resulting load.
        trial.charge=uint8_t(std::min<int>(trial.charge,trial.capacity()));
        bool compatible = trial.valid(), stocked = u.stash[k] > 0;
        bool enabled = compatible && stocked && !fitted;
        // A bench swap explicitly targets the socket. A drag onto a whole
        // frame in the inventory deliberately fits only empty sockets.
        Slot from{Place::Store, k}, to{Place::Mount, mount(g.active,slot)};
        if (enabled && over) {
            auto problem = game.problem;
            enabled = game.transfer(id, {Action::Move, k, -1, from, to}, true);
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
                    hint = "Choose OFF to return the fitted part to the stash.";
                else if(enabled && arm.charge>trial.capacity())
                    hint="Fit returns "+to_string(arm.charge-trial.capacity())+" "+items[arm.ammo()].name+" to the stash.";
                else if (enabled)
                    hint = swap ? "Swap returns the fitted module to the stash."
                                : "Choose FIT to install this module.";
            }
        }
        ui.rect(rx, y, right - rx, 40, over ? steel : ink, over ? .83f : .76f);
        if (over || (!inList && selected == slot))
            ui.rect(rx, y, 3, 40, compatible ? mint : gold);
        ui.icon(k, rx + 9, y + 4, 42, 32);
        float space = right - rx - 220;
        fitText(ui, rx + 60, y + 4, items[k].name, 15, space, fitted ? mint : white);
        fitText(ui, rx + 60, y + 22, items[k].desc, 12, space + 6, gray);
        ui.text(right - 124, y + 12, to_string(u.stash[k]), 14, stocked ? white : gray, .5f);
        if (enabled) {
            if (button(right - 94, y + 4, 89, swap ? "SWAP" : "FIT", over, 32) && moveItem(k, from, to))
                benchSlot = slot;
        } else {
            // In the enlarged view compact socket tabs replace the long
            // strips. Keep removal available beside the owned module.
            if(fitted && benchLarge) {
                const auto without=removed(slot);
                if(without.valid()) {
                    if(button(right-94,y+4,89,"OFF",false,32) && moveItem(k,to,{Place::Store}))
                        benchSlot=slot;
                    continue;
                }
                if(over) {hint=conflict(without);hintColor=gold;}
            }
            ui.text(right - 49, y + 13, fitted ? "FITTED" : "LOCKED", 12, fitted ? mint : gray, .5f);
        }
    }

    const float height=benchHeight(),bottom=134+height;
    ui.rect(left,134,w,height,ink,.92f);
    if (arm.frame == None) {
        ui.text(left + w / 2, 220, "NO FRAME EQUIPPED", 20, gray, .5f);
        ui.text(left + w / 2, 253, "Equip one in Gear + Stash.", 15, white, .5f);
    } else {
        for (float x = left + w / 2; x < edge; x += 32) {
            ui.rect(x,134,1,height,steel,.23f);
            if (x > left + w / 2)
                ui.rect(left+edge-x,134,1,height,steel,.23f);
        }
        for(int i=-int(height/64);i<=int(height/64);i++)
            ui.rect(left,134+height*.5f+i*32,w,1,steel,.23f);
        for (float x : {left, edge - 1})
            for (float y : {134.f, bottom-1}) {
                ui.rect(x == left ? x : x - 13, y, 14, 1, mint, .74f);
                ui.rect(x, y == 134 ? y : y - 13, 1, 14, mint, .74f);
            }
        // Compare even an undiscovered payload. Only a real stack can load.
        const auto ammo=ammoTypes(arm.frame);
        for (int n=0;!benchLarge && n<int(ammo.size());n++) {
            const Item fuel=ammo[n];
            const float span=(w+4)/ammo.size()-4,x=left+n*(span+4);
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
            ui.icon(fuel,x+5,316,31,31);
            fitText(ui,x+40,315,items[fuel].name,14,span-44,loaded?mint:white);
            string stock="Stash "+to_string(u.stash[fuel]);
            if (loaded) stock=to_string(arm.charge)+" in   /   "+stock;
            fitText(ui,x+40,335,stock,12,span-44,gray);
        }
        const bool preview=display.parts!=arm.parts || display.payload!=arm.payload;
        ui.text(left+13,146,preview?"PREVIEW":"FITTED",13,preview?gold:gray);
        if(selected>=0) {
            const auto part=display.parts[selected];
            const auto slot=part==Glass?"Optic lens":fit::seat(display.frame,selected);
            const auto label=part!=None?items[part].name:fit::standard[selected];
            if(benchLarge) {
                ui.text(left+96,145,slot,14,mint);
                fitText(ui,left+218,145,label,14,w-232);
            } else {
                fitText(ui,left+13,167,slot,13,96,mint);
                fitText(ui,left+13,185,label,13,96,white);
            }
        }
        ui.text(left+13,bottom-35,"+ / -",13,mint);
        ui.text(left+13,bottom-19,"WHEEL ZOOM",12,gray);
        ui.text(edge-13,bottom-35,"W A S D",13,mint,1);
        ui.text(edge-13,bottom-19,"DRAG TO TURN",12,gray,1);
        if(benchLarge)
            ui.text(left+w*.5f,bottom-22,inspection.zoom>1?"SHIFT + DRAG   /   PAN":"ESC   /   STATS",12,gray,.5f);
        if(inspection.zoom>1) {
            char zoom[16];
            std::snprintf(zoom,sizeof(zoom),"%.2fx",inspection.zoom);
            ui.text(edge-13,146,zoom,13,mint,1);
            if(!benchLarge)ui.text(edge-13,164,"SHIFT + DRAG",12,gray,1);
        }
        if(scene.program && ui.program && scene.displayWidth>0 && scene.displayHeight>0) {
            ui.flush();
            const auto area=benchViewport();
            scene.devicePreview(display,inspection,area.x,area.y,area.w,area.h,selected);
        } else {
            ui.icon(arm.frame,left+80,152,w-160,height-37,false,1,display);
        }
        if(!benchLarge)benchStats(ui,left,w,arm,display);
        for (int i = 0; i < partCount; i++) {
            const float x=stripX(i),y=stripY(i);
            Item k = arm.parts[i];
            bool active = selected == i;
            const bool usable=frameSlot(arm.frame,i);
            ui.rect(x,y,strip,32,active ? steel : ink,usable?.86f:.56f);
            if (active)
                ui.rect(x,y,3,32,mint);
            Item shown=display.parts[i];
            if(benchLarge) {
                if(shown!=None)ui.icon(shown,x+4,y+2,32,28);
                const float inset=shown==None?9:43;
                fitText(ui,x+inset,y+9,socketNames[i],13,strip-inset-4,!usable?gray*.52f:active?mint:shown!=None?white:gray);
                continue;
            }
            fitText(ui,x+8,y+9,socketNames[i],12,51,active ? mint : gray);
            if (shown != None)
                ui.icon(shown,x+61,y+2,32,28);
            string label=shown!=None ? items[shown].name : usable ? fit::standard[i] : "Unavailable";
            fitText(ui,x+97,y+8,label,14,strip-(k==None?105:164),
                    shown != k  ? mint
                    : k == None ? gray
                                : white);
            if (k == None)
                continue;
            const auto without=removed(i);
            if (!without.valid()) {
                ui.text(x+strip-33,y+9,"LOCKED",11,gray,.5f);
                if (mx>=x && mx<x+strip && my>=y && my<y+32) {
                    hint = conflict(without);
                    hintColor = gold;
                }
            } else if (button(x+strip-64,y+1,61,"OFF",false,30) &&
                       moveItem(k, {Place::Mount, mount(g.active, i)}, {Place::Store})) {
                benchSlot = i;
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
