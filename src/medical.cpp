#include "app.hpp"
namespace dc {
void App::triage() {
    using std::to_string;
    if (!alive) { show(Base); return; }
    const auto &h = pack().health;
    auto &gear = pack().gear;
    const float span=std::min(1176.f,ui.w-54.f), x=(ui.w-span)*.5f, end=x+span;
    const Color paper{.068f,.085f,.121f}, panel{.089f,.126f,.158f};
    ui.rect(0,0,ui.w,720,{.019f,.026f,.055f},.93f);
    ui.rect(0,0,ui.w,78,ink);
    ui.rect(x,76,span,1,steel);
    ui.text(x,22,"FIELD HEALTH",28,white);
    if (button(end-337,17,148,"TAB   FIELD KIT",false,42)) {show(Pack);return;}
    if (button(end-177,17,177,"X   RESUME RAID",true,42)) {show(Raid);return;}
    const float imageWidth=308, rowX=x+332, supplies=end-std::min(358.f,span*.317f);
    const float width=supplies-rowX-24;
    ui.text(x,98,string("01    /    ")+dialogue::names[character()],15,mint);
    ui.text(rowX,98,"02    /    BODY REGION",15,mint);
    ui.text(supplies,98,"03    /    TREATMENT",15,mint);
    ui.rect(x,128,imageWidth,462,ink);
    if (!ui.plate(dialogue::plate(character()),0,x,128,imageWidth,462))
        ui.portrait(dialogue::plate(character()),x+48,225,212,212);
    ui.rect(x,128,imageWidth,462,ink,.22f);
    // Anatomical left and right appear reversed on the facing portrait.
    const float markers[zoneCount][2]={{.486f,.112f},{.457f,.261f},{.484f,.397f},{.667f,.449f},
                                      {.303f,.328f},{.515f,.765f},{.324f,.789f}};
    for (int i=0;i<zoneCount;++i) {
        const Zone z=zoneAt(i);
        float y=128+i*67.f, px=x+markers[i][0]*imageWidth,py=128+markers[i][1]*462;
        bool hot=Bounds{rowX,y,width,60}.hit(mx,my) || Bounds{px-16,py-16,32,32}.hit(mx,my);
        if (hot && click) {
            click=false;
            focusZone=focusZone==z ? Zone::Auto : z;
        }
        bool active=focusZone==z, heavy=h.bleed[i]==Bleed::Heavy, light=h.bleed[i]==Bleed::Light;
        bool damaged=h.hp[i]<zoneMax[i];
        Color tone=!h.hp[i] || h.fractured(z) ? pink : heavy ? orange : light ? gold : damaged ? white : mint;
        if (active || hot) ui.rect(px-13,py-13,26,26,tone,.8f);
        ui.rect(px-10,py-10,20,20,ink,.96f);
        ui.rect(px-6,py-6,12,12,tone,heavy ? .79f+.2f*std::sin(v.time*5) : 1);
        ui.rect(rowX,y,width,60,active || hot ? panel : paper,.98f);
        if (active) ui.rect(rowX,y,4,60,tone);
        ui.text(rowX+15,y+10,zoneNames[i],18);
        const string hpText=to_string(h.hp[i])+" / "+to_string(zoneMax[i]);
        int slot=armourSlot(gear.wear(Body),z);
        if (slot>=0 && gear.wear(slot)!=None) {
            const int left=gear.condition(slot);
            string plate=left ? to_string(left)+"%" : "BROKEN";
            if (width>330) plate=string(items[gear.wear(slot)].name)+"  "+plate;
            ui.text(rowX+width-27-ui.measure(hpText,17),y+12,plate,12,left<=25?pink:left<60?orange:gray,1);
        }
        ui.text(rowX+width-15,y+10,hpText,17,tone,1);
        const char *label=heavy?"HEAVY BLEED":light?"LIGHT BLEED":h.impaired(z)?"IMPAIRED":damaged?"INJURED":"STABLE";
        const string tag=!h.hp[i] || h.fractured(z) ? string(!h.hp[i]?"DISABLED":"FRACTURE")+(heavy?"  +  HEAVY":light?"  +  LIGHT":"") : label;
        ui.text(rowX+width-15,y+35,tag,12,tone,1);
        float bar=std::max(4.f,width-48-ui.measure(tag,12));
        ui.rect(rowX+16,y+40,bar,5,steel);
        ui.rect(rowX+16,y+40,bar*h.hp[i]/zoneMax[i],5,tone);
    }
    ui.rect(x,590,imageWidth,48,paper);
    ui.text(x+13,604,"VITALITY",15,gray);
    ui.text(x+imageWidth-14,600,to_string(h.total())+" / "+to_string(maxHealth),22,white,1);
    ui.rect(x,636,imageWidth,4,steel);
    ui.rect(x,636,imageWidth*float(h.total())/maxHealth,4,h.bleeding()?orange:mint);
    ui.text(rowX,611,focusZone==Zone::Auto ? "Select a region or leave on auto." : "Select again to return to auto.",15,gray);
    const float sw=end-supplies;
    bool automatic=focusZone==Zone::Auto;
    ui.text(supplies,136,automatic?"Auto select":zoneNames[zoneIndex(focusZone)],22);
    if (button(end-94,128,94,"AUTO",automatic,38)) focusZone=Zone::Auto;
    Item available[]={Bandage,Trauma,Patch};
    const char *effects[]={"Stop light bleed   +12","Bleed + fracture   +70","Heal only   +40"};
    for (int j=0;j<3;j++) {
        const Item k=available[j];
        const int n=gear.count(k);
        float y=181+108.f*j;
        const Zone chosen=focusZone==Zone::Auto ? h.choose(k) : focusZone;
        bool can=n && h.canTreat(k,chosen);
        bool pressure=k==Bandage && chosen!=Zone::Auto && h.bleed[zoneIndex(chosen)]==Bleed::Heavy;
        bool disabled=chosen!=Zone::Auto && !h.hp[zoneIndex(chosen)];
        bool over=Bounds{supplies,y,sw,99}.hit(mx,my);
        ui.rect(supplies,y,sw,99,can&&over ? panel : paper);
        ui.icon(k,supplies+10,y+12,76,75,false,n?1:.34f);
        float tx=supplies+99;
        ui.text(tx,y+11,items[k].name,17,n?white:gray);
        ui.text(end-13,y+12,"x"+to_string(n),15,n?white:gray,1);
        const string effect=pressure?"Heavy to light":disabled && k==Trauma?"Restore to 15 HP":
                            disabled && k==Bandage?"Stop light bleed":effects[j];
        ui.text(tx,y+36,effect,std::min(14.f,(sw-110)/ui.measure(effect,1)),gray);
        const string action=!n?"NONE CARRIED":!can?(disabled?"TRAUMA KIT NEEDED":"NO EFFECT"):
            string("USE   /   ")+zoneNames[zoneIndex(chosen)];
        ui.text(tx,y+65,action,std::min(14.f,(sw-110)/ui.measure(action,1)),can?mint:gray);
        ui.rect(tx,y+88,sw-113,1,can?mint:steel,can?.85f:.5f);
        if (click && over) {
            click=false;
            if (can) command(Action::Use,k,int(focusZone));
            else notify(!n?"Supply not carried":disabled?"Trauma kit restores a disabled region":"No effect on this region");
        }
    }
    ui.rect(supplies,511,sw,129,paper);
    bool loss=h.bleeding();
    ui.text(supplies+15,524,loss?"BLOOD LOSS":"NO ACTIVE BLEEDING",16,loss?orange:mint);
    string count=to_string(h.wounds(Bleed::Light))+" light    /    "+to_string(h.wounds(Bleed::Heavy))+" heavy";
    ui.text(supplies+15,551,count,15);
    int drain=h.wounds(Bleed::Light)+bleedPeriod(Bleed::Light)/bleedPeriod(Bleed::Heavy)*h.wounds(Bleed::Heavy);
    bool poisoned=pack().venom>0;
    ui.text(supplies+15,577,poisoned?"VENIN POISON":loss?"Losing "+to_string(drain)+" vitality every 2 s":
            pack().slick?"Slowed by bile":"Vitality is stable",14,loss||poisoned?orange:gray);
    const char *effect=h.legs()?"Jumping costs HP while limping":h.breaks?"Trauma kit stabilises a fracture":h.arms()?"Arm injury affects aim and reload":
        h.impaired(Zone::Abdomen)?"Food and water drain faster":"Head and chest are vital";
    if (poisoned) {
        if (pack().gear.count(Antiserum)) {
            if (button(supplies+15,599,sw-30,"USE ANTISERUM",true,31)) command(Action::Use,Antiserum);
        } else ui.text(supplies+15,603,"No antiserum in kit",14,pink);
    } else ui.text(supplies+15,603,effect,14,gray);
    ui.rect(x,659,span,1,steel);
    ui.text(x,678,"4 - 0   Quick use on selected region",15,gray);
    ui.text(end,677,"The raid continues while you treat injuries.",15,orange,1);
}
namespace {
// Snap the same ink shapes to the HUD grid at any output resolution.
void sign(Ui &ui,float x,float y,Color color,int art) {
    static constexpr const char *drop[]={
        "    #    ","    #    ","   ###   ","   ###   ","  #####  ","  #####  ",
        " ####### "," ## #### "," ## #### "," ####### ","  #####  ","   ###   "};
    static constexpr const char *crack[]={
        "  # #    "," #####   ","  ###    ","  ###  ##"," ### ##  ","  #      ",
        "      #  ","  ## ### ","##  ###  ","    ###  ","   ##### ","    # #  "};
    static constexpr const char *hurt[]={
        "         ","   ###   ","   ###   ","   ###   ","#########","#########",
        "#########","   ###   ","   ###   ","   ###   ","         ","         "};
    const auto pattern=art==2?crack:art==3?hurt:drop;
    for(int j=0;j<12;j++) for(int k=0;k<9;) {
        if (pattern[j][k]==' ') {++k;continue;}
        int start=k;
        while(k<9 && pattern[j][k]=='#')++k;
        ui.rect(x+start*2,y+2*j,(k-start)*2,2,color);
    }
}
}
float App::injuryHud() {
    const auto &h=pack().health;
    float y=541;
    auto badge=[&](int icon,const char *title,const string &zones,Color tone) {
        if(zones.empty())return;
        y-=43;
        ui.rect(30,y,273,39,{.035f,.039f,.074f},.92f);
        ui.rect(30,y,3,39,tone);
        sign(ui,42,y+7,tone,icon);
        if(icon==1) {
            ui.rect(61,y+20,2,10,tone);
            ui.rect(65,y+16,2,10,tone);
        }
        ui.text(75,y+5,title,14,tone);
        ui.text(75,y+22,zones,std::min(12.f,214.f/ui.measure(zones,1)),white);
        ui.text(290,y+6,"X",13,gray,1);
    };
    auto zones=[&](int code) {
        static constexpr const char *parts[]={"Head","Chest","Abd.","L arm","R arm","L leg","R leg"};
        string list;
        for(int j=0;j<zoneCount;j++) {
            bool visible=code==0 ? h.bleed[j]==Bleed::Light : code==1 ? h.bleed[j]==Bleed::Heavy :
                         code==2 ? h.hp[j] && h.fractured(zoneAt(j)) : code==4 ? !h.hp[j] :
                         code==5 ? j<2 && h.impaired(zoneAt(j)) : j>=2 && h.severity(zoneAt(j))==1;
            if (!visible)continue;
            if(!list.empty())list+="  /  ";
            list+=parts[j];
        }
        return list;
    };
    badge(3,"IMPAIRED",zones(3),gray);
    badge(2,"FRACTURE",zones(2),{1,.84f,.53f});
    badge(2,"DISABLED",zones(4),pink);
    badge(1,"VITAL REGION LOW",zones(5),orange);
    badge(0,"LIGHT BLEED",zones(0),orange);
    badge(1,"HEAVY BLEED",zones(1),{1,.21f,.23f});
    return y-22;
}
} // namespace dc
