#include "app.hpp"
#include "raid-clock.hpp"

namespace dc {
namespace {
// A small block-printed sand timer, drawn from the existing UI atlas.
void hourglass(Ui &ui,float x,float y,Color pigment) {
    for(int edge:{0,18}) ui.rect(x,y+edge,18,2,pigment);
    for(int i=0;i<4;++i) {
        for(int side:{0,1}) {
            float u=x+(side ? 14-2*i : 2+2*i);
            ui.rect(u,y+2+2*i,2,2,pigment);
            ui.rect(u,y+16-2*i,2,2,pigment);
        }
    }
    ui.rect(x+6,y+4,6,2,pigment);
    ui.rect(x+8,y+6,2,2,pigment);
    ui.rect(x+8,y+12,2,2,pigment);
    ui.rect(x+6,y+16,6,2,pigment);
}
}

// The corner instrument and the menu strip use the same deadline. On the
// last half minute only the edge pulses. The figures never flash or move.
void App::raidClock() {
    const RaidClock clock(game.time);
    const bool field=page==Raid;
    const Color accent=clock.urgent()?orange:mint;
    float width=field ? 288.f : 238.f;
    float x=ui.w-(field?31:52)-width;
    const float y=field?23:15;
    if (page==Pack) {
        const InventoryLayout kit(ui.w);
        const float start=kit.left+340, end=kit.end-443;
        width=clamp(end-start,123.f,width);
        x=start+std::max(0.f,(end-start-width)*.5f);
    } else if (page==Triage) {
        x=std::max(27.f,(ui.w-1176.f)*.5f)+224;
    }
    const bool narrow=width<224;
    const float height=field?56:46;
    const auto start=ui.data.size();
    const float flash=clock.finalSeconds() ? 1.f-.52f*(clock.left%RaidClock::rate)/RaidClock::rate : 1.f;
    ui.rect(x,y,width,height,ink,.88f);
    ui.rect(x,y,3,height,accent,flash);
    const float face=field?34:29;
    const float inset=field?15:11;
    const float digits=x+width-inset;
    const float line=y+(field?23:22);
    if(!narrow) {
        if(clock.urgent()) {
            const float length=field?141:111;
            ui.rect(x+inset,line-13,length,26,orange);
            ui.text(x+inset+length*.5f,line-8,!field&&clock.warning()?"2 MIN LEFT":"EXTRACT NOW",
                    field?17:15,ink,.5f);
        } else {
            hourglass(ui,x+inset,line-10,mint);
            ui.text(x+inset+28,line-8,"RAID TIME",field?16:14,mint);
        }
        ui.text(digits,line-face*.5f,clock.text(),face,clock.urgent()?white:mint,1);
    } else {
        ui.text(x+width*.5f,y+1,clock.urgent()?"EXTRACT NOW":"RAID TIME",12,accent,.5f);
        ui.text(x+width*.5f,y+13,clock.text(),26,white,.5f);
    }

    // One division per minute. The scale stays the same at the two-minute mark.
    constexpr int minutes=limit/(60*RaidClock::rate);
    const float rail=width-2*inset, barY=y+(field?45:42);
    const float part=(rail-3*(minutes-1))/minutes;
    const float left=clock.left/float(60*RaidClock::rate);
    for(int i=0;i<minutes;i++) {
        const float start=x+inset+i*(part+3);
        ui.rect(start,barY,part,2,steel);
        ui.rect(start,barY,part*clamp(left-i,0.f,1.f),2,accent);
    }
    if(!field)return;
    const auto rows=ui.data.size();
    if(showExits && watchHold>0) {
        const auto &exits=world(game.bits).exits;
        float row=y+height+4;
        // Only the two assignments and a pickup this player has called.
        // An open secret or a distant switch does not broadcast its position.
        for(int j=0;j<4;++j) {
            bool assigned=pack().exits&(1<<j);
            if(!assigned && !(pack().calling&game.bonuses()&(1<<j)))continue;
            int remaining=clock.left;
            if(!assigned && j==serviceExit(game.bits))
                remaining=std::min(remaining,game.conditions.serviceUntil-game.time);
            const Color tint=remaining<=30*RaidClock::rate ? orange : mint;
            ui.rect(x,row,width,36,ink,.92f);
            ui.rect(x,row,3,36,tint);
            ui.text(x+inset,row+8,exits[j].name,17,white);
            ui.text(digits,row+8,RaidClock::digits((remaining+RaidClock::rate-1)/RaidClock::rate),17,tint,1);
            row+=38;
        }
    }
    float fade=clamp(watchHold/.245f,0.f,1.f);
    for(size_t i=clock.urgent()?rows:start;i<ui.data.size();++i)ui.data[i].a*=fade;

    if(clock.warning()) {
        // The alert has its own row between the compass and interaction
        // messages, so a simultaneous pickup cannot displace the warning.
        const float mid=ui.w*.5f, top=73;
        const float progress=(RaidClock::alert-clock.left)/float(RaidClock::notice);
        ui.rect(mid-126,top,252,40,ink,.96f);
        ui.rect(mid-126,top,40,40,orange);
        ui.rect(mid-108,top+8,4,15,ink);
        ui.rect(mid-108,top+27,4,4,ink);
        ui.text(mid+20,top+9,"2 MINUTES LEFT",21,white,.5f);
        ui.rect(mid-86,top+38,212*(1-progress),2,orange);
    }
}
} // namespace dc
