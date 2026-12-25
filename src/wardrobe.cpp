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
    case wear::Face:
        line({{3,8},{6,3},{15,2},{20,6},{19,15},{14,21},{10,21},{5,16},{3,8}});
        line({{7,10},{10,11}});line({{14,11},{17,10}});line({{10,17},{14,17}});
        break;
    case wear::Hair:
        line({{5,18},{2,10},{5,7},{4,4},{10,5},{14,1},{15,4},{20,5},{22,10},{19,19},
              {17,10},{13,14},{13,9},{8,13},{8,10},{5,18}});
        break;
    case App::Fitting::Voice:
        for(int i=0;i<5;++i) {
            const float height=std::array<float,5>{3,7,10,4,6}[i];
            line({{2.f+i*5,12-height},{2.f+i*5,12+height}});
        }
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
    case wear::Collar:
        line({{3,5},{11,9},{21,5},{23,13},{13,20},{2,14},{3,5}});
        line({{3,9},{12,14},{22,9}});
        break;
    case wear::Armwear:
        line({{4,5},{13,2},{20,17},{11,22},{4,5}});
        line({{6,10},{15,6}});line({{8,15},{17,11}});
        break;
    case wear::BackTool:
        line({{4,4},{8,2},{19,21}});line({{6,21},{16,2},{21,5}});
        line({{2,17},{8,20}});line({{16,20},{21,17}});
        break;
    case wear::Accessory:
        line({{3,7},{17,7},{17,21},{3,21},{3,7}});line({{15,7},{20,1}});
        line({{6,11},{14,11}});line({{6,15},{10,15}});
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
constexpr int voice=App::Fitting::Voice;
constexpr int slots[]={wear::Face,wear::Hair,voice,wear::Hat,wear::Goggles,wear::Mask,wear::Collar,
                       wear::Jacket,wear::Armwear,wear::Accessory,wear::BackTool,wear::Trousers,wear::Boots};
