#include "app.hpp"
#include "raid-clock.hpp"
#include "field-guide.hpp"
#include <cstdio>

namespace dc {
namespace {
using std::to_string;
constexpr Color paper{.057f,.088f,.119f}, chalk{.89f,.91f,.82f};
string damageText(float amount) {
    char value[24];
    if(amount>0 && amount<.05f)return "<0.1";
    std::snprintf(value,sizeof(value),"%.1f",double(amount));
    string s(value);
    if (s.size()>2 && s.substr(s.size()-2)==".0")s.resize(s.size()-2);
    return s;
}
void rowDamage(Ui &ui,const Report &r,int i,float x,float y,float width) {
    if(!r.total(i)) {
        ui.text(x,y+14,"-",15,gray);
        return;
    }
    // Wrap whole cause/value pairs. The common case is a single large line.
    // Dense records can occupy three lines without hiding a single source.
    float size=16;
    int rows=1;
    const float gap=14;
    for(;;) {
        rows=1;
        float line=0;
        for (int j=0;j<harmCount;j++) if(r.loss[i][j]>0) {
            float w=ui.measure(harmNames[j],size)+6+ui.measure(damageText(r.loss[i][j]),size);
            if (line && line+w>width) {line=0;++rows;}
            line+=w+gap;
        }
        if (rows*(size+2)<=44 || size<=10)break;
        --size;
    }
    float pos=x, top=y+(46-rows*(size+2))*.5f;
    for(int j=0;j<harmCount;++j) {
        const float loss=r.loss[i][j];
        if (!loss)continue;
        const string label=harmNames[j], value=damageText(loss);
        const bool bleed=j==int(Harm::Light) || j==int(Harm::Heavy);
        float name=ui.measure(label,size), val=ui.measure(value,size);
        if (pos>x && pos+name+6+val>x+width) {top+=size+2;pos=x;}
        ui.text(pos,top,label,size,bleed ? orange:gray);
        ui.text(pos+name+6,top,value,size,chalk);
        pos+=name+6+val+gap;
    }
}
}

void App::debrief() {
    const auto &r=game.reports[id];
    if (alive || r.outcome==End::Live) {show(alive ? Raid : Base);return;}
    const bool ok=r.outcome==End::Extracted;
    const Color tint=ok?mint:orange;
    const float span=std::min(1290.f,ui.w-std::min(104.f,ui.w*.08f));
    const float x=(ui.w-span)*.5f, end=x+span;
    const bool slim=span<780;
    const float art=slim?0:std::min(263.f,span*.239f);
    const float table=x+(slim?0:art+28);
    const float countWidth=end-table;
    auto &b=pack();
    ui.rect(0,0,ui.w,720,{.013f,.021f,.043f},.9f);
    for(int j=0;j<3;j++)ui.rect(x+j*7,32,4,18,tint);
    ui.text(x+33,33,"DEAD CURRENT    /    RAID REPORT",15,white);
    ui.text(end,33,districts[r.district].name,16,mint,1);
    const int hunted=r.huntTotal();
    if(hunted && button(x+(span-226)*.5f,23,226,showHunts?"H    /    INJURIES":
        "H    /    "+to_string(hunted)+(hunted==1?" HORROR KILL":" HORROR KILLS"),showHunts,34))
        showHunts=!showHunts;
    ui.rect(x,68,span,1,steel);
    const string outcome=ok?"EXTRACTED":r.outcome==End::Consumed?"SWALLOWED":r.outcome==End::Killed?"KILLED IN RAID":
                       r.outcome==End::TimedOut?"OUT OF TIME":"ABANDONED";
    const float stats=std::min(565.f,span*.51f);
    const float title=std::min(64.f,(span-stats-16)/ui.measure(outcome,1));
    ui.text(x+2,119-title*.47f,outcome,title,{.031f,.28f,.34f});
    ui.text(x,117-title*.47f,outcome,title,tint);
    auto stat=[&](int n,const string &title,string value,Color c) {
        float right=end-stats*(3-n)/4;
        ui.text(right,91,title,std::min(13.f,(stats*.25f-4)/ui.measure(title,1)),gray,1);
        ui.text(right,114,value,slim?20:27,c,1);
    };
    stat(0,"RAID TIME",RaidClock::digits(r.duration/RaidClock::rate),white);
    stat(1,"TAKEDOWNS",to_string(b.kills),white);
    stat(2,"DAMAGE",damageText(r.total()),r.total()>0 ? chalk : mint);
    stat(3,"BLEED LOSS",damageText(r.bleeds()),r.bleeds()>0 ? orange:white);
    if (!slim) {
        const float top=172, height=363;
        ui.rect(x,top,art,height,paper);
        for(int i=0;i<height;i+=4) {
            const float shade=1.f-std::abs(i/height-.5f)*2;
            ui.rect(x,top+i,art,4,tint,shade*.121f);
        }
        characterPreview(x,top,art,height,true);
        ui.rect(x,top,art,3,tint);
        ui.rect(x,535,art,60,ink,.96f);
        ui.text(x+13,544,"RAID VOICE",12,gray);
        ui.text(x+13,563,dialogue::names[r.role],20,white);
    }
    if(showHunts && hunted) {
        const float w=(countWidth-10)*.5f;
        for(int band=0;band<2;band++) {
            float left=table+band*(w+10);
            ui.rect(left,172,w,39,{.091f,.151f,.17f});
            ui.text(left+13,184,"HORROR",13,mint);
            ui.text(left+w-101,184,"RAID",13,mint,1);
            ui.text(left+w-13,184,"LIFETIME",13,mint,1);
        }
        int index=0;
        for(const auto &entry:bestiary::reports) {
            if(entry.kind==HorrorKind::Count)continue;
            const auto n=int(entry.kind);
            const int kills=r.horrorKills[n];
            const auto lifetime=std::to_string(user().horrorKills[n]);
            float left=table+(index/7)*(w+10), y=211+(index%7)*50;
            ui.rect(left,y,w,49,paper,kills?.99f:.63f);
            if(kills)ui.rect(left,y,3,49,orange);
            ui.text(left+13,y+16,entry.subject,std::min(17.f,(w-154)/ui.measure(entry.subject,1)),kills?white:gray);
            ui.text(left+w-101,y+15,kills?to_string(kills):"-",17,kills?mint:gray,1);
            ui.text(left+w-13,y+16,lifetime,std::min(16.f,69/ui.measure(lifetime,1)),kills?chalk:gray,1);
            ++index;
        }
        const string note="Personal kills count even if you lose the raid or find no parts.";
        ui.text(table,577,note,std::min(15.f,countWidth/ui.measure(note,1)),gray);
    } else {
        const float rowWidth=std::min(159.f,countWidth*.24f);
        const float col=table+rowWidth, nameX=table+15;
        ui.rect(table,172,countWidth,39,{.091f,.151f,.17f});
        ui.text(nameX,184,"BODY PART",13,mint);
        ui.text(col,184,"DAMAGE TYPE",13,mint);
        ui.text(end-14,184,"TOTAL",13,mint,1);
        const bool systemic=r.total(zoneCount)>0;
        const float rowH=systemic?48:54.86f;
        for(int i=0;i<zoneCount+int(systemic);i++) {
            float y=211+rowH*i;
            float value=r.total(i);
            Color tone=value>0 ? chalk:gray;
            ui.rect(table,y,countWidth,rowH-1,paper,i%2?.77f:.96f);
            if(value>0) ui.rect(table,y,3,rowH-1,orange,.8f);
            ui.text(nameX,y+(rowH-18)*.5f,i==zoneCount?"Whole body":zoneNames[i],slim?14:17,tone);
            rowDamage(ui,r,i,col,y+(rowH-46)*.5f,end-76-col);
            ui.text(end-14,y+(rowH-19)*.5f,damageText(value),18,value?white:gray,1);
        }
    }
    ui.rect(x,618,span,1,steel);
    const float space=span-(span>735 && ok && b.completed?516:span>590?381:211);
    string status=ok ? to_string(b.recovered)+(b.recovered==1?" item moved to stash":" items moved to stash") : "Carried kit lost";
    if (r.credits) {
        const string cr=to_string(r.credits)+(ok?" CR recovered":" CR lost");
        status=space<310 || (ok && !b.recovered) ? cr : cr+"    /    "+status;
    }
    ui.text(x,642,status,std::min(17.f,space/std::max(1.f,ui.measure(status,1))),tint);
    const auto latest=user().wardrobe.latest;
    if(ok && latest) {
        const string unlocked=string("W   /   Unlocked ")+wear::catalogue[latest>>4].pieces[wear::partOf(latest)];
        ui.text(x,667,unlocked,std::min(15.f,space/std::max(1.f,ui.measure(unlocked,1))),mint);
        if(click && mx>=x && mx<x+space && my>=663 && my<692) {
            show(Closet);
            return;
        }
    } else ui.text(x,668,ok ? b.completed ? "Delivery ready at traders" : "Equipped gear retained" :
            r.outcome==End::Consumed ? "Body and carried gear lost" : user().accepted ? "Active contracts retained" : "Stash retained",14,gray);
    if (button(end-193,641,193,"SAFEHOUSE  /  ENTER",true,46)) {show(Base);return;}
    if (span>590 && button(end-364,641,160,"GEAR + STASH",false,46)) {show(Pack);return;}
    if (span>735 && ok && b.completed && button(end-498,641,122,"TRADERS",false,46)) visit(recommended());
}
} // namespace dc
