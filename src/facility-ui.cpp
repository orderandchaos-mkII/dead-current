#include "app.hpp"
#include "facilities.hpp"
#include <cstdio>

namespace dc {
using std::to_string;
namespace {
namespace f=facility;
using Tab=App::PlantView;
constexpr Color baseInk{.02f,.038f,.066f},panelInk{.058f,.091f,.121f},hilite{.085f,.175f,.20f};
constexpr Item sample[]{MatSnips,MatRotor,MatShears,Trauma,Lumen,Oracle,Carapace,Survey,Ration};
constexpr const char *nick[]{"Service","Generator","Cutting","Medical","Weapons","Mods","Armour","Dry room","Galley"};
constexpr int visiblePlans=8;
struct Plans {
    int index[f::orders]{},count=0;
    Plans(const Profile &u,f::Station at) {
        int next=f::upgrade(at,u.facilities.tiers[at]+1);
        if(next>=0)index[count++]=next;
        for(int tier=0;tier<=3;++tier)for(int i=f::upgrades;i<f::orders;++i)
            if(f::plans[i].station==at && f::plans[i].tier==tier)index[count++]=i;
    }
    int at(int order) const {
        for(int i=0;i<count;++i)if(index[i]==order)return i;
        return -1;
    }
};
string title(const f::Plan &p) {
    string s=p.name();
    if(p.restore)return "Repair "+s;
    if(p.count>1)s+="   x"+to_string(p.count);
    return s;
}
string duration(int seconds) {
    char t[32];
    if(seconds>=3600)std::snprintf(t,sizeof(t),"%dh %02dm",seconds/3600,(seconds/60)%60);
    else std::snprintf(t,sizeof(t),"%02d:%02d",seconds/60,seconds%60);
    return t;
}
string remaining(const f::Batch &b,uint32_t now) {
    return b.ready(now)?"READY":duration(int(std::min(359999u,b.due-now)));
}
Item symbol(const f::Plan &p) {return p.build()?sample[p.station]:p.out;}
void fit(Ui &ui,float x,float y,const string &s,float w,float size,Color color=white,float align=0) {
    ui.text(x,y,s,std::min(size,w/std::max(.01f,ui.measure(s,1))),color,align);
}
float lines(Ui &ui,float x,float y,const string &text,float width,float size,Color colour) {
    string line;
    for(size_t i=0;i<text.size();) {
        size_t next=std::min(text.find(' ',i),text.size());
        auto word=text.substr(i,next-i);
        if(!line.empty() && ui.measure(line+" "+word,size)>width) {
            ui.text(x,y,line,size,colour);
            y+=size+4;line.clear();
        }
        if(!line.empty())line+=' ';
        line+=word;
        i=next+1;
    }
    if(!line.empty())ui.text(x,y,line,size,colour);
    return y+size+4;
}
bool hot(const App &a,float x,float y,float w,float h) {
    return a.mx>=x && a.my>=y && a.mx<x+w && a.my<y+h;
}
bool pick(App &a,float x,float y,float w,float h,bool chosen) {
    const bool over=hot(a,x,y,w,h);
    a.ui.rect(x,y,w,h,over?hilite:chosen?Color{.086f,.156f,.17f}:panelInk,chosen?.98f:.9f);
    if(chosen || over)a.ui.rect(x,y,3,h,chosen?mint:gray);
    if(!over || !a.click)return false;
    a.click=false;
    return true;
}
void meter(Ui &ui,float x,float y,float w,const f::Batch &batch,uint32_t now) {
    const float left=batch.due>now?float(batch.due-now):0;
    const float span=60.f*f::plans[batch.order-1].minutes;
    ui.rect(x,y,w,4,steel,.8f);
    ui.rect(x,y,w*clamp(1-left/span,0.f,1.f),4,batch.ready(now)?mint:gold);
}
void queue(App &a,uint32_t now) {
    auto &ui=a.ui;
    auto &s=a.user().facilities;
    const float left=52,right=ui.w-52,w=right-left;
    int count=0;
    for(auto &b:s.batches)count+=bool(b.order);
    ui.text(left,98,"WORK ORDERS",17,mint);
    ui.text(right,99,"Clocks keep running while you raid or sign out.",15,gray,1);
    if(!count) {
        const float x=ui.w*.5f;
        ui.icon(MatVice,x-82,206,164,126);
        ui.text(x,351,"No work in progress",26,white,.5f);
        ui.text(x,398,"Start a build or a recipe at a station.",16,gray,.5f);
        if(a.button(x-106,447,212,"VIEW STATIONS",true,45))a.chooseStation(f::Service);
        return;
    }
    constexpr int perPage=6;
    int row=0;
    a.scroll=clamp(a.scroll,0,std::max(0,count-perPage));
    for(int ready:{1,0})for(auto &b:s.batches) {
        if(!b.order || b.ready(now)!=bool(ready))continue;
        const int index=row++-a.scroll;
        if(index<0 || index>=perPage)continue;
        const float y=139+index*75;
        const auto &p=f::plans[b.order-1];
        ui.rect(left,y,w,68,panelInk,.94f);
        ui.icon(symbol(p),left+16,y+7,66,53);
        fit(ui,left+98,y+12,p.line()==f::hand?"Hand assembly":f::names[p.station],w*.33f,14,gray);
        fit(ui,left+98,y+33,title(p),w*.33f,18);
        const float mx=left+w*.48f,span=w*.205f;
        meter(ui,mx,y+40,span,b,now);
        ui.text(mx,y+14,remaining(b,now),15,ready?mint:white);
        if(a.button(right-174,y+12,158,ready?(p.build()?"INSTALL":"COLLECT"):"VIEW",ready,44)) {
            if(ready)a.command(Action::CollectBatch,b.order-1);
            else a.choosePlan(b.order-1);
            return;
        }
    }
    if(count>perPage) {
        if(a.button(left,593,108,"PREV",false,30))a.scroll=std::max(0,a.scroll-1);
        if(a.button(left+116,593,108,"NEXT",false,30))++a.scroll;
        ui.text(right,601,to_string(a.scroll+1)+" - "+to_string(a.scroll+perPage)+" / "+to_string(count),13,gray,1);
    }
}
void dryRoom(App &a) {
    auto &ui=a.ui;
    auto &u=a.user();
    auto &s=u.facilities;
    const float left=52,right=ui.w-52,w=right-left;
    ui.text(left,98,"DRY ROOM   /   T"+to_string(s.tiers[f::Dry]),17,mint);
    ui.text(right,98,to_string(s.used())+" / "+to_string(s.room())+" PARTS STORAGE",15,white,1);
    if(!s.room()) {
        const float x=ui.w*.5f;
        ui.icon(MatSlide,x-94,182,188,124);
        ui.text(x,332,"Build storm shutters",26,white,.5f);
        ui.text(x,377,"Add four storage rows for materials and tools.",16,gray,.5f);
        ui.text(x,402,"All stations draw from here before using the main stash.",16,gray,.5f);
        if(a.button(x-121,460,242,"VIEW UPGRADE",true,47))a.chooseStation(f::Dry);
        return;
    }
    ui.text(left,132,"Select a stored item to move one stack back to the stash.",15,gray);
    if(a.button(right-196,124,196,"STORE LOOSE PARTS",true,39)){a.command(Action::StoreParts);return;}
    const float cw=(w+8)/4;
    constexpr int rows=7;
    a.scroll=clamp(a.scroll,0,(f::stockTypes+3)/4-rows);
    for(int i=0;i<rows*4;++i) {
        int k=MatLoom+i+4*a.scroll;
        if(k>MatVice)break;
        const float x=left+(i%4)*cw,y=183+(i/4)*57;
        int n=s.locker[k-MatLoom];
        if(pick(a,x,y,cw-8,50,false) && n){a.command(Action::WithdrawParts,k);return;}
        ui.icon(Item(k),x+10,y+6,44,38,false,n?1:.4f);
        fit(ui,x+64,y+9,items[k].name,cw-83,15,n?white:gray);
        fit(ui,x+64,y+29,to_string(n)+" stored    /    "+to_string(u.stash[k])+" in stash",cw-82,13,n?mint:gray);
    }
    if(a.button(left,590,108,"PREV",false,30))a.scroll=std::max(0,a.scroll-1);
    if(a.button(left+116,590,108,"NEXT",false,30))++a.scroll;
    ui.text(right,598,"Parts here are available to every station.",14,gray,1);
}
}
void App::choosePlan(int order) {
    if(order<0 || order>=f::orders)return;
    const auto &p=f::plans[order];
    plant.tab=PlantView::Stations;
    plant.order=order;
    plant.station=p.station;
    plant.option=p.restore?f::repairTarget(user(),p):p.organic()?f::organ(user()):0;
    const int n=Plans(user(),p.station).at(order);
    if(n<scroll || n>=scroll+visiblePlans)scroll=std::max(0,n-visiblePlans+1);
}
void App::chooseStation(facility::Station station) {
    const auto &s=user().facilities;
    plant.tab=PlantView::Stations;
    plant.station=station;plant.order=-1;
    scroll=0;
    if(s.batches[station].order){choosePlan(s.batches[station].order-1);return;}
    if(station==f::Service && s.batches[f::hand].order){choosePlan(s.batches[f::hand].order-1);return;}
    Plans list(user(),station);
    if(station==f::Service && f::physical(user(),MatCloth) && !s.tiers[f::Service])
        choosePlan(f::upgrades);
    else if(list.count)choosePlan(list.index[0]);
}
bool App::facilityKey(SDL_Scancode key) {
    if(plant.tab!=PlantView::Stations)return false;
    if(key==SDL_SCANCODE_LEFT || key==SDL_SCANCODE_RIGHT) {
        chooseStation(f::Station((int(plant.station)+(key==SDL_SCANCODE_LEFT?-1:1)+f::Stations)%f::Stations));
        return true;
    }
    if(key==SDL_SCANCODE_UP || key==SDL_SCANCODE_DOWN) {
        const Plans list(user(),plant.station);
        const int i=list.at(plant.order);
        if(list.count)choosePlan(list.index[(i+list.count+(key==SDL_SCANCODE_UP?-1:1))%list.count]);
        return true;
    }
    return false;
}

void App::facilityPage() {
    auto &u=user();
    const auto &s=u.facilities;
    const uint32_t now=f::now();
    const float left=42,right=ui.w-left,width=right-left;
    ui.rect(0,0,ui.w,720,baseInk,.92f);
    for(int i=0;i<3;++i)ui.rect(left+7*i,29,4,24,orange);
    ui.text(left+35,27,"FACILITIES",26);
    ui.text(right,32,to_string(u.stash[Credits])+" CR",16,mint,1);
    ui.rect(left,73,width,1,gray,.38f);
    int pending=0;
    for(auto &b:s.batches)pending+=bool(b.order);
    const string tabs[]{"STATIONS",pending?"ORDERS  "+to_string(pending):"ORDERS","DRY ROOM","TRADER TOOLS"};
    const float step=std::min(157.f,(width-316)/4);
    for(int i=0;i<4;++i) {
        const float x=left+215+i*step;
        bool over=hot(*this,x,15,step,56);
        const bool active=int(plant.tab)==i;
        ui.text(x+step/2,33,tabs[i],14,active || over?mint:gray,.5f);
        if(over || active)ui.rect(x+7,70,step-14,3,active?mint:gray);
        if(over && click) {
            click=false;scroll=0;
            if(i==Tab::Stations)chooseStation(plant.station);
            else plant.tab=Tab::Tab(i);
        }
    }
    ui.rect(left,637,width,1,gray,.31f);
    if(button(left,654,177,"ESC    SAFEHOUSE",false,40)){show(Base);return;}
    if(button(left+188,654,138,"TAB    STASH",false,40)){show(Pack);return;}
    const float fuelX=right-179;
    const bool installed=s.capacity()>0;
    string charge=installed?to_string(s.power)+" / "+to_string(s.capacity())+" CHARGE":"GENERATOR OFFLINE";
    const int cells=f::physical(u,MatMarrow);
    if(installed && s.power+f::fuel<=s.capacity() && cells) {
        if(button(fuelX,653,179,"REFUEL    +6",false,42)){command(Action::Refuel);return;}
    } else if(button(fuelX,653,179,installed?"MARROW CELL   "+to_string(cells):"VIEW GENERATOR",false,42)) {
        if(installed)choosePlan(f::upgrades+1);
        else chooseStation(f::Generator);
        return;
    }
    ui.text(fuelX-21,installed?656:666,charge,14,installed && s.power?mint:gray,1);
    if(installed)ui.text(fuelX-21,677,to_string(f::powered(s,now))+" / "+to_string(s.tiers[f::Generator])+" LINES IN USE",13,gray,1);
    if(plant.tab==Tab::Jobs){queue(*this,now);return;}
    if(plant.tab==Tab::Tools){traderTools();return;}
    if(plant.tab==Tab::Storage){dryRoom(*this);return;}
    const float sw=clamp(width*.232f,199.f,284.f),mid=left+sw+14,
                mw=clamp(width*.28f,226.f,350.f),panel=mid+mw+14,pw=right-panel;
    auto station=plant.station;
    ui.text(left,94,"STATIONS",14,gray);
    for(int i=0;i<f::Stations;++i) {
        const float y=122+i*55;
        const f::Batch *job=&s.batches[i];
        if(i==f::Service && !job->order)job=&s.batches[f::hand];
        const bool selected=station==i;
        if(pick(*this,left,y,sw,50,selected)) {
            chooseStation(f::Station(i));
            station=plant.station;
        }
        const auto tier=s.tiers[i];
        const float label=left+14;
        fit(ui,label,y+9,f::names[i],sw-74,17,selected?mint:white);
        const auto tierText=tier ? "T"+to_string(tier) : "T0";
        ui.text(left+sw-13,y+11,tierText,14,tier?mint:gray,1);
        for(int k=0;k<3;++k)ui.rect(label+k*17,y+34,14,4,k<tier?mint:steel);
        const int n=f::upgrade(f::Station(i),tier);
        string desc=job->order?remaining(*job,now):n>=0?f::plans[n].label:i==f::Dry?"Issued locker":i==f::Service?"Hand tools":"Unbuilt";
        fit(ui,left+sw-13,y+30,desc,sw-84,12,job->order?(job->ready(now)?mint:gold):gray,1);
    }
    const Plans list(u,station);
    if(list.at(plant.order)<0 && list.count)chooseStation(station);
    if(!list.count)plant.order=-1;
    scroll=clamp(scroll,0,std::max(0,list.count-visiblePlans));
    ui.text(mid,94,"BUILD + MAKE",14,gray);
    if(list.count>visiblePlans) {
        ui.text(mid+mw,94,to_string(scroll+1)+" - "+to_string(scroll+visiblePlans)+" / "+to_string(list.count),13,gray,1);
        if(button(mid,578,(mw-8)*.5f,"PREV",false,35))scroll=std::max(0,scroll-visiblePlans);
        if(button(mid+(mw+8)*.5f,578,(mw-8)*.5f,"NEXT",false,35))scroll=std::min(list.count-visiblePlans,scroll+visiblePlans);
    }
    for(int row=0;row<visiblePlans && row+scroll<list.count;++row) {
        int id=list.index[scroll+row];
        const auto &plan=f::plans[id];
        const float y=122+row*56;
        if(pick(*this,mid,y,mw,51,plant.order==id))choosePlan(id);
        const auto &b=s.batches[plan.line()];
        const bool active=b.order==id+1;
        const bool open=(plan.build() || s.tiers[station]>=plan.tier) && (plan.job<0 || u.done&(1<<plan.job));
        const int choice=plan.restore?f::repairTarget(u,plan):plan.organic()?f::organ(u):0;
        const bool possible=open && !b.order && f::check(u,id,choice,now)==f::Block::Clear;
        ui.icon(symbol(plan),mid+10,y+6,46,39,false,open?1:.5f);
        fit(ui,mid+66,y+8,title(plan),mw-78,16,open?white:gray);
        const string note=active?remaining(b,now):plan.build()?"UPGRADE   /   T"+to_string(plan.tier):
            (plan.line()==f::hand?string("HAND"):"T"+to_string(plan.tier))+"   /   "+to_string(plan.minutes)+" MIN";
        fit(ui,mid+66,y+29,note,mw-87,12,active?(b.ready(now)?mint:gold):plan.build()?blue:gray);
        if(possible)ui.rect(mid+mw-15,y+31,6,6,mint);
    }
    ui.rect(panel,91,pw,524,panelInk,.96f);
    ui.rect(panel,91,pw,3,mint);
    const float inset=17,X=panel+inset,W=pw-2*inset,R=right-inset;
    if(!list.count) {
        ui.icon(sample[station],panel+pw*.5f-74,172,148,135);
        ui.text(panel+pw*.5f,331,"Tier 3 installed",23,white,.5f);
        const bool dry=station==f::Dry;
        ui.text(panel+pw*.5f,375,dry?to_string(s.room())+" parts cells":"Three powered lines   /   48 charge",15,gray,.5f);
        if(button(X,544,W,dry?"OPEN STORAGE":"MAKE MARROW CELLS",false,49)) {
            if(dry)plant.tab=Tab::Storage;else choosePlan(f::upgrades+1);
        }
        return;
    }
    const auto &p=f::plans[plant.order];
    const auto &job=s.batches[p.line()];
    const bool current=job.order==plant.order+1;
    const string category=p.build()?"UPGRADE":p.restore?"REPAIR":p.line()==f::hand?"HAND ASSEMBLY":"FABRICATE";
    fit(ui,X,111,category+"    /    T"+to_string(p.tier),W-112,14,blue);
    fit(ui,X,136,title(p),W-110,24);
    ui.icon(symbol(p),R-98,103,98,89);
    string summary=to_string(p.minutes)+" MIN    /    "+(p.power?to_string(p.power)+" CHARGE":"NO POWER");
    if(p.fee)summary+="    /    "+to_string(p.fee)+" CR";
    fit(ui,X,171,summary,W-94,14,p.fee>u.stash[Credits]?orange:mint);
    ui.rect(X,199,W,1,gray,.27f);
    if(current) {
        const bool ready=job.ready(now);
        ui.text(X,235,ready?"READY FOR COLLECTION":"IN PROGRESS",16,ready?mint:gold);
        ui.text(X,273,remaining(job,now),39,white);
        meter(ui,X,334,W,job,now);
        lines(ui,X,364,ready?(p.build()?"Install this upgrade to unlock its benefits.":"Your finished items and tools stay here until there is room in the stash."):
              "You can deploy or sign out. Materials and power are already reserved for this order.",W,16,gray);
        if(button(X,548,W,ready?(p.build()?"INSTALL UPGRADE":"COLLECT TO STASH"):"VIEW ORDERS",ready,48)) {
            if(!ready){plant.tab=Tab::Jobs;scroll=0;return;}
            if(dispatch({Action::CollectBatch,plant.order}) && p.build())chooseStation(station);
        }
        return;
    }
    if(p.restore)plant.option=f::repairTarget(u,p,plant.option);
    const auto blocked=f::check(u,plant.order,plant.option,now);
    float y=211;
    if(p.restore || p.organic()) {
        string selected="NO DAMAGED "+string(items[p.out].name);
        if(p.restore && plant.option>=0) {
            const int loss=u.stored.lossAt(Pockets::storeKey(p.out,plant.option));
            selected="COPY "+to_string(plant.option+1)+"    "+to_string(100-loss)+"%  >  "+
                     to_string(100-f::repairLoss(u,p,plant.option))+"%";
        } else if(p.organic())selected=items[f::organs[plant.option]].name;
        if(button(X,y,W,selected+"     >",false,36)) {
            if(p.restore)plant.option=f::repairTarget(u,p,plant.option,1);
            else plant.option=(plant.option+1)%int(std::size(f::organs));
            return;
        }
        y+=43;
    } else if(*p.detail) {
        y=lines(ui,X,y,p.detail,W,14,gray)+4;
    }
    if(p.build()) {
        string needed;
        for(auto dep:p.before)if(dep.at!=f::Stations && s.tiers[dep.at]<dep.tier) {
            if(needed.size())needed+=" / ";
            needed+=string(nick[dep.at])+" T"+to_string(dep.tier);
        }
        if(needed.size()) {fit(ui,X,y,"Requires "+needed,W,14,orange);y+=21;}
        if(p.search) {
            fit(ui,X,y,"Search discoveries    "+to_string(int(u.xp[3]))+" / "+to_string(p.search),
                W,14,u.xp[3]<p.search?orange:mint);y+=21;
        }
    }
    int count=0;
    for(auto cost:p.input)count+=bool(cost.units);
    const int rows=(count+1)/2;
    const float cell=(W-7)*.5f;
    ui.text(X,y+3,"MATERIALS",13,gray);
    ui.text(R,y+3,"HAVE / NEED",12,gray,1);
    y+=23;
    // Leave room for all tools and the item description above the action.
    const int tools=int(std::count_if(std::begin(p.tool),std::end(p.tool),[](Item k){return k!=None;}));
    const bool description=!p.build() && !p.restore && !p.organic() && !*p.detail;
    const float end=(description?510.f:532.f)-(tools?28+37*tools:0);
    const float pitch=std::min(53.f,(end-y)/rows);
    for(int i=0;i<count;++i) {
        const auto cost=p.input[i];
        const Item k=cost.item==None?f::organs[plant.option]:cost.item;
        const int n=f::physical(u,k),proof=f::salvaged(s,k);
        const float x=X+(i%2)*(cell+7),top=y+(i/2)*pitch;
        const bool shortfall=n<cost.units || proof<cost.recovered;
        const string source=cost.recovered && proof<cost.recovered?
            "Extracted  "+to_string(proof)+" / "+to_string(cost.recovered):f::source(k);
        const bool over=hot(*this,x,top,cell,pitch-4);
        ui.rect(x,top,cell,pitch-4,over?hilite:baseInk,.8f);
        ui.icon(k,x+4,top+5,34,pitch-14);
        fit(ui,x+43,top+7,items[k].name,cell-98,14);
        fit(ui,x+cell-6,top+7,to_string(n)+"/"+to_string(cost.units),52,14,shortfall?orange:mint,1);
        fit(ui,x+43,top+pitch-23,source,cell-50,12,gray);
        if(over && click) {
            click=false;
            for(int j=f::upgrades;j<f::orders;++j)
                if(f::plans[j].out==k && !f::plans[j].restore && j!=plant.order){choosePlan(j);return;}
            notify(string(items[k].name)+"   /   "+f::source(k));
        }
    }
    y+=pitch*rows;
    if(p.tool[0]!=None) {
        ui.text(X,y+6,"TOOLS   /   RETURNED AFTER USE",13,gray);
        y+=28;
        for(Item tool:p.tool)if(tool!=None) {
            const int job=f::loanJob(tool);
            const bool available=f::available(u,tool)>0;
            const bool loan=u.done&(1<<job);
            const bool over=hot(*this,X,y,W,34);
            ui.rect(X,y,W,33,over?hilite:baseInk,.83f);
            ui.icon(tool,X+6,y+2,39,29);
            fit(ui,X+52,y+9,items[tool].name,W*.44f-48,14);
            string hint=available?(loan?"Tool rail":"From stash"):loan?"In use":
                job<jobCount?string("Loan   /   ")+jobs[job].name:"Find in raid";
            fit(ui,R-10,y+9,hint,W*.54f,14,available?mint:orange,1);
            if(over && click) {
                click=false;
                if(!loan && job<jobCount)visit(job);
                else notify(string(items[tool].name)+"   /   "+f::source(tool));
                return;
            }
            y+=37;
        }
    }
    if(description)fit(ui,X,std::max(504.f,y+8),items[p.out].desc,W,15,gray);
    if(blocked==f::Block::Clear) {
        if(button(X,548,W,p.build()?"START UPGRADE":p.restore?"REPAIR ARMOUR":"START CRAFT",true,48))
            command(Action::StartBatch,plant.order,plant.option);
    } else if(blocked==f::Block::Job) {
        if(p.job<jobCount && button(X,548,W,string("JOB   /   ")+jobs[p.job].name,false,48))visit(p.job);
    } else if(blocked==f::Block::Station) {
        if(!p.build()) {
            if(button(X,548,W,"VIEW STATION UPGRADE",false,48))choosePlan(f::upgrade(station,s.tiers[station]+1));
        } else {
            for(auto dep:p.before)if(dep.at!=f::Stations && s.tiers[dep.at]<dep.tier) {
                if(button(X,548,W,string("BUILD   /   ")+f::names[dep.at],false,48))chooseStation(dep.at);
                break;
            }
        }
    } else if(blocked==f::Block::Busy || blocked==f::Block::Load) {
        if(button(X,548,W,"VIEW ACTIVE ORDERS",false,48)){plant.tab=Tab::Jobs;scroll=0;}
    } else if(blocked==f::Block::Power) {
        if(button(X,548,W,installed?"NEED POWER   /   MARROW CELL":"VIEW GENERATOR",false,48)) {
            if(installed)choosePlan(f::upgrades+1);
            else chooseStation(f::Generator);
        }
    } else {
        ui.rect(X,548,W,48,baseInk,.81f);
        ui.text(X+W*.5f,564,f::reason(blocked),16,orange,.5f);
    }
}
} // namespace dc