constexpr int slotCount=std::size(slots);
constexpr const char *faces[]={"Wire","Lamplighter","Mire","Switchback","Linekeeper"};
constexpr const char *hair[]={"Crow cut","Copper coils","River bob","Summit spikes","Silver plait","Shaved"};
constexpr const char *collars[]={"Courier wrap","Cable cowl","Rain seal","Summit collar","Tram scarf","None"};
constexpr const char *extras[]={"None","Field radio","Line tester","Marsh lanterns","Transit pass"};
constexpr const char *tools[]={"None","Rescue rope","Signal aerial","Climbing poles","Landing net"};
constexpr const char *arms[]={"None","Courier armband","Cable wraps","Rescue bands","Tram prosthesis"};
constexpr const char *originals[wear::Parts][raiderCount]={
    {"Wire hood","Lamp hood","Sou'wester","Ear defenders"},
    {"Wire strip","Work lamps","Marsh visor","Summit goggles","Tram rounds"},
    {"Wire filter","Twin valves","Marsh canister"},
    {nullptr,"Cable jacket",nullptr,"Rescue shell","Tram jacket"},
    {"Courier greatcoat",nullptr,"Marsh oilskin"},
    {"Courier boots","Work boots","Marsh boots","Crag boots","Tram boots"},
    {"Courier trousers","Cable pants","Marsh leggings","Rescue cargos","Tram trousers"}
};
static_assert(std::size(tools)==wear::Tools && std::size(arms)==wear::ArmDetails);
static_assert(std::size(extras)==wear::Extras && std::size(faces)==raiderCount && std::size(hair)==raiderCount+1);
const char *nameOf(int slot,int value) {
    if(slot==voice)return dialogue::names[value];
    if(slot==wear::Face)return faces[value];
    if(slot==wear::Hair)return hair[value];
    if(slot==wear::Collar)return collars[value];
    if(slot==wear::Accessory)return extras[value];
    if(slot==wear::BackTool)return tools[value];
    if(slot==wear::Armwear)return arms[value];
    if(value==wear::Off)return "None";
    if(slot==wear::Hat && value==0)return "Garment hood";
    if(value>0 && value<wear::Lines)return wear::catalogue[value].pieces[slot];
    return originals[slot][value?value-wear::Classic:0];
}
const char *labelOf(int part) {
    return part==voice?"Voice":wear::outer(part)?"Outerwear":wear::partNames[part];
}
// An outerwear tab is a filter. Switching it never silently exchanges
// the item in the outfit. The first actual selection replaces the old cut.
struct StyleList {
    int ids[16]{},size=0,selected=-1;
    explicit StyleList(const App::Fitting &f) {
        const int part=f.part;
        int value=part==voice?f.voice:f.look.choice(part);
        if(wear::outer(part) && f.look.outerPart()!=part)value=-1;
        auto add=[&](int v) {
            if(v==value)selected=size;
            ids[size++]=v;
        };
        if(part>=wear::Parts) {
            const int n=part==wear::Accessory?int(wear::Extras):part==wear::BackTool?int(wear::Tools):
                        part==wear::Armwear?int(wear::ArmDetails):raiderCount+(part==wear::Hair || part==wear::Collar);
            for(int i=0;i<n;++i)add(i);
            return;
        }
        if(wear::classic(part,wear::Off))add(wear::Off);
        if(part!=wear::Jacket)add(0);
        for(int i=wear::Classic;i<wear::Classic+raiderCount;++i)if(wear::classic(part,i))add(i);
        for(int i=1;i<wear::Lines;++i)add(i);
    }
};
void choose(App::Fitting &f,int id) {
    if(f.part==voice)f.voice=id;
    else {
        if(wear::outer(f.part))f.look.codes[wear::Jacket]=f.look.codes[wear::Coat]=0;
        f.look.set(f.part,id);
    }
}
int collectionLine(const App::Fitting &f) {
    if(f.part>=wear::Parts || (wear::outer(f.part) && f.look.outerPart()!=f.part))return 0;
    return f.look.line(f.part);
}
void previewSet(App::Fitting &f) {
    const int line=collectionLine(f);
    if(line)f.look.apply(line,wear::outer(f.part)?f.part:f.look.outerPart());
}
void stripLocked(App::Fitting &f,const wear::Wardrobe &stock) {
    for(int i=0;i<wear::Parts;++i) {
        if(!f.look.line(i) || stock.owns(wear::item(f.look.line(i),i)))continue;
        if(wear::outer(i)) {
            f.look.codes[wear::Jacket]=stock.look.codes[wear::Jacket];
            f.look.codes[wear::Coat]=stock.look.codes[wear::Coat];
            if(wear::outer(f.part))f.part=f.look.outerPart();
        } else f.look.codes[i]=stock.look.codes[i];
    }
}
}
Actor App::fittedActor() const {
    Actor a{};
    a.hp=maxHealth;
    a.dress(fitting.voice,fitting.look);
    a.swing.grip=Grip::Fists;
    return a;
}
// Outside the editor, show the live silhouette including found gear.
void App::characterPreview(float x,float y,float w,float h,bool full,float turn) {
    if(!scene.program)return;
    Actor actor{};
    actor.hp=maxHealth;
    const auto &style=user().wardrobe;
    if(alive) {
        actor.outfit=me().outfit;
        actor.look=me().look&~8;
        actor.fit=me().fit;
    } else actor.dress(style.voice,style.look,equipment().worn);
    actor.swing.grip=Grip::Fists;
    actor.yaw=pi+turn;
    ui.flush();
    scene.outfitPreview(actor,v.time,full?-1:int(wear::Face),x,y,w,h);
}
void App::saveLook() {
    if(page!=Closet || alive)return;
    if(!user().wardrobe.permits(fitting.look)) {
        notify("Preview only. Remove locked pieces to save.");
        return;
    }
    if(!dispatch(Command::dress(fitting.voice,fitting.look)))return;
    show(fitting.from);
    if(!online)notify("Character saved");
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
    const bool scroll=e.type==SDL_EVENT_MOUSE_WHEEL && e.wheel.y;
    if(scroll && f.part==voice && my>=370 && mx>=Layout(ui.w).right) {
        cycleLine(f.voice,std::clamp((my-370)/79,0,2),e.wheel.y<0?1:-1);
        return;
    }
    if(scroll)f.zoom()=e.wheel.y>0;
    if(e.type!=SDL_EVENT_KEY_DOWN || e.key.repeat)return;
    auto code=e.key.scancode;
    int slot=f.part;
    if(code>=SDL_SCANCODE_1 && code<=SDL_SCANCODE_3) {
        f.part=voice;
        audition(code-SDL_SCANCODE_1);return;
    }
    switch(code) {
    case SDL_SCANCODE_ESCAPE:show(f.from);return;
    case SDL_SCANCODE_KP_ENTER:case SDL_SCANCODE_RETURN:saveLook();return;
    case SDL_SCANCODE_UP:case SDL_SCANCODE_DOWN: {
        if(slot==voice)audition(-1);
        const int active=wear::outer(slot)?int(wear::Jacket):slot;
        const int row=int(std::find(std::begin(slots),std::end(slots),active)-slots);
        f.part=slots[(row+(code==SDL_SCANCODE_UP?-1:1)+slotCount)%slotCount];
        if(f.part==wear::Jacket)f.part=look.outerPart();
        break;
    }
    case SDL_SCANCODE_LEFT:case SDL_SCANCODE_RIGHT: {
        const StyleList list(f);
        const int step=code==SDL_SCANCODE_LEFT?-1:1;
        const int pos=list.selected<0?(step>0?0:list.size-1):(list.selected+step+list.size)%list.size;
        if(slot==voice)audition(-1);
        choose(f,list.ids[pos]);
        break;
    }
    case SDL_SCANCODE_A:case SDL_SCANCODE_D:f.yaw+=code==SDL_SCANCODE_A?-.51f:.51f;break;
    case SDL_SCANCODE_C:if(const int line=collectionLine(f))look.set(slot,line,(look.dye(slot)+1)%wear::Dyes);break;
    case SDL_SCANCODE_F:previewSet(f);break;
    case SDL_SCANCODE_TAB:
        if(wear::outer(slot))f.part=slot==wear::Jacket?wear::Coat:wear::Jacket;
        else if(slot==voice)cycleLine(f.voice,previewLane,1,true);
        break;
    case SDL_SCANCODE_LEFTBRACKET:case SDL_SCANCODE_RIGHTBRACKET:
        if(slot==voice)cycleLine(f.voice,previewLane,code==SDL_SCANCODE_LEFTBRACKET?-1:1);
        break;
    case SDL_SCANCODE_U:look.uncover();break;
    case SDL_SCANCODE_Z:f.zoom()=!f.zoom();break;
    case SDL_SCANCODE_BACKSPACE:audition(-1);f.open(user().wardrobe);break;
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
    ui.text(left+33,22,"CHARACTER",33,white);
    ui.rect(left+227,27,1,26,steel);
    fit(left+249,32,right-left-257,"APPEARANCE    /    VOICE",16,mint);
    fit(edge,23,span,"COLLECTED    "+to_string(stock.count())+"  /  "+to_string(wear::total),16,ice,1);
    ui.rect(right,48,span,4,steel,.52f);
    ui.rect(right,48,span*stock.count()/wear::total,4,mint);
    ui.rect(left,69,edge-left,1,steel,.58f);

    drawing::Strokes pen(ui);
    for(int row=0;row<slotCount;++row) {
        int i=slots[row];
        if(wear::outer(i))i=look.outerPart();
        constexpr float step=539.f/slotCount,height=step-2;
        const float y=83+step*row,w=l.col;
        const bool hot=over(left,y,w,height);
        if(pick(hot)) {
            if(f.part==voice && i!=voice)audition(-1);
            f.part=i;
        }
        const bool active=f.part==i || (wear::outer(i) && wear::outer(f.part));
        const int cut=i<wear::Parts?look.line(i):0;
        const bool locked=cut && !stock.owns(wear::item(cut,i));
        const auto tint=active?mint:hot?white:gray;
        ui.rect(left,y,w,height,active?Color{.08f,.228f,.23f}:hot?steel:tile,hot && !active?.64f:.98f);
        if(active)ui.rect(left,y,3,height,mint);
        glyph(ui,left+14,y+8,i,tint);
        fit(left+52,y+3,w-77,upper(labelOf(i)),11.5f,tint);
        const int value=i==voice?f.voice:look.choice(i);
        fit(left+52,y+17,w-77,nameOf(i,value),16,value==wear::Off?gray:ice);
        if(locked)padlock(ui,left+w-18,y+19,orange);
        else if(cut)ui.rect(left+w-19,y+9,7,22,wear::dyed(look,i));
    }
    if(wear::outer(f.part)) {
        const float half=(span-4)/2;
        for(int k=0;k<2;++k) {
            const int target=k?wear::Coat:wear::Jacket;
            const float x=right+k*(half+4);
            const bool hot=over(x,82,half,33);
            if(pick(hot))f.part=target;
            const bool active=target==f.part;
            ui.rect(x,82,half,33,active?mint:hot?steel:tile);
            fit(x+half*.5f,90,half-15,k?"COATS":"JACKETS",16,active?ink:ice,.5f);
        }
    } else {
        fit(right,86,span-89,upper(labelOf(f.part)),24,ice);
        ui.text(edge,93,f.part==voice?"1 - 3":"STYLES",13,gray,1);
    }
    const int part=f.part;
    const StyleList list(f);
    const bool vocal=part==voice;
    const float step=vocal?42.f:std::min(part==wear::Face?76.f:54.f,(part>=wear::Parts?446.f:365.f)/list.size);
    const bool tall=step>=43;
    for(int j=0;j<list.size;++j) {
        const int k=list.ids[j];
        const bool collection=part<wear::Parts && k>0 && k<wear::Lines;
        const bool locked=collection && !stock.owns(wear::item(k,part));
        const float y=122+step*j,h=step-3;
        const bool hot=over(right,y,span,h);
        if(pick(hot) && j!=list.selected) {
            if(vocal)audition(-1);
            choose(f,k);
        }
        const bool active=part==voice?k==f.voice:(!wear::outer(part) || look.outerPart()==part) && k==look.choice(part);
        const Color c=active?mint:hot?white:gray;
        ui.rect(right,y,span,h,active?Color{.093f,.233f,.238f}:hot?steel:tile,hot && !active?.57f:1.f);
        if(active)ui.rect(right,y,3,h,mint);
        const float cy=y+h*.5f;
        if(collection) {
            const auto &p=wear::palettes[k];
            const float x=right+13,s=std::min(h-8,27.f),top=cy-s*.5f;
            ui.rect(x,top,s,s,p.fabric);
            pen.quad({x,top+s},{x+s,top},{x+s,top+s},{x+s,top+s+.01f},p.contrast);
            ui.rect(x,top+s*.84f,s,s*.16f,p.trim);
        } else if(part==wear::Face && scene.program) {
            auto head=fittedActor();
            head.outfit.uncover();
            head.outfit.set(wear::Face,k);
            head.yaw=pi-.23f;
            ui.flush();
            scene.outfitPreview(head,v.time,wear::Face,right+7,y+1,h-2,h-2);
        } else if(tall)glyph(ui,right+13,cy-12,part,c);
        else {
            ui.text(right+13,cy-7,k==wear::Off?"-":(j<9?"0":"")+to_string(j+1),13,c);
        }
        const float pad=part==wear::Face?85.f:tall?51.f:43.f;
        const bool group=tall && (collection || part<wear::Parts);
        fit(right+pad,cy-(group?17:9),span-pad-31,nameOf(part,k),tall?18:16,active?white:ice);
        if(group) {
            const string source=collection?upper(wear::catalogue[k].name):"ISSUE";
            fit(right+pad,cy+2,span-pad-31,source,12,collection?tier[k]:gray);
        }
        if(locked)padlock(ui,edge-17,cy,active?orange:gray);
        else if(active) {
            pen.stroke({edge-25,cy},{edge-20,cy+5},2,mint);
            pen.stroke({edge-20,cy+5},{edge-11,cy-5},2,mint);
        }
    }
    const int cut=collectionLine(f);
    if(vocal) {
        fit(right,344,span,"[ ]    CHANGE LINE      TAB    NEXT CUE",14,mint);
        voiceSamples(right,370,span);
    } else if(cut) {
        fit(right,501,span*.53f,upper(wear::catalogue[cut].name),14,ice);
        fit(edge,500,span*.45f,wear::dyeNames[look.dye(part)],15,mint,1);
        const float sw=(span+4)/wear::Dyes;
        for(int n=0;n<wear::Dyes;++n) {
            const float x=right+n*sw;
            const bool hot=over(x,519,sw,38);
            if(pick(hot))look.set(part,cut,n);
            const bool selected=n==look.dye(part);
            if(selected || hot)ui.rect(x,521,sw-4,32,selected?mint:gray);
            ui.rect(x+2,523,sw-8,28,canvas);
            ui.rect(x+4,525,sw-12,24,wear::dye(cut,part,n));
            if(!n)pen.stroke({x+5,547},{x+sw-9,527},2,white,.87f);
        }
        const int outer=look.outerPart();
        int count=0;
        for(int i=0;i<wear::Parts;++i)
            if((!wear::outer(i) || i==outer) && stock.owns(wear::item(cut,i)))++count;
        const string label=(count==wear::Parts-1?"F    WEAR SET":"F    TRY SET")+string("     /     ")+to_string(count)+" OF "+to_string(wear::Parts-1);
        if(button(right,573,span,label,false,47))previewSet(f);
    } else {
        const char *hint=wear::outer(part)?"TAB    SWITCH JACKETS AND COATS":
                         part==wear::Face || part==wear::Hair?"U    REMOVE FACE COVERINGS":
                         part==wear::BackTool || part==wear::Accessory?"DECORATIVE    /    NO CARGO SPACE":"LEFT AND RIGHT    /    CHANGE STYLE";
        ui.rect(right,579,span,1,steel,.61f);
        fit(right,594,span,hint,14,mint);
    }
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
    const bool zoom=f.zoom();
    if(!zoom)for(int i=0;i<22;++i) {
        const float v=1-i/22.f;
        ui.rect(mid-l.w*.274f*v,555-13*v,.548f*l.w*v,26*v,canvas,.11f);
    }
    const bool study=zoom && f.faceSlot();
    if(scene.program) {
        auto a=fittedActor();
        if(study)a.outfit.uncover();
        a.yaw=(part==wear::BackTool?0.f:pi)+f.yaw;
        ui.flush();
        scene.outfitPreview(a,v.time,zoom?(vocal?int(wear::Face):part):-1,l.x,82,l.w,500);
    }
    const bool covered=look.headwear(false).cover!=wear::Cover::Bare ||
                       !look.off(wear::Goggles) || !look.off(wear::Mask);
    if(study && covered) {
        ui.rect(l.x,552,l.w,30,canvas,.93f);
        fit(mid,560,l.w-26,"PREVIEW ONLY    /    U TO UNCOVER",14,ice,.5f);
    }
    const float half=(l.w-5)*.5f;
    if(button(l.x,588,half,zoom?"Z    FULL VIEW":"Z    DETAIL",false,32))f.zoom()=!zoom;
    if(button(l.x+half+5,588,half,"U    UNCOVER",false,32))look.uncover();
    ui.rect(left,634,edge-left,1,steel,.61f);
    if(button(left,649,109,"ESC    BACK",false,45)) {show(f.from);return;}
    if(button(left+115,649,105,"REVERT",false,45)) {audition(-1);f.open(stock);chime();}
    const bool allowed=stock.permits(look);
    const float action=std::min(217.f,span),room=edge-left-action-258;
    if(!allowed) {
        fit(left+239,651,room,"PREVIEW    /    LOCKED PIECES",15,orange);
        fit(left+239,675,room,"Extract to collect a new piece. Revert to undo changes.",14,ice);
        if(button(edge-action,649,action,"REMOVE LOCKED",false,45)) {
            stripLocked(f,stock);
            chime();
        }
    } else {
        fit(left+239,652,room,"DRAG TO ROTATE     /     WHEEL TO ZOOM",14,mint);
        fit(left+239,675,room,online && !net.guestSave?"Guest storage unavailable. Changes last this session.":
            stock.count()==wear::total?"Collection complete. Your styles survive every raid.":
            "Extract to unlock a piece. Keep it even if you die.",14,ice);
        if(button(edge-action,649,action,"ENTER    SAVE",true,45))saveLook();
    }
}
} // namespace dc
