#include "app.hpp"
#include "contract-view.hpp"
#include "pulse-fx.hpp"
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
void App::trade() {
    const char *departments[]={"MARA   /   SUPPLIES","VALE   /   EQUIPMENT","ION   /   MODULES + AMMO"};
    const float left=52,right=ui.w-52,step=(right-left+8)/3;
    const auto &profile=user();
    for(int i=0;i<3;i++){
        const auto label=string(departments[i])+"     LV "+to_string(traderLevel(i,profile.done));
        if(button(left+i*step,87,step-8,label,vendor==i,39)){
            vendor=i;
            scroll=0;
            contract=recommended(i);
            chime();
        }
    }
    if(contract<0 || contract>=jobCount || jobs[contract].vendor!=vendor)contract=recommended(vendor);
    const float w=std::min(456.f,ui.w*.363f),sx=left+w+18,span=(right-sx+8)*.5f;
    const float p=left+14,inner=w-28;
    ui.rect(left,141,w,472,ink,.95f);
    ui.portrait(vendor,left,141,53,53);
    ui.text(left+64,149,traders[vendor],20);
    ui.text(left+64,173,"LEVEL "+to_string(traderLevel(vendor,profile.done)),12,mint);
    if(button(left+w-134,150,120,"VIEW PROFILE",false,34)){
        archiveId=vendor;archiveView=0;show(Archive);return;
    }
    // The two lists use the same space. A linked prerequisite or a locked
    // offer opens its precise trader and tab, including a different trader.
    const int lists=storyCount==jobCount?1:2;
    for(int list=0;list<lists;++list) {
        int choice=-1,best=-1,completed=0,count=0;
        for(int j=0;j<jobCount;++j)if(jobs[j].vendor==vendor && (j>=storyCount)==bool(list)){
            int value=contracts::priority(profile,j,game.bits.district);
            if(value>best){best=value;choice=j;}
            ++count;
            if(profile.done&(1<<j))++completed;
        }
        float tab=(inner+6)/lists;
        const string label=string(list?"OPTIONAL":"STORY")+"   "+to_string(completed)+"/"+to_string(count);
        if(button(p+tab*list,201,tab-6,label,(contract>=storyCount)==bool(list),30))contract=choice;
    }
    int row=0;
    for(int j=0;j<jobCount;++j)if(jobs[j].vendor==vendor && (j>=storyCount)==(contract>=storyCount)) {
        const int bit=1<<j;
        const float y=236+row++*25;
        const bool hover=mx>=p && mx<p+inner && my>=y && my<y+24;
        if(hover&&click){click=false;contract=j;}
        bool sealed=!jobOpen(j,profile.done);
        string status=(profile.done&bit)?"DELIVERED":(profile.secured&bit)?"HAND IN":
                      (profile.accepted&bit)?"ACTIVE":sealed?"LOCKED":"OPEN";
        const auto tint=sealed?gray:(profile.secured&bit)?gold:mint;
        ui.rect(p,y,inner,24,hover||j==contract?Color{.125f,.21f,.24f}:Color{.065f,.092f,.12f});
        if(j==contract)ui.rect(p,y,3,24,orange);
        ui.text(p+10,y+6,contracts::code(j),12,tint);
        fitText(ui,p+51,y+4,jobs[j].name,15,inner-152,sealed?gray:white);
        ui.text(p+inner-9,y+6,status,12,tint,1);
    }
    const auto &job=jobs[contract];
    const auto &d=districts[job.district];
    const auto &site=d.sites[job.site];
    const int mask=1<<contract,missing=job.needs&~profile.done;
    const bool active=profile.accepted&mask,ready=profile.secured&mask,done=profile.done&mask;
    ui.text(p,369,job.name,20);
    ui.text(p+inner,371,to_string(job.reward)+" CR",17,mint,1);
    int destination=contracts::nextDistrict(profile,contract);
    bool packKey=false;
    string keyHint;
#ifdef DC_FULL_DISTRICTS
    const auto *lock=locks::mission(contract);
    if(lock && !done && !ready) {
        const string name=items[lock->key].name;
        packKey=!contracts::packed(profile,lock->key) && contracts::stored(profile,lock->key);
        keyHint=packKey?"Pack the "+name+" before deploying.":
            destination!=job.district?"Extract with the "+name+". Search the area and its guards.":name+" packed. Open either entrance, then extract.";
        fitText(ui,p,392,job.brief,14,inner);
        ui.icon(lock->key,p,408,23,23);
        const string clue=string(districts[lock->source].name)+"  /  "+lock->area;
        fitText(ui,p+32,413,clue,14,inner-32,gold);
    } else
#endif
    wrapped(ui,p,396,job.brief,14,inner);
    ui.icon(job.item,p,434,46,46);
    const string place=string(d.name)+"  /  "+contracts::location(job)+(site.level?" upstairs":"");
    fitText(ui,p+55,436,place,14,inner-55,mint);
    string goal=contracts::action(job);
    if(!combatJob(job))
        goal+="  /  "+string(site.name);
    fitText(ui,p+55,459,goal,14,inner-55);
    ui.rect(p,488,inner,1,gray,.3f);
    fitText(ui,p,497,contracts::reward(contract),14,inner,gold);
    if(missing) {
        int count=0;
        for(int j=0;j<storyCount;++j)if(missing&(1<<j))++count;
        const float step=(inner+6)/count;
        ui.text(p,523,count==1?"REQUIRED JOB":"REQUIRED JOBS",12,gray);
        int col=0;
        for(int j=0;j<storyCount;++j)if(missing&(1<<j)) {
            float x=p+step*col++;
            if(button(x,544,step-6,"",false,57)){visit(j);return;}
            fitText(ui,x+9,553,contracts::code(j)+"  /  "+traders[jobs[j].vendor],12,step-24,mint);
            fitText(ui,x+9,573,jobs[j].name,15,step-24);
        }
    } else {
        const bool remote=online && game.bits.district!=destination;
        const char *hint=done?"Delivered":ready?"Extracted. Hand in for payment.":
            remote?"Join a host running this district.":
            job.objective==Objective::Supply?"Search, leave one loose supply, then extract.":
            job.objective==Objective::Survey?"Finish the search and extract.":
            job.objective==Objective::Recover?"Extract with the item from this site.":"Make the kill in the marked area and extract.";
        fitText(ui,p,527,keyHint.empty()?hint:keyHint,14,inner,packKey?gold:gray);
        const Item note=enclosure[contract];
        float width=inner;
        if(active && note!=None && profile.canIssue(note)) {
            width-=112;
            if(button(p+width+6,561,106,"GET COPY",false,40))command(Action::Issue,note);
        }
        if(!done || contract<storyCount) {
            string label=done?"READ RELAY LOG":ready?"HAND IN   /   "+to_string(job.reward)+" CR":
                active?(packKey?"STASH   /   PACK KEY":destination!=job.district?"DEPLOYMENT   /   FIND KEY":"DEPLOYMENT"):"ACCEPT CONTRACT";
            if(button(p,561,width,label,!done,40)){
                if(done){leaf=relay::openLeaves+contract;show(Relay);return;}
                if(ready)command(Action::Deliver,contract,vendor);
                else if(active){
                    if(!online)chooseDistrict(destination);
                    if(packKey){show(Pack);return;}
                    show(Briefing);return;
                } else command(Action::Accept,contract,vendor);
            }
        }
#ifdef DC_FULL_DISTRICTS
        else {
            for(const auto &r:recipes)if(r.job==contract){
                if(button(p,561,width,"TRADER TOOLS",false,40)) {
                    show(Facilities);plant.tab=PlantView::Tools;return;
                }
                break;
            }
        }
#endif
    }

    vector<int> stock;
    for(int i=0;i<Count;++i)if(stockist(i)==vendor)stock.push_back(i);
#ifdef DC_FULL_DISTRICTS
    std::sort(stock.begin(),stock.end(),[](int a,int b){
        return offer(a).level!=offer(b).level?offer(a).level<offer(b).level:a<b;
    });
#endif
    constexpr int pageSize=14;
    int hover=-1;
    const int pages=(int(stock.size())+pageSize-1)/pageSize;
    scroll=clamp(scroll,0,pages-1);
    float pitch=std::min(68.f,408.f/((std::min(int(stock.size()),pageSize)+1)/2)),height=pitch-5,cy=height*.5f;
    for(int index=0;index<pageSize && scroll*pageSize+index<int(stock.size());++index) {
        int i=stock[scroll*pageSize+index];
        const bool locked=!unlocked(i,profile.done);
        float x=sx+(index%2)*span,y=141+(index/2)*pitch,cellW=span-8;
        bool over=mx>=x && mx<x+cellW && my>=y && my<y+height;
        if(over)hover=i;
        ui.rect(x,y,cellW,height,over?Color{.115f,.193f,.204f}:Color{.056f,.093f,.12f},.95f);
        ui.icon(Item(i),x+5,y+cy-20,40,40);
        fitText(ui,x+50,y+cy-18,items[i].name,16,cellW-136,locked?gray:white);
#ifdef DC_FULL_DISTRICTS
        if(locked) {
            auto o=offer(i);
            int next=unlockJob(o);
            fitText(ui,x+50,y+cy+3,jobs[next].name,13,cellW-136,gray);
            if(button(x+cellW-79,y+4,75,o.extra>=0?"JOB "+contracts::code(next):"LV "+to_string(o.level),false,height-8) ||
               (over && click)){
                click=false;contract=next;chime();
            }
            continue;
        }
#endif
        string lot=isAmmo(i)?to_string(stockLot(i))+(packAmmo(i)?" E  /  ":" shells  /  "):"";
        fitText(ui,x+50,y+cy+3,lot+"Stash "+to_string(profile.stash[i]),13,cellW-136,isAmmo(i)?mint:gray);
        int price=game.lotPrice(i);
        if(button(x+cellW-79,y+4,75,to_string(price)+" CR",false,height-8))command(Action::Buy,i,vendor);
        if(profile.stash[Credits]<price)ui.rect(x+cellW-79,y+cy+18,75,1,orange);
    }
    ui.rect(sx,554,right-sx,59,ink,.84f);
    string title="STOCK    /    "+to_string(profile.stash[Credits])+" CR";
    string hint="Select a locked offer to see its contract.";
    if(hover>=0) {
        title=items[hover].name;hint=items[hover].desc;
#ifdef DC_FULL_DISTRICTS
        if(!unlocked(hover,profile.done))hint="Unlock with "+string(jobs[unlockJob(offer(hover))].name);
#endif
    }
    fitText(ui,sx+14,564,title,15,right-sx-186,mint);
    fitText(ui,sx+14,586,hint,14,right-sx-(pages>1?184:28),gray);
    if(pages>1) {
        ui.text(right-86,576,to_string(scroll+1)+" / "+to_string(pages),15,mint,.5f);
        if(button(right-159,565,40,"<",false,36))scroll=(scroll+pages-1)%pages;
        if(button(right-52,565,40,">",false,36))scroll=(scroll+1)%pages;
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
        if(isCoil(k))return "Coils fit Lumen, Vesper, Keel and Shrike.";
        if(k==Choke) return "Choke fits the Breaker and Toll shotguns.";
        if(k==Oracle || k==Horizon) return "This scope fits Lumen and Keel.";
        if(isSidearm(trial.frame)) return "Pistols take Pinpoint, muzzle, chip, rail, grip and magazine mods.";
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

void benchStats(Ui &ui, float left, float w, const Kit &arm, const Kit &trial,bool handling) {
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
    if(handling) {
        const auto a=arm.handling(),b=trial.handling();
        const auto d=arm.dispersion(),e=trial.dispersion();
        metric(0,"ADS / MS","%.0f",a.ms,b.ms,true);
        metric(1,"SWAY / MRAD","%.2f",a.mrad,b.mrad,true);
        metric(2,"HIP RADIUS / 10 M","%.0f cm",d.hip,e.hip,true);
        metric(3,"RESET / MS","%.0f",d.resetTicks()*1000./60,e.resetTicks()*1000./60,true);
        metric(4,"KICK / DEG","%.2f",arm.kickDegrees(),trial.kickDegrees(),true);
        metric(5,"BLOOM / MRAD","%.2f",d.impulse,e.impulse,true);
        metric(6,"MAX ZOOM","%.1fx",std::max(1.f,arm.zoom()),std::max(1.f,trial.zoom()));
        if(arm.scatterRadius(1)>0 || trial.scatterRadius(1)>0)
            metric(7,"PELLETS / 10 M","%.0f cm",arm.scatterRadius(10)*100,trial.scatterRadius(10)*100,true);
        else metric(7,"DROP / 50 M","%.0f cm",arm.pulse().drop(50)*100,trial.pulse().drop(50)*100,true);
        return;
    }
    const auto a=arm.pulse(),b=trial.pulse();
    auto light=[](const Kit &k){return PulseStyle{k.frame,k.reportTone(),k.parts[2]}.flash()*100;};
    metric(0,"POWER","%.1f",a.power,b.power);
    metric(1,usesPack(arm.frame)?"SHOTS / MAG":"SHELLS","%.0f",arm.fullShots(),trial.fullShots());
    metric(2,"RPM","%.0f",3600./arm.cycleTicks(),3600./trial.cycleTicks());
    metric(3,"90% RANGE","%.0f m",a.range,b.range);
    metric(4,"FULL RELOAD","%.2f s",arm.reloadSeconds(arm.capacity()),trial.reloadSeconds(trial.capacity()),true);
    metric(5,"REPORT","%.0f%%",arm.reportGain()*100,trial.reportGain()*100,true);
    metric(6,"FLASH","%.1f%%",light(arm),light(trial),true);
    metric(7,"RECOIL","%.0f%%",arm.recoilScale()*100,trial.recoilScale()*100,true);
}
} // namespace

#include "workbench-ui.inc"

void App::traderTools() {
#ifdef DC_FULL_DISTRICTS
    auto &u=user();
    const float left=52,right=ui.w-52;
    ui.text(left,99,"TRADER TOOLS",20,mint);
    ui.text(right,101,"Materials come from the main stash.",15,gray,1);
    for(int i=0;i<int(std::size(recipes));++i) {
        const auto &r=recipes[i];
        const bool open=u.done&(1<<r.job);
        const float y=143+i*92,x=left+(right-left)*.29f;
        ui.rect(left,y,right-left,84,ink,.94f);
        ui.icon(r.output,left+10,y+11,62,62);
        ui.text(left+85,y+16,r.tool,14,open?mint:gray);
        ui.text(left+85,y+42,string(items[r.output].name)+"  x"+to_string(r.count),17,white);
        auto input=[&](float dx,Item item,int need) {
            ui.icon(item,dx,y+17,46,46);
            fitText(ui,dx+56,y+17,items[item].name,15,(right-x-200)*.5f-60);
            ui.text(dx+56,y+44,to_string(u.stash[item])+" / "+to_string(need),14,u.stash[item]>=need?mint:orange);
        };
        input(x,r.first,r.input);
        input(x+(right-x-200)*.5f,r.second,1);
        if(!open) {
            ui.text(right-100,y+11,"UNLOCK WITH",12,gray,.5f);
            if(button(right-180,y+32,160,jobs[r.job].name,false,38)){visit(r.job);return;}
        } else if(u.stash[r.first]>=r.input && u.stash[r.second]) {
            if(button(right-180,y+22,160,"MAKE",true,40))command(Action::Fabricate,i);
        } else ui.text(right-100,y+34,"NEED MATERIALS",14,gray,.5f);
    }
#endif
}

void App::bench() {
    auto &u = user();
    auto &g = u.gear;
    if(work.rack) {weaponRack();return;}
    float left = 52, right = ui.w - 52, rx = ui.w * .56f, edge = rx - 16;
    if(button(right-262,20,136,"FACILITIES",false,38)) {
        show(Facilities);
        return;
    }
    const Slot source=benchSource(work,u);
    const Kit arm=u.weapon(source);
    if(work.frame!=None && arm.frame!=work.frame) {
        work={};
        work.rack=true;
        notify("That weapon moved. Choose it again.");
        return;
    }
    float w = edge - left, step = (w + 6) / 4;
    for (int i = 0; i < 3; i++) {
        Item k = g.wear(i);
        float x = left + i * step;
        string name = to_string(i + 1) + "    " + (k == None ? "EMPTY" : items[k].name);
        if (k == None) {
            ui.rect(x, 87, step - 6, 39, ink, .7f);
            ui.text(x + (step - 6) / 2, 99, name, 14, gray, .5f);
        } else if (button(x, 87, step - 6, name, source==Slot{Place::Wear,i}, 39)) {
            work={};
            command(Action::Select, i);
            inspection.reset();
            benchSlot = -1;
            scroll=0;
        }
    }
    if(button(left+3*step,87,step-6,"ALL WEAPONS",source.place!=Place::Wear,39)) {
        work.rack=true;
        work.filter=-1;
        work.presets=work.naming=false;
        work.deleting=work.selected=benchSlot=-1;
        benchSpin=benchTilt=scroll=0;
        benchDrag=false;
        return;
    }
    if (benchSlot >= partCount || !frameSlot(arm.frame,benchSlot))
        benchSlot = -1;
    if(arm.frame==None)benchLarge=false;
    else {
        // Use the header for view controls so a click can never also
        // begin an orbit or install the part currently under comparison.
        const float x=std::min(ui.w*.5f-206,right-686);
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
    const float rowHeight=benchLarge?32.f:27.f;
    auto stripY=[&](int i){return benchLarge?550.f+(i/rows)*37:453.f+(i%rows)*29;};
    int selected = benchSlot;
    if (!benchDrag && arm.frame!=None) for(int slot=0;slot<partCount;slot++) {
        const float x=stripX(slot),y=stripY(slot);
        if(mx>=x && mx<x+strip && my>=y && my<y+rowHeight && frameSlot(arm.frame,slot)) {
            if (click && (benchLarge || arm.parts[slot]==None || mx<x+strip-67)) {
                work.presets=work.naming=work.overwrite=false;
                work.selected=work.deleting=-1;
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
    const auto spares=u.spares();
    string hint;
    Color hintColor=gray;
    if(work.presets && arm.frame!=None) {
        buildList(source,arm,display,spares,hint,hintColor);
    } else {
        ui.rect(rx, 87, right - rx, 39, ink, .93f);
        if(benchSlot>=0 && button(right-94,91,89,"ALL",false,31)) {
            benchSlot=selected=-1;
            scroll=0;
        }
        // The normal list is physical inventory. Opt into the catalogue to
        // compare missing parts without ever giving the preview a spare.
        std::vector<Item> modules;
        for (int slot=0;slot<partCount;slot++) {
            if (benchSlot>=0 && benchSlot!=slot) continue;
            for (int i=0;i<Count;i++)
                if (isModule(i) && items[i].slot==slot &&
                    (work.catalogue ? frameAccepts(arm.frame,i) : spares[i]>0 || arm.parts[slot]==i))
                    modules.push_back(Item(i));
        }
        hint = arm.frame == None ? conflict(arm)
            : work.catalogue ? "Hover to compare. Only owned parts can be fitted."
            : modules.empty() ? "Choose CATALOGUE to preview parts for this weapon."
                              : "Choose a socket to filter parts. Hover to preview a build.";
        if(selected==coilSlot)
            hint="The coil sets energy per shot. Mag mods change energy capacity.";
        constexpr int visible=9;
        int end=std::max(0,int(modules.size())-visible);
        scroll=clamp(scroll,0,end);
        ui.text(rx + 12, 97, benchSlot<0?(work.catalogue?"CATALOGUE":"MODULES"):socketNames[benchSlot], 17, mint);
        if(benchSlot>=0) {
            const bool benchOnly=arm.lockedInRaid(benchSlot);
            fitText(ui,rx+124,99,benchOnly?"WORKBENCH ONLY":"FIELD SWAP",13,right-rx-230,benchOnly?gold:mint);
        }
        if (modules.empty()) {
            const float mid=(rx+right)*.5f;
            ui.rect(rx,129,right-rx,visible*42-2,ink,.76f);
            ui.text(mid,288,benchSlot<0 ? "NO LOOSE MODULES" : "NO MODULES FOR THIS SOCKET",18,gray,.5f);
            ui.text(mid,318,benchSlot==coilSlot ? "Weapon crates or Ion   /   Dusk Lv 2    Redline Lv 4" : benchSlot<0 ? "Find parts in raids or visit the traders."
                                        : "Choose ALL to check the other sockets.",14,white,.5f);
        } else if (end) {
            if(button(right-174,91,34,"<",false,31))scroll=scroll ? std::max(0,scroll-visible) : end;
            if(button(right-39,91,34,">",false,31))scroll=scroll==end ? 0 : std::min(end,scroll+visible);
            fitText(ui,right-131,99,to_string(scroll+1)+"-"+to_string(scroll+visible)+" / "+to_string(modules.size()),14,85,mint);
        } else ui.text(right - 110, 100, "SPARES", 12, gray, 1);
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
            bool compatible = trial.valid(), stocked = spares[k] > 0;
            bool enabled = compatible && stocked && !fitted;
            const Command install=refit(source,arm,trial.parts);
            if (enabled && over) {
                auto problem = game.problem;
                enabled = game.workshopCommand(id,install,true);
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
                    else if(!stocked) {
                        hint=previewSource(k,u,game);
                        hintColor=unlocked(k,u.done)?mint:gold;
                    } else if(enabled && arm.charge>trial.capacity())
                        hint="Fit returns "+to_string(arm.charge-trial.capacity())+" E to your stash.";
                    else if (enabled && isCoil(k))
                        hint=k==DuskCoil ? "Dusk   /   42% quieter. 39% less recoil. 19% less reach."
                                         : "Redline   /   21% louder. 58% more recoil. 15% more reach.";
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
            ui.text(right - 124, y + 12, to_string(spares[k]), 14, stocked ? white : gray, .5f);
            if (enabled) {
                if (button(right - 94, y + 4, 89, swap ? "SWAP" : "FIT", over, 32) && dispatch(install))
                    benchSlot = slot;
            } else {
                // In the enlarged view compact socket tabs replace the long
                // strips. Keep removal available beside the owned module.
                if(fitted && benchLarge) {
                    const auto without=removed(slot);
                    if(without.valid()) {
                        if(button(right-94,y+4,89,"OFF",false,32) && dispatch(refit(source,arm,without.parts)))
                            benchSlot=slot;
                        continue;
                    }
                    if(over) {hint=conflict(without);hintColor=gold;}
                }
                if(!stocked && !fitted) {
                    ui.text(right-49,y+13,partSource(k),12,unlocked(k,u.done)?mint:gold,.5f);
                    if(over)click=false;
                } else ui.text(right - 49, y + 13, fitted ? "FITTED" : "LOCKED", 12, fitted ? mint : gray, .5f);
            }
        }
    }
    const float height=benchHeight(),bottom=134+height;
    ui.rect(left,134,w,height,ink,.92f);
    if (arm.frame == None) {
        ui.text(left + w / 2, 220, "NO FRAME EQUIPPED", 20, gray, .5f);
        ui.text(left + w / 2, 253, "Choose a stored gun from ALL WEAPONS.", 15, white, .5f);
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
            bool enabled=u.stash[fuel] && (!loaded || arm.reloadRoom()>0);
            if (hover) {
                display.choose(fuel);
                hint=!enabled ? (loaded && !arm.reloadRoom() ? (arm.spent?"No room for a whole unit yet.":"Magazine full.") :
                       "Preview only. Recover a stack in a raid or visit the exchange.") :
                     loaded && arm.needsFreshUnit() ? "Replace the spent unit to fire this coil." :
                     loaded ? "Click to top up from your stash." :
                       (packAmmo(fuel) ? "Switch packs. Whole energy units return to your stash." : "Switch shells. Unused shells return to your stash.");
                if (enabled && click) {
                    Command load{Action::BenchLoad,fuel};
                    load.from=source;
                    load.original=arm;
                    dispatch(load);
                    click=false;
                }
            }
            ui.rect(x,310,span,44,hover?steel:ink,.9f);
            if (loaded) ui.rect(x,310,3,44,mint);
            ui.icon(fuel,x+5,316,31,31);
            fitText(ui,x+40,315,items[fuel].name,14,span-44,loaded?mint:white);
            string stock="Stash "+to_string(u.stash[fuel]);
            if (loaded) {
                char amount[36];
                if(packAmmo(fuel))
                    std::snprintf(amount,sizeof(amount),arm.spent?"%.2f E":"%.0f E",double(arm.availableTicks())/ticksPerUnit);
                else std::snprintf(amount,sizeof(amount),"%d in",int(arm.charge));
                stock=string(amount)+"  /  "+stock;
            }
            fitText(ui,x+40,335,stock,12,span-44,gray);
        }
        const bool preview=display.parts!=arm.parts || display.payload!=arm.payload;
        ui.text(left+13,146,preview?"PREVIEW":"FITTED",13,preview?gold:gray);
        if(source.place!=Place::Wear && (!benchLarge || selected<0))
            fitText(ui,left+96,145,string(items[arm.frame].name)+"   /   "+locationOf(u,source),14,w-220,mint);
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
        if(!benchLarge) {
            const float tab=std::min(108.f,w*.16f);
            if(button(left,358,tab-4,"OUTPUT",!work.handling,44))work.handling=false;
            if(button(left,404,tab-4,"HANDLING",work.handling,44))work.handling=true;
            benchStats(ui,left+tab,w-tab,arm,display,work.handling);
        }
        if(usesPack(arm.frame)) {
            // The spare cell after the last socket shows the actual conversion
            // including the receiver, core, magazine mod and fitted coil.
            const float x=stripX(partCount),y=stripY(partCount);
            ui.rect(x,y,strip,rowHeight,ink,.92f);
            string info=to_string(display.capacity())+" E";
            if(!benchLarge)info+="   /   "+string(display.has(DuskCoil)?"3 shots per 2 E":
                                    display.has(RedlineCoil)?"2 shots per 3 E":"1 shot per E");
            info+="   >   "+to_string(display.fullShots())+" shots";
            fitText(ui,x+8,y+(rowHeight-14)*.5f,info,13,strip-14,preview?gold:mint);
        }
        for (int i = 0; i < partCount; i++) {
            const float x=stripX(i),y=stripY(i);
            Item k = arm.parts[i];
            bool active = selected == i;
            const bool usable=frameSlot(arm.frame,i);
            ui.rect(x,y,strip,rowHeight,active ? steel : ink,usable?.86f:.56f);
            if (active)
                ui.rect(x,y,3,rowHeight,mint);
            Item shown=display.parts[i];
            if(benchLarge) {
                if(shown!=None)ui.icon(shown,x+4,y+2,32,28);
                const float inset=shown==None?9:43;
                fitText(ui,x+inset,y+9,socketNames[i],13,strip-inset-4,!usable?gray*.52f:active?mint:shown!=None?white:gray);
                continue;
            }
            fitText(ui,x+8,y+7,socketNames[i],12,51,active ? mint : gray);
            if (shown != None)
                ui.icon(shown,x+61,y+1,32,25);
            string label=shown!=None ? items[shown].name : usable ? fit::standard[i] : "Unavailable";
            fitText(ui,x+97,y+6,label,14,strip-(k==None?105:164),
                    shown != k  ? mint
                    : k == None ? gray
                                : white);
            if (k == None)
                continue;
            const auto without=removed(i);
            if (!without.valid()) {
                ui.text(x+strip-33,y+7,"LOCKED",11,gray,.5f);
                if (mx>=x && mx<x+strip && my>=y && my<y+rowHeight) {
                    hint = conflict(without);
                    hintColor = gold;
                }
            } else if (button(x+strip-64,y+1,61,"OFF",false,rowHeight-2) &&
                       dispatch(refit(source,arm,without.parts))) {
                work.presets=work.naming=false;
                benchSlot = i;
            }
        }
    }

    ui.rect(rx, 510, right - rx, 36, ink, .93f);
    fitText(ui, rx + 12, 521, hint, 14, right - rx - 24, hintColor);
    const float tab=(right-rx+6)/(work.presets?2:3);
    if(arm.frame!=None) {
        int count=0;
        for(const auto &b:u.builds)count+=b.frame==arm.frame;
        if(button(rx,552,tab-6,work.presets?"SHOW PARTS":"BUILDS   /   "+to_string(count),work.presets,36)) {
            work.presets=!work.presets;
            work.naming=work.overwrite=false;
            work.selected=work.deleting=benchSlot=-1;
            scroll=0;
        }
        if(!work.presets && button(rx+tab,552,tab-6,"CATALOGUE",work.catalogue,36)) {
            work.catalogue=!work.catalogue;
            scroll=0;
        }
        if(button(right-tab+6,552,tab-6,"SAVE BUILD",work.naming,36)) {
            work.presets=work.naming=true;
            work.name.clear();
            work.overwrite=false;
            work.selected=work.deleting=benchSlot=-1;
            scroll=benchSpin=benchTilt=0;
            benchDrag=false;
        }
    }
    const char *skills[] = {"Endurance", "Speed", "Jump", "Search"};
    for (int i = 0; i < 4; i++) {
        float x = rx + i * (right - rx) / 4;
        ui.text(x, 594, skills[i], 12, gray);
        char stat[24];
        if (i==3) {
            std::snprintf(stat,sizeof(stat),"%.2fs",searchTicks(u.xp[3])/60.);
            const float w=(right-rx)*.21f;
            ui.rect(x,626,w,2,gray,.25f);
            ui.rect(x,626,w*(u.xp[3]/searchMastery),2,mint);
        } else std::snprintf(stat, sizeof(stat), "+%.1f%%",
                      double(u.xp[i] / (i == 0   ? 50.f
                                        : i == 1 ? 240.f
                                                 : 11.1111f)));
        ui.text(x, 608, stat, 14);
    }
}
} // namespace dc
