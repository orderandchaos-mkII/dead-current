#include "app.hpp"
#include "ui-ink.hpp"
#include "wardrobe-palette.hpp"
#include <cctype>

namespace dc {
namespace {
using drawing::Point;
using std::to_string;
constexpr Color canvas{.023f,.043f,.065f},tile{.048f,.084f,.113f},ice{.82f,.925f,.882f};
constexpr Color tier[]{gray,mint,mint,{.502f,.872f,.49f},{.501f,.716f,1.f},{.501f,.716f,1.f},orange};
struct Layout {
    float pad,col,edge,span,gap,x,w,right;
    explicit Layout(float width) {
        pad=clamp(width*.031f,14.f,57.f);
        col=std::min(318.f,.238f*width);
        span=std::min(395.f,.283f*width);
        gap=std::min(23.f,.014f*width);
        edge=width-pad;
        right=edge-span;
        x=pad+col+gap;
        w=right-gap-x;
    }
    bool viewer(int mx,int my) const {return mx>=x && mx<x+w && my>=82 && my<582;}
};
string upper(string s) {
    for(auto &c:s)c=char(std::toupper((unsigned char)c));
    return s;
}
void glyph(Ui &ui,float x,float y,int part,Color tint) {
    drawing::Strokes pen(ui);
    auto line=[&](std::initializer_list<Point> path) {
        auto a=*path.begin();
        for(auto b:path) {
            pen.stroke({x+a.x,y+a.y},{x+b.x,y+b.y},1.63f,tint);
            a=b;
        }
    };
    switch(part) {
    case wear::Hat:
        line({{0,15},{2,7},{8,4},{14,5},{18,12},{24,15},{16,17},{11,15},{0,15}});
        line({{7,5},{11,9},{11,15},{18,12}});
        break;
    case wear::Helmet:
        line({{2,16},{2,9},{6,4},{15,3},{20,7},{22,13},{13,13},{10,19},{6,19},{6,16},{2,16}});
        line({{2,12},{8,12},{10,9},{21,9}});
        break;
    case wear::Goggles:
        line({{0,8},{6,6},{17,6},{24,8},{22,16},{16,17},{12,13},{8,17},{2,16},{0,8}});
        line({{5,10},{10,10}});line({{14,10},{19,10}});
        break;
    case wear::Mask:
        line({{2,4},{12,8},{22,4},{20,15},{12,21},{4,15},{2,4}});
        line({{8,11},{16,11},{16,15},{12,17},{8,15},{8,11}});
        break;
    case wear::Jacket:case wear::Coat:
        line({{5,16},{1,15},{3,6},{9,3},{12,7},{15,3},{21,6},{23,15},{19,16}});
        line({{6,9},{5,19},{19,19},{18,9}});
        if(part==wear::Coat)line({{5,19},{4,23},{20,23},{19,19}});
        line({{12,8},{12,19}});
        break;
    case wear::Armour:
        line({{3,2},{8,2},{9,6},{15,6},{16,2},{21,2},{21,7},{19,10},{19,19},{12,21},{5,19},{5,10},{3,7},{3,2}});
        line({{8,10},{16,10},{16,16},{8,16},{8,10}});
        break;
    case wear::Rig:
        line({{4,13},{5,3},{8,3},{8,13}});line({{16,13},{16,3},{19,3},{20,13}});
        line({{2,13},{22,13},{22,19},{2,19},{2,13}});line({{9,13},{9,19}});line({{15,13},{15,19}});
        break;
    case wear::Boots:
        line({{4,3},{13,3},{13,10},{17,14},{22,15},{22,20},{4,20},{4,3}});
        line({{4,17},{21,17}});line({{9,7},{13,7}});line({{9,10},{13,10}});
        break;
    case wear::Trousers:
        line({{5,2},{19,2},{20,21},{14,21},{12,10},{10,21},{4,21},{5,2}});
        line({{5,6},{19,6}});line({{5,12},{8,12}});line({{16,12},{19,12}});
        break;
    }
}
void padlock(Ui &ui,float x,float y,Color c) {
    drawing::Strokes(ui).arc({x,y-2},4,270,180,1.62f,c);
    ui.rect(x-5,y-1,10,8,c);
    ui.rect(x-1,y+1,2,4,canvas);
}
}
// The two hypothetical loadouts are explicit previews. Selecting a hat,
// changing colour or applying a collection never takes off real equipment.
Actor App::fittedActor(const wear::Outfit &look,int mode) {
    const auto &kit=equipment();
    Actor a{};
    a.hp=maxHealth;
    a.dress(casting,look,mode==2?None:mode==1 && kit.wear(Head)==None?Shell:kit.wear(Head),
            mode?mode==1:kit.wear(Body)!=None,mode?mode==1:kit.wear(Rig)!=None,
            !mode && kit.wear(Backpack)!=None);
    a.swing.grip=Grip::Fists;
    return a;
}
void App::saveLook() {
    if(page!=Closet || alive)return;
    if(!user().wardrobe.permits(fitting.look)) {
        notify("Preview only. Remove locked pieces to save.");
        return;
    }
    Command c{Action::Dress,casting};
    c.outfit=fitting.look;
    if(!dispatch(c))return;
    show(fitting.from);
    if(!online)notify(string(dialogue::names[casting])+"    /    Outfit saved");
}
void App::dressEvent(const SDL_Event &e) {
    auto &f=fitting;
    auto &look=f.look;
    if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button==SDL_BUTTON_LEFT) {
        f.drag=Layout(ui.w).viewer(mx,my);
        click=!f.drag;
    }
    if(e.type==SDL_EVENT_MOUSE_BUTTON_UP && e.button.button==SDL_BUTTON_LEFT)f.drag=false;
    if(e.type==SDL_EVENT_MOUSE_MOTION && f.drag)f.yaw=std::remainder(f.yaw+.011f*e.motion.xrel,2*pi);
    if(e.type==SDL_EVENT_MOUSE_WHEEL && e.wheel.y)f.close=e.wheel.y>0;
    if(e.type!=SDL_EVENT_KEY_DOWN || e.key.repeat)return;
    auto code=e.key.scancode;
    int slot=f.part,which=look.line(slot);
    switch(code) {
    case SDL_SCANCODE_ESCAPE:show(f.from);return;
    case SDL_SCANCODE_KP_ENTER:case SDL_SCANCODE_RETURN:saveLook();return;
    case SDL_SCANCODE_UP:case SDL_SCANCODE_DOWN:
        f.part=(slot+(code==SDL_SCANCODE_UP?-1:1)+wear::Parts)%wear::Parts;
        break;
    case SDL_SCANCODE_LEFT:case SDL_SCANCODE_RIGHT:
        look.set(slot,(which+(code==SDL_SCANCODE_LEFT?-1:1)+wear::Lines)%wear::Lines);
        break;
    case SDL_SCANCODE_A:case SDL_SCANCODE_D:f.yaw+=code==SDL_SCANCODE_A?-.51f:.51f;break;
    case SDL_SCANCODE_C:if(which)look.set(slot,which,(look.dye(slot)+1)%wear::Dyes);break;
    case SDL_SCANCODE_F:look.apply(which);break;
    case SDL_SCANCODE_TAB:f.mode=(f.mode+1)%3;break;
    case SDL_SCANCODE_Z:f.close=!f.close;break;
    case SDL_SCANCODE_BACKSPACE:look=user().wardrobe.looks[casting];f.mode=0;break;
    default:return;
    }
    chime();
}
void App::dressing() {
    const Layout l(ui.w);
    const auto &stock=user().wardrobe;
    auto &f=fitting;
    auto &look=f.look;
    const float right=l.right,span=l.span,edge=l.edge,left=l.pad,mid=l.x+l.w/2;
    auto over=[&](float x,float y,float w,float h) {return mx>=x && mx<x+w && my>=y && my<y+h;};
    auto pick=[&](bool hot) {
        if(!hot || !click)return false;
        click=false;chime();return true;
    };
    auto fit=[&](float x,float y,float w,const string &s,float em,Color c,float align=0) {
        ui.text(x,y,s,std::min(em,w/std::max(.01f,ui.measure(s,1))),c,align);
    };
    ui.rect(0,0,ui.w,720,canvas,.976f);
    for(int j=0;j<3;++j)ui.rect(left+j*7,27,4,26,orange);
    ui.text(left+33,22,"WARDROBE",33,white);
    ui.rect(left+206,27,1,26,steel);
    ui.portrait(dialogue::plate(casting),left+225,18,44,44);
    fit(left+282,27,right-left-293,upper(dialogue::names[casting]),23,mint);
    fit(edge,23,span,"COLLECTED    "+to_string(stock.count())+"  /  "+to_string(wear::total),16,ice,1);
    ui.rect(right,48,span,4,steel,.52f);
    ui.rect(right,48,span*stock.count()/wear::total,4,mint);
    ui.rect(left,69,edge-left,1,steel,.58f);

    drawing::Strokes pen(ui);
    const int mode=f.mode;
    const bool helmet=mode?mode==1:equipment().wear(Head)!=None;
    const bool plates=mode?mode==1:equipment().wear(Body)!=None;
    const bool rig=mode?mode==1:equipment().wear(Rig)!=None;
    auto hidden=[&](int i){return (i==wear::Hat && helmet) || (i==wear::Helmet && !helmet) ||
                                 (i==wear::Armour && !plates) || (i==wear::Rig && !rig);};
    // The item swatch shows the dye, the line drawing identifies the slot.
    for(int i=0;i<wear::Parts;++i) {
        const float y=83+54*i,w=l.col;
        bool hot=over(left,y,w,51);
        if(pick(hot))f.part=i;
        const bool active=f.part==i;
        const int cut=look.line(i);
        const bool locked=cut && !stock.owns(wear::item(cut,i));
        const auto tint=active?mint:hot?white:gray;
        ui.rect(left,y,w,51,active?Color{.08f,.228f,.23f}:hot?steel:tile,hot && !active?.64f:.98f);
        if(active)ui.rect(left,y,3,51,mint);
        glyph(ui,left+15,y+13,i,tint);
        auto name=upper(wear::partNames[i]);
        if(i==wear::Hat)name="HAT + HOOD";
        if(hidden(i))name+=i==wear::Hat?"    /    STOWED":"    /    OFF";
        else if(i==wear::Helmet)name+=equipment().wear(Head)==Visor?"    /    VISOR":"    /    SHELL";
        fit(left+54,y+6,w-85,name,12.5f,tint);
        fit(left+54,y+23,w-85,wear::catalogue[cut].pieces[i],17,cut?ice:gray);
        if(locked)padlock(ui,left+w-18,y+25,orange);
        else if(cut)ui.rect(left+w-21,y+14,8,23,wear::dyed(look,i));
    }
    const int part=f.part;
    fit(right,86,span-89,part==wear::Hat?"HAT + HOOD":upper(wear::partNames[part]),24,ice);
    ui.text(edge,93,"STYLES",13,gray,1);
    for(int k=0;k<wear::Lines;++k) {
        const auto &line=wear::catalogue[k];
        const bool locked=k && !stock.owns(wear::item(k,part));
        const float y=122+52*k;
        const bool hot=over(right,y,span,48);
        if(pick(hot) && k!=look.line(part))look.set(part,k);
        const bool active=k==look.line(part);
        const Color c=active?mint:hot?white:gray;
        ui.rect(right,y,span,48,active?Color{.093f,.233f,.238f}:hot?steel:tile,hot && !active?.57f:1.f);
        if(active)ui.rect(right,y,3,48,mint);
        if(k) {
            const auto &p=wear::palettes[k];
            const float x=right+14;
            ui.rect(x,y+10,29,28,p.fabric);
            pen.quad({x,y+37},{x+29,y+13},{x+29,y+38},{x,y+38.01f},p.contrast);
            ui.rect(x,y+33,29,5,p.trim);
        } else glyph(ui,right+16,y+12,part,c);
        fit(right+56,y+5,span-86,line.pieces[part],17,active?white:ice);
        const string group=k?upper(line.name)+"   /   "+line.tier:"RAIDER ISSUE";
        fit(right+56,y+27,span-85,group,12.5f,k?tier[k]:gray);
        if(locked)padlock(ui,edge-18,y+23,active?orange:gray);
        else if(active) {
            pen.stroke({edge-26,y+23},{edge-21,y+28},2,mint);
            pen.stroke({edge-21,y+28},{edge-12,y+18},2,mint);
        }
    }
    const int cut=look.line(part);
    ui.text(right,499,"COLOUR",14,cut?ice:gray);
    fit(edge,498,span-77,cut?wear::dyeNames[look.dye(part)]:"Raider issue",15,cut?mint:gray,1);
    const float sw=(span+4)/wear::Dyes;
    for(int n=0;n<wear::Dyes;++n) {
        const float x=right+n*sw;
        const bool hot=cut && over(x,519,sw,38);
        if(pick(hot))look.set(part,cut,n);
        const bool selected=n==look.dye(part);
        if(cut && (selected || hot))ui.rect(x,521,sw-4,32,selected?mint:gray);
        ui.rect(x+2,523,sw-8,28,canvas);
        ui.rect(x+4,525,sw-12,24,wear::dye(cut,part,n),cut?1.f:.15f);
        if(!n)pen.stroke({x+5,547},{x+sw-9,527},2,white,cut?.87f:.25f);
    }
    int count=0;
    for(int i=0;i<wear::Parts;++i)if(stock.owns(wear::item(cut,i)))++count;
    const string label=cut?(count==wear::Parts?"WEAR SET":"TRY SET")+string("     /     ")+to_string(count)+" OF "+to_string(wear::Parts):"RESTORE ORIGINAL OUTFIT";
    if(button(right,573,span,label,false,47)) {look.apply(cut);chime();}

    // Dressing stage. Keep the silhouette free of labels and leave the
    // same physical scale while browsing a collection.
    const Color wash{.12f,.275f,.291f};
    for(int i=0;i<100;++i) {
        const float t=(i-49.5f)/50;
        ui.rect(l.x,82+i*5,l.w,5,wash,.78f-.65f*t*t);
    }
    for(int i=-8;i<=8;++i) {
        if(std::abs(i*46.f)<l.w/2)ui.rect(mid+46*i,82,1,500,ice,.052f);
        if(std::abs(i)<=5)ui.rect(l.x,332+46*i,l.w,1,ice,.055f);
    }
    for(int sign:{-1,1})for(int i=0;i<=40;++i) {
        const float x=sign<0?l.x+10:l.x+l.w-10;
        const float w=i%5?4:12;
        ui.rect(x-(sign>0?w:0),100+i*11.5f,w,1,mint,i%5?.24f:.6f);
    }
    if(!f.close)for(int i=0;i<22;++i) {
        const float v=1-i/22.f;
        ui.rect(mid-l.w*.274f*v,555-13*v,.548f*l.w*v,26*v,canvas,.11f);
    }
    if(scene.program) {
        auto a=fittedActor(look,mode);
        a.yaw=pi+f.yaw;
        ui.flush();
        scene.outfitPreview(a,v.time,f.close?part:-1,l.x,82,l.w,500);
    }
    // These controls only change the fitting. Game::appearance reads
    // the actual equipment when a raid begins.
    if(hidden(part)) {
        const string hint=part==wear::Hat?"HELMET ON    /    TAB TO VIEW HATS":
                                        "GEAR OFF    /    TAB TO TRY ON";
        ui.rect(l.x,552,l.w,30,canvas,.93f);
        fit(mid,560,l.w-26,hint,14,orange,.5f);
    }
    const float half=(l.w-5)*.5f;
    if(button(l.x,588,half,f.close?"Z    FULL VIEW":"Z    DETAIL",false,32))f.close=!f.close;
    const char *modes[]={"TAB    MY KIT","TAB    TRY ALL GEAR","TAB    CLOTHES ONLY"};
    if(button(l.x+half+5,588,half,modes[mode],false,32))f.mode=(mode+1)%3;

    ui.rect(left,634,edge-left,1,steel,.61f);
    if(button(left,649,109,"ESC    BACK",false,45)) {show(f.from);return;}
    if(button(left+115,649,105,"REVERT",false,45)) {look=stock.looks[casting];f.mode=0;chime();}
    const bool allowed=stock.permits(look);
    const float action=std::min(217.f,span),room=edge-left-action-258;
    if(!allowed) {
        fit(left+239,651,room,"PREVIEW    /    LOCKED PIECES",15,orange);
        fit(left+239,675,room,"Extract to collect a new piece. Revert to undo changes.",14,ice);
        if(button(edge-action,649,action,"REMOVE LOCKED",false,45)) {
            for(int i=0;i<wear::Parts;++i)if(look.line(i) && !stock.owns(wear::item(look.line(i),i)))
                look.codes[i]=stock.looks[casting].codes[i];
            chime();
        }
    } else {
        fit(left+239,652,room,"DRAG TO ROTATE     /     WHEEL TO ZOOM",14,mint);
        fit(left+239,675,room,online && !net.guestSave?"Guest storage unavailable. Changes last this session.":
            mode?"Fitting only. Your gear controls protection in raids.":
            stock.count()==wear::total?"Collection complete. Your styles survive every raid.":
            "Extract to unlock a piece. Keep it even if you die.",14,ice);
        if(button(edge-action,649,action,"ENTER    SAVE LOOK",true,45))saveLook();
    }
}
} // namespace dc
