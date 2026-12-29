#include "app.hpp"
#include "contract-view.hpp"
#include "raid-clock.hpp"
#include "archive.hpp"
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
        int rank=contracts::priority(user(),j,game.bits.district);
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
    if (game.selectDistrict(area)) {jobPage=0;chime();}
}
void App::deploy() {
    if (alive || page!=Briefing) return;
    if (!online && !game.selectDistrict(game.bits.district)) return;
    command(Action::Deploy);
}
void App::footer() {
    float r=ui.w-52;
    ui.rect(52,631,r-52,1,gray,.29f);
    if(button(52,646,174,alive?"RESUME RAID":"SAFEHOUSE",false,40)) show(alive ? Raid : Base);
    if(page==Briefing && !alive) {
        if(button(236,646,162,"GEAR + STASH",false,40)) show(Pack);
        if(button(408,646,134,"TRADERS",false,40)) visit(recommended());
        if(button(552,646,175,"DISTRICT MAP   /   M",false,40)) show(RaidMap);
        if(button(r-243,642,243,"ENTER RAID    /    "+RaidClock(0).text(),true,49)) deploy();
    } else {
        if(button(r-158,646,158,"SETTINGS",false,40)) show(Options);
        if(page==Help && button(421,646,175,"DISTRICT MAP   /   M",false,40)) show(RaidMap);
        if(!alive) {
            if(button(r-346,646,178,"DEPLOYMENT",true,40)) show(Briefing);
            if(button(236,646,175,"GEAR + STASH",false,40)) show(Pack);
            if(page==Bench && button(421,646,150,"TRADERS",false,40)) show(Shop);
            if(page==Shop && online && button(421,646,165,"EXCHANGE",false,40)) show(Market);
        }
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
    ui.text(left,125,"NORTH RELAY      /      1991",15,orange);
    float titleSize=std::min(102.f,530.f/std::max(1.f,ui.measure("CURRENT",1)));
    wordmark(ui,left-6,158,"DEAD",titleSize);
    wordmark(ui,left-6,158+titleSize*.83f,"CURRENT",titleSize);
    if(pack().result){
        bool ok=pack().result==1;
        const int credits=game.reports[id].credits;
        const string recovered=credits && !pack().recovered ? to_string(credits)+" CR RECOVERED" :
                                                            to_string(pack().recovered)+" STASHED";
        const string status=ok?"EXTRACTED    /    "+recovered:"SIGNAL LOST    /    CARRIED KIT LOST";
        ui.text(left,368,status,std::min(17.f,288.f/ui.measure(status,1)),ok?mint:orange);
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
    if(button(left,451,228,"DEPLOYMENT",true,53)) show(Briefing);
    if(button(left+238,451,188,"GEAR + STASH",false,53)) show(Pack);
    if(button(left,516,151,"TRADERS",false,42)) visit(recommended());
    if(button(left+161,516,142,"WORKBENCH",false,42)) show(Bench);
    if(online && button(left+313,516,131,"EXCHANGE",false,42)) show(Market);
    if(!online && button(left+313,516,131,"MAP   /   M",false,42)) show(RaidMap);
    ui.text(left,586,to_string(u.stash[Credits])+" CR",16,mint);
    ui.text(left+122,586,kg(kit.weight())+"     /     "+to_string(kit.cargo())+" OF "+
            to_string(kit.capacity())+" CARGO",15,kit.capacity()?white:orange);
    {
        float width=std::min(436.f,w*.395f),x=r-width,y=352;
        ui.rect(x,y,width,83,panelInk,.92f);
        characterPreview(x+8,y+6,70,70);
        ui.text(x+88,y+16,"VOICE    /    R",13,mint);
        string name=dialogue::names[character()];
        ui.text(x+88,y+38,name,std::min(22.f,(width-235)/std::max(1.f,ui.measure(name,1))));
        if(button(r-141,y+18,130,"EDIT    /    W",false,46)) {show(Closet);return;}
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
        const string detail=done?"Contracts complete":secured?"Collect "+to_string(job.reward)+" CR":
            string(dist.name)+"   /   "+job.address;
        ui.text(tx,y+75,detail,std::min(14.f,(r-tx-14)/std::max(.01f,ui.measure(detail,1))),gray);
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
void App::briefing() {
    if(alive)return;
    const auto &d=world(game.bits);
    const float left=52, r=ui.w-52, size=std::min(494.f,(r-left)*.467f);
    const float x=left+size+32, w=r-x;
    const bool works=game.bits.district==mapSize::blackpine;
    // Each district has a matched pair of in-engine exposures.
    ui.rect(left,95,size,516,panelInk,.93f);
    ui.plate(game.bits.district + (game.night ? folio::places/2 : 0),folio::district,left,95,size,size);
    for(int j=0;j<40;j++)ui.rect(left,95+size-91+j*2.3f,size,2.34f,panelInk,j/47.f);
    ui.rect(left,95+size-2,size,2,panelInk);
    const float ty=95+size-49;
    ui.rect(left+16,ty,4,30,works?mint:orange);
    wordmark(ui,left+31,ty-4,caps(d.name),31);
    ui.text(left+size-14,ty+10,works?"BP   /   02":"HC   /   01",13,white,1);
    ui.text(left+2,596,works?"BLACKPINE STEEL":"HIGHCROSS STATION",13,gray);
    ui.text(left+size-2,596,d.region,13,gray,1);
    if(size<445)ui.text(left+10,95+size+14,"DISTRICT ARCHIVE",12,mint);
    if(!online) {
        constexpr int count=int(mapSize::rotation.size());
        const float gap=8.f, bw=(w-gap*(count-1))/count;
        for(int i=0;i<count;i++) {
            const int area=mapSize::rotation[i];
            if(button(x+i*(bw+gap),95,bw,caps(districts[area].name),area==game.bits.district,44)) {
                chooseDistrict(area);
                return;
            }
        }
    } else {
        ui.text(x,103,caps(world(game.bits).name),22);
        ui.text(r,108,game.night?"BLACKOUT  /  02:10":"DUSK  /  19:40",15,blue,1);
    }
    if(!online) {
        if(button(x,150,(w-8)*.5f,"DUSK    /    19:40",false,37)) game.night=false;
        if(button(x+(w+8)*.5f,150,(w-8)*.5f,"BLACKOUT    /    02:10",false,37)) game.night=true;
        ui.rect(x+(game.night?(w+8)*.5f:0),185,(w-8)*.5f,2,mint);
    } else ui.text(x,156,"Shared district    /    Set by host",15,gray);
    const auto local=contracts::local(user(),game.bits.district);
    const int pages=std::max(1,(int(local.size())+4)/5);
    jobPage=clamp(jobPage,0,pages-1);
    ui.text(x,207,"CONTRACTS",15,mint);
    if(pages>1) {
        ui.text(r-70,205,to_string(jobPage+1)+" / "+to_string(pages),14,gray,.5f);
        if(button(r-132,198,34,"<",false,27))jobPage=(jobPage+pages-1)%pages;
        if(button(r-34,198,34,">",false,27))jobPage=(jobPage+1)%pages;
    }
    for(int row=0;row<5 && jobPage*5+row<int(local.size());++row) {
        int j=local[jobPage*5+row];
        const auto &job=jobs[j];
        int mask=1<<j;
        bool active=user().accepted&mask, secure=user().secured&mask, done=user().done&mask;
        const float y=230+row*40;
        ui.rect(x,y,w,37,slate,.66f);
        if(active || secure)ui.rect(x,y,3,37,secure?mint:orange);
        ui.portrait(job.vendor,x+7,y+2,33,33);
        ui.icon(job.item,x+45,y+2,33,33);
        ui.text(x+87,y+2,contracts::code(j)+"   "+job.name,16,done?gray:white);
        string hint=contracts::location(job)+(d.sites[job.site].level?" upstairs":"")+"   /   "+contracts::action(job);
        ui.text(x+87,y+20,hint,std::min(13.f,(w-230)/std::max(.01f,ui.measure(hint,1))),gray);
        if(done)ui.text(r-12,y+12,"DELIVERED",13,gray,1);
        else if(button(r-129,y+3,122,secure?"HAND IN":active?"ACCEPTED":!jobOpen(j,user().done)?"LOCKED":"MEET "+caps(traders[job.vendor]),false,31))
            visit(j);
    }
    ui.rect(x,436,w,83,slate,.69f);
    tag(ui,x+14,450,game.night?orange:mint);
    ui.text(x+46,453,game.night?"BLACKOUT":"DUSK",14,white);
    ui.text(r-15,453,RaidClock(0).text(),15,mint,1);
#ifdef DC_DISTRICT_TRIAL
    if(button(x+12,477,w-24,"WALK DISTRICT    /    F5    +    NO HOSTILES",false,34)) walkTrial();
#else
    const char *report=works?"Patrols on the forge road. Use the timber stacks for cover.":
                             "The station is exposed. Cut through the service courts.";
    ui.text(x+14,475,report,std::min(15.f,(w-28)/ui.measure(report,1)),gray);
    const char *exitHint="M   District map.   O O   Check your exits. Jump through when open.";
    ui.text(x+14,496,exitHint,std::min(14.f,(w-28)/ui.measure(exitHint,1)),mint);
#endif
    const auto &g=equipment();
    ui.rect(x,533,w,78,panelInk,.78f);
    bool light = g.lamp() || g.helmetMod==NightGlass || g.count(Glowstick) || g.count(Flare);
    string line= !g.capacity() ? "No backpack. Equip one to carry salvage." :
      g.wear(g.active)==None ? "Unarmed. Check gear before entering." :
      !g.hasAmmo(g.active) ? string("Check ammo. Need more ")+items[g.reserveType(g.active)].name+"." :
      game.night && !light ? "No light packed. Expect near-total darkness." :
      string(dialogue::names[character()])+"    /    "+string(items[g.wear(g.active)].name);
    characterPreview(x+9,542,60,60);
    if(!alive && mx>=x && mx<x+77 && my>=533 && my<611 && click)show(Closet);
    ui.text(x+83,545,kg(g.weight())+"      /      "+to_string(g.capacity()-g.cargo())+" FREE CARGO SLOTS",14,mint);
    ui.text(x+83,574,line,std::min(15.f,(w-97)/std::max(.01f,ui.measure(line,1))),gray);
}
} // namespace dc
