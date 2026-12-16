#include "app.hpp"
#include "map.hpp"
#include <cstdio>
#include <cctype>

namespace dc {
using std::to_string;
namespace {
constexpr Color panelInk{.032f,.042f,.073f}, slate{.085f,.14f,.163f};
string caps(string s) {
    for (char &c : s) c = char(std::toupper(static_cast<unsigned char>(c)));
    return s;
}
string kg(float n) {
    char out[20];
    std::snprintf(out,sizeof(out),"%.1f KG",double(n));
    return out;
}
// The displaced ink plates affect the title only. All navigation stays aligned.
void wordmark(Ui &ui,float x,float y,string word,float size) {
    size_t start = ui.data.size();
    ui.text(x-2,y+2,word,size,{.04f,.50f,.50f});
    ui.text(x+2,y,word,size,{.86f,.105f,.35f});
    ui.text(x,y,word,size,{.95f,.93f,.84f});
    for (size_t i = start; i < ui.data.size(); i++) {
        auto &v = ui.data[i];
        float py=(1-v.y)*ui.h*.5f;
        v.x+=2*(y+size*.8f-py)*.115f/ui.w;
    }
}
void tag(Ui &ui,float x,float y,Color color) {
    for (int j=0;j<3;j++) ui.rect(x+j*7,y,4,19,color);
}
} // namespace

int App::recommended(int contact) {
    // Deliveries, active contracts, then new work. Prefer the planned district.
    int best=-1, score=-1;
    for(int j=0;j<jobCount;j++){
        auto &job=jobs[j];
        if(contact>=0 && job.vendor!=contact) continue;
        int mask=1<<j;
        int rank = user().secured & mask ? 20 : user().done & mask ? 0 :
            1 + (job.district==game.bits.district ? 6 : 0) + (user().accepted&mask ? 3 : 0);
        if (rank>score) {
            score=rank;
            best=j;
        }
    }
    return best;
}
void App::visit(int j) {
    if (alive || j<0 || j>=jobCount) return;
    contract=j;
    vendor=jobs[j].vendor;
    show(Shop);
}
void App::chooseDistrict(int area) {
    if (online || alive || game.bits.district==area) return;
    if (game.selectDistrict(area)) chime();
}
void App::deploy() {
    if (alive || page!=Map) return;
    if (!online && !game.selectDistrict(game.bits.district)) return;
    command(Action::Deploy);
}
void App::footer() {
    float r=ui.w-52;
    ui.rect(52,631,r-52,1,gray,.29f);
    if(button(52,646,174,alive?"RESUME RAID":"SAFEHOUSE",false,40)) show(alive ? Raid : Base);
    if(page==Map && !alive) {
        if(button(236,646,162,"GEAR + STASH",false,40)) show(Pack);
        if(button(408,646,134,"TRADERS",false,40)) visit(recommended());
        if(button(r-243,642,243,"ENTER RAID    /    08:00",true,49)) deploy();
    } else {
        if(button(r-158,646,158,"SETTINGS",false,40)) show(Options);
        if(!alive) {
            if(button(r-346,646,178,"SELECT MAP",true,40)) show(Map);
            if(button(236,646,175,"GEAR + STASH",false,40)) show(Pack);
            if(page==Bench && button(421,646,150,"TRADERS",false,40)) show(Shop);
            if(page==Shop && online && button(421,646,165,"EXCHANGE",false,40)) show(Market);
        } else if (page!=Map && button(r-332,646,164,"RAID MAP",false,40))
            show(Map);
    }
}
void App::base() {
    const float w=ui.w, left=54, r=w-left;
    auto &u=user();
    const auto &kit=u.gear;
    for (int i=0;i<90;i++){
        float fade=clamp(1-i/72.f,0.f,1.f);
        ui.rect(i*w/90,0,w/90+.05f,720,{.007f,.015f,.039f},.92f*fade);
        float bottom = i*3.2f;
        ui.rect(0,720-bottom-3.2f,w,3.28f,{.008f,.013f,.038f},.88f*(1-i/90.f));
    }
    tag(ui,left,38,orange);
    ui.text(left+34,39,"SAFEHOUSE   /   DISTRICT 09",16);
    string connection = online ? net.disconnected ? "DISCONNECTED" :
        net.id<0 ? "CONNECTING" : "SHARED RAID    /    "+to_string(id+1) : "SOLO    /    LOCAL";
    ui.text(r,40,connection,15,mint,1);
    ui.rect(left,76,r-left,1,gray,.34f);
    ui.text(left,125,"NORTH RELAY      /      1986 + 41",15,orange);
    float titleSize=std::min(102.f,530.f/std::max(1.f,ui.measure("CURRENT",1)));
    wordmark(ui,left-6,158,"DEAD",titleSize);
    wordmark(ui,left-6,158+titleSize*.83f,"CURRENT",titleSize);
    if(pack().result){
        bool ok=pack().result==1;
        ui.text(left,368,ok?"EXTRACTED    /    "+to_string(pack().recovered)+" STASHED":
                "SIGNAL LOST    /    CARRIED KIT LOST",17,ok?mint:orange);
        string report=to_string(pack().kills)+" down";
        if(ok && pack().completed) report+="     /     Delivery ready at traders";
        if(!ok && u.accepted) report+="     /     Contracts still active";
        ui.text(left,397,report,15,white);
        if(game.reports[id].outcome!=End::Live && button(left+300,362,134,"RAID REPORT",false,34)) {
            show(Debrief);
            return;
        }
    } else {
        ui.text(left,368,"Rain on the wire. A voice on a dead frequency.",17);
        ui.text(left,397,"Take a contract, pack your kit and choose a route.",15,gray);
    }
    if(button(left,451,228,"SELECT MAP",true,53)) show(Map);
    if(button(left+238,451,188,"GEAR + STASH",false,53)) show(Pack);
    if(button(left,516,151,"TRADERS",false,42)) visit(recommended());
    if(button(left+161,516,142,"WORKBENCH",false,42)) show(Bench);
    if(online && button(left+313,516,131,"EXCHANGE",false,42)) show(Market);
    ui.text(left,586,to_string(u.cash)+" CR",16,mint);
    ui.text(left+122,586,kg(kit.weight())+"     /     "+to_string(kit.cargo())+" OF "+
            to_string(kit.capacity())+" CARGO",15,kit.capacity()?white:orange);
    {
        float width=std::min(436.f,w*.395f),x=r-width,y=352;
        ui.rect(x,y,width,83,panelInk,.92f);
        ui.portrait(dialogue::plate(character()),x+11,y+11,60,60);
        ui.text(x+84,y+16,"RAIDER   /   R",13,mint);
        string name=dialogue::names[character()];
        ui.text(x+84,y+38,name,std::min(24.f,(width-225)/std::max(1.f,ui.measure(name,1))));
        if(button(r-130,y+20,116,"CHANGE",false,42)) {show(Roster);return;}
    }
    int j=recommended();
    if (j>=0) {
        auto job=jobs[j];
        int mask = 1<<j;
        bool secured=u.secured&mask, active=u.accepted&mask, done=u.done&mask;
        float width=std::min(436.f, w*.395f), x=r-width, y=452, h=160;
        ui.rect(x,y,width,h,panelInk,.945f);
        ui.portrait(job.vendor,x,y,h,h);
        for(int i=0;i<h;i+=4) ui.rect(x,y+i,h,1,panelInk,.12f);
        float tx=x+h+16;
        ui.rect(x,y,h,3,secured?mint:orange);
        string status=secured?"HAND-IN READY":active?"ACTIVE CONTRACT":done?"CONTACT":"INCOMING";
        ui.text(tx,y+16,status+"   /   "+caps(traders[job.vendor]),13,secured?mint:orange);
        ui.text(tx,y+40,done?"All jobs delivered":job.name,24);
        const auto &dist=districts[job.district];
        string detail=done?"Supply channel open":secured?string(items[job.item].name)+" secured":
            string(dist.name)+"   /   "+dist.rooms[job.building].name;
        ui.text(tx,y+75,detail,14,gray);
        if(button(tx,y+105,r-tx-16,(secured?"RETURN TO ":active?"CONTACT ":"MEET ")+
            caps(traders[job.vendor]),false,39)) visit(j);
    }
    ui.rect(left,634,r-left,1,gray,.35f);
    if(button(left,650,144,"SETTINGS")) show(Options);
    if(button(left+154,650,145,"CONTROLS")) show(Help);
    if(button(left+309,650,159,"FIELD ARCHIVE")) show(Archive);
    if(button(left+478,650,142,"RELAY LOG")) show(Relay);
    if(button(r-110,650,110,"QUIT")) running=false;
    ui.text(r-142,661,"RAIDS   "+to_string(u.runs),14,gray,1);
}
void App::map() {
    float x = 583, r = ui.w-52, w = r-x;
    if(!alive && !online) {
        for(int i=0;i<districtCount;i++)
            if(button(x+i*(w+8)*.5f,95,(w-8)*.5f,caps(districts[i].name),i==game.bits.district,44))
                chooseDistrict(i);
    } else {
        ui.text(x,103,caps(world(game.bits).name),22);
        ui.text(r,108,game.night?"BLACKOUT  /  02:10":"DUSK  /  19:40",15,blue,1);
    }
    const auto &d = world(game.bits);
    float size = 494, scale = size/180, left=52, top=94;
    auto px=[&](float n) { return left+size/2+n*scale; };
    auto py=[&](float n) { return top+size/2+n*scale; };
    districtChart(ui,game.bits,left,top,size);
    if(!alive && !online) {
        if(button(x,150,(w-8)*.5f,"DUSK    /    19:40",false,37)) game.night=false;
        if(button(x+(w+8)*.5f,150,(w-8)*.5f,"BLACKOUT    /    02:10",false,37)) game.night=true;
        ui.rect(x+(game.night?(w+8)*.5f:0),185,(w-8)*.5f,2,mint);
    } else ui.text(x,156,online?"Shared district    /    Set by host":"Hold a green gate for four seconds.",15,gray);
    ui.text(x,211,"CONTRACTS",15,mint);
    ui.text(r,211,d.region,13,gray,1);
    int row=0;
    for(int j=0;j<jobCount;j++) {
        auto &job=jobs[j];
        if(job.district!=game.bits.district) continue;
        int mask=1<<j;
        bool active=user().accepted&mask, secure=user().secured&mask, done=user().done&mask;
        bool found=alive && active && (pack().found&mask) &&
                   (pack().gear.count(job.item) || game.carried[id].contains(job.item));
        const auto &at=d.rooms[job.building];
        if(!secure && !done && !found && (active || !alive)) {
            ui.rect(px(at.x)-6,py(at.z)-6,12,12,panelInk);
            ui.rect(px(at.x)-4,py(at.z)-4,8,8,active?orange:gray);
        }
        float y=238+row++*60;
        ui.rect(x,y,w,55,slate,.66f);
        if (active) ui.rect(x,y,3,55,found ? mint : orange);
        ui.portrait(job.vendor,x+7,y+5,45,45);
        ui.icon(job.item,x+57,y+5,45,45);
        ui.text(x+114,y+6,job.name,std::min(17.f,(w-260)/std::max(1.f,ui.measure(job.name,1))),done?gray:white);
        string hint=string(d.rooms[job.building].name)+"   /   "+items[job.item].name;
        ui.text(x+114,y+30,hint,std::min(14.f,(w-260)/std::max(.01f,ui.measure(hint,1))),gray);
        if(alive || done)
            ui.text(r-12,y+19,done?"DELIVERED":secure?"SECURED":found?"EXTRACT":active?"RECOVER":"INACTIVE",
                    13,found?mint:active?orange:gray,1);
        else if(button(r-133,y+10,122,secure?"HAND IN":active?"ACCEPTED":"MEET "+caps(traders[job.vendor]),false,35))
            visit(j);
    }
    ui.text(x,435,alive?"ACTIVE EXITS    /    HOLD 4 SECONDS":"EXITS    /    TWO ASSIGNED ON ENTRY",14,mint);
    int n=0;
    for(int i=0;i<4;i++){
        auto &e=d.exits[i];
        if(alive && !(pack().exits&(1<<i))) continue;
        float cx=px(e.x), cy=py(e.z);
        ui.rect(cx-7,cy-7,14,14,ink);
        ui.rect(cx-5,cy-5,10,10,mint);
        float lw=ui.measure(e.name,12);
        float labelX=clamp(cx,left+lw*.5f+7,left+size-lw*.5f-7);
        float ly=cy+(e.z>52?11:-26);
        ui.rect(labelX-lw*.5f-3,ly-2,lw+6,16,panelInk,.95f);
        ui.text(labelX,ly,e.name,12,mint,.5f);
        float dx=x+(n%2)*w*.5f, dy=464+26*(n/2);
        ui.rect(dx,dy+4,7,7,mint);
        string exit=e.name;
        ui.text(dx+16,dy,exit,15);
        n++;
    }
    if(alive) {
        // Keep the direction marker legible on pale roads and exit plates.
        Vec step=front(v.yaw)*.48f;
        for(int radius:{2,1}) {
            Color c=radius==2?panelInk:white;
            for(int j=0;j<13;j++){
                Vec at=me().pos+step*float(j);
                ui.rect(px(at.x)-radius,py(at.z)-radius,2*radius+1,2*radius+1,c);
            }
            float r=3+radius;
            ui.rect(px(me().pos.x)-r,py(me().pos.z)-r,2*r+1,2*r+1,c);
        }
    }
    ui.rect(left,603,8,8,orange);
    ui.text(left+16,600,"Objective",13);
    ui.rect(left+117,603,8,8,orange,.42f);
    ui.text(left+133,600,"High threat",13);
    ui.rect(left+251,603,8,8,mint);
    ui.text(left+267,600,"Exit",13);
    ui.rect(left+340,603,8,8,alive?white:gray);
    ui.text(left+356,600,alive?"You":"Available job",13);
    const auto &g=equipment();
    ui.rect(x,533,w,78,panelInk,.78f);
    bool light = g.lamp() || g.helmetMod==NightGlass || g.count(Glowstick) || g.count(Flare);
    string line= !g.capacity() ? "No backpack. Equip one to carry salvage." :
      g.wear(g.active)==None ? "Unarmed. Check gear before entering." :
      !g.hasAmmo(g.active) ? string("No ")+items[g.reserveType(g.active)].name+" ammo. Check gear." :
      game.night && !light ? "No light packed. Expect near-total darkness." :
      alive ? "The raid continues while you read the map." :
      game.night ? "Blackout. Use a torch, night vision or a flare." :
      "Dusk. Rain and low visibility across the district.";
    ui.portrait(dialogue::plate(character()),x+9,542,60,60);
    if(!alive && mx>=x && mx<x+77 && my>=533 && my<611 && click)show(Roster);
    ui.text(x+83,545,kg(g.weight())+"      /      "+to_string(g.capacity()-g.cargo())+" FREE CARGO SLOTS",14,mint);
    ui.text(x+83,574,line,std::min(15.f,(w-97)/std::max(.01f,ui.measure(line,1))),gray);
}
} // namespace dc
