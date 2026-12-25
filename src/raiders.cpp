#include "app.hpp"
#include <cctype>

namespace dc {
namespace {
using std::to_string;
constexpr Color slate{.063f,.103f,.14f},dark{.016f,.025f,.048f},paper{.984f,.933f,.831f};
constexpr const char *occupation[]={"Courier","Electrician","Forager","Rescue climber","Tram crew"};
constexpr const char *district[]={"Kestrel","The Exchange","Red Sluice","Pine Lodge","Dredge Road"};
constexpr const char *notes[]={
    "Yesterday a woman signed for a letter in your handwriting. You remember writing it. You left it on a body two winters ago.",
    "She keeps the last phone booth lit for the brother she lost. Somebody used it on Sunday. The receiver still smelled of his hair oil.",
    "Two families set a place for her at nine. On the west bank she eats left-handed, just as her sister did.",
    "She brought six empty harnesses down from the ridge. She ties a bell to every new line, calls out a name and waits for a tug.",
    "She still throws the points at four in the morning. A boy brings her tea at half past three. His whole street knows when she sleeps in."
};
constexpr const char *rangeName[]={"WHISPER","CALL","YELL"};
constexpr Color shades[]={mint,orange,pink};
string upper(string s) {
    for(auto &c:s)c=char(std::toupper((unsigned char)c));
    return s;
}
void paragraph(Ui &ui,float x,float y,float w,const string &copy,float em,Color color) {
    string line;
    for(size_t pos=0;pos<copy.size();) {
        size_t end=std::min(copy.size(),copy.find(' ',pos));
        string word=copy.substr(pos,end-pos);
        if(!line.empty() && ui.measure(line+" "+word,em)>w) {
            ui.text(x,y,line,em,color);
            line.clear();
            y+=1.36f*em;
        }
        if(!line.empty())line+=' ';
        line+=word;
        pos=end+1;
    }
    ui.text(x,y,line,em,color);
}
void fit(Ui &u,float x,float y,float w,const string &s,float em,Color color,float align=0) {
    u.text(x,y,s,std::min(em,w/std::max(1.f,u.measure(s,1))),color,align);
}
}

const dialogue::Reading *App::selectedLine(int role,int tone) const {
    return game.cast && role>=0 && role<raiderCount && tone>=0 && tone<dialogue::slots ?
        game.cast->wheel(role,tone,choice[role][tone]) : nullptr;
}
void App::cycleLine(int role,int tone,int step,bool group) {
    if (!game.cast || !step || role<0 || role>=raiderCount) return;
    const int n=game.cast->count(role,tone);
    if (!n) return;
    auto &index=choice[role][tone];
    const auto *start=selectedLine(role,tone);
    for (int i=0;i<n;++i) {
        index=(index+n+step)%n;
        if (!group || selectedLine(role,tone)->cue!=start->cue) break;
    }
    if (page==Roster) audition(tone);
}

void App::audition(int cue) {
    auto clip=selectedLine(casting,cue);
    if (game.cast && !clip) cue=-1;
    if (clip) audio.mixer.prepare(clip->key);
    if (cue>=0) previewLane=cue;
    audio.lock();
    audio.mixer.monitor(casting,cue,dialogue::wearing(casting,equipment().wear(Head)),clip?clip->key:0);
    audio.unlock();
    sounding=cue;
    soundedAt=v.time;
}
void App::pickRaider() {
    if(alive || page!=Roster || casting<0 || casting>=raiderCount)return;
    if(casting!=user().raider && !dispatch({Action::ChooseRaider,casting}))return;
    const Page dest=returnTo;
    show(dest);
    if(!online)notify(string(dialogue::names[casting])+" selected");
}
bool App::voiceEvent(const SDL_Event &e) {
    const bool down=e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat;
    const int scroll=e.type==SDL_EVENT_MOUSE_WHEEL ? int(e.wheel.y<0)-int(e.wheel.y>0) : 0;
    const int step=scroll ? scroll : down ? int(e.key.scancode==SDL_SCANCODE_RIGHTBRACKET)-
                                            int(e.key.scancode==SDL_SCANCODE_LEFTBRACKET) : 0;
    if(page==Roster) {
        if (game.cast && (step || (down && e.key.scancode==SDL_SCANCODE_TAB))) {
            int tone=previewLane;
            if (scroll) {
                if (my<361 || my>=616 || mx<ui.w*.5f) return false;
                tone=(my-361)/85;
            }
            cycleLine(casting,tone,step?step:1,!step);
            return true;
        }
        if(!down)return false;
        auto key=e.key.scancode;
        if(key==SDL_SCANCODE_ESCAPE)show(returnTo);
        else if(key==SDL_SCANCODE_P)rosterPortrait=!rosterPortrait;
        else if(key==SDL_SCANCODE_RETURN || key==SDL_SCANCODE_KP_ENTER)pickRaider();
        else if(key>=SDL_SCANCODE_1 && key<=SDL_SCANCODE_3)audition(key-SDL_SCANCODE_1);
        else if(key==SDL_SCANCODE_LEFT || key==SDL_SCANCODE_UP ||
                key==SDL_SCANCODE_DOWN || key==SDL_SCANCODE_RIGHT) {
            audition(-1);
            int delta=key==SDL_SCANCODE_LEFT || key==SDL_SCANCODE_UP ? -1:1;
            casting=(casting+raiderCount+delta)%raiderCount;
        } else return false;
        return true;
    }
    if(!alive && (page==Base || page==Briefing) && down && e.key.scancode==SDL_SCANCODE_R) {
        show(Roster);
        return true;
    }
    if(page!=Raid || !focused || !alive || me().hp<=0 || game.held(id))return false;
    if(!speaking) {
        if(!down || e.key.scancode!=SDL_SCANCODE_T)return false;
        fire=ads=fired=false;
        speaking=true;
        pointer={};
        quadrant=-1;
        return true;
    }
    if(e.type==SDL_EVENT_KEY_UP && e.key.scancode==SDL_SCANCODE_V)return false;
    if(e.type==SDL_EVENT_KEY_UP && e.key.scancode==SDL_SCANCODE_T) {
        speaking=false;
        const int cue=quadrant;
        quadrant=-1;
        const auto clip=selectedLine(me().raider(),cue);
        if(cue>=0 && game.time>=voiceRest && (!game.cast || clip))
            command(Action::Speak,cue,clip?int(clip->key):0);
        return true;
    }
    if (game.cast && quadrant>=0) {
        int arrow=down ? int(e.key.scancode==SDL_SCANCODE_RIGHT)-int(e.key.scancode==SDL_SCANCODE_LEFT) : 0;
        const bool group=down && e.key.scancode==SDL_SCANCODE_TAB;
        if (step || arrow || group) {
            cycleLine(me().raider(),quadrant,group?1:step?step:arrow,group);
            return true;
        }
    }
    if((down && e.key.scancode==SDL_SCANCODE_ESCAPE) ||
       (e.type==SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button==SDL_BUTTON_RIGHT)) {
        speaking=false;
        quadrant=-1;
        return true;
    }
    if(e.type==SDL_EVENT_MOUSE_MOTION) {
        pointer=pointer+Vec{e.motion.xrel,e.motion.yrel};
        float length=pointer.len();
        if(length>132)pointer=pointer*(132/length);
        float heading=std::atan2(pointer.x,-pointer.z);
        quadrant=length<21 ? -1 : std::abs(heading)<pi/3 ? 0 : heading>0 ? 1 : 2;
    }
    if(down && e.key.scancode>=SDL_SCANCODE_1 && e.key.scancode<=SDL_SCANCODE_3) {
        quadrant=e.key.scancode-SDL_SCANCODE_1;
        float angle=quadrant*2*pi/3;
        pointer={102*std::sin(angle),-102*std::cos(angle)};
    }
    return e.type==SDL_EVENT_KEY_DOWN || e.type==SDL_EVENT_MOUSE_BUTTON_DOWN ||
           e.type==SDL_EVENT_MOUSE_MOTION || e.type==SDL_EVENT_MOUSE_BUTTON_UP ||
           e.type==SDL_EVENT_MOUSE_WHEEL;
}

void App::roster() {
    const float w=ui.w,left=std::min(w*.043f,54.f),right=w-left;
    const float col=clamp(w*.201f,182.f,266.f),gap=clamp(.023f*w,15.f,40.f);
    const float pw=std::min(348.f,(w-col-2*gap-2*left)*.464f);
    const float px=left+col+gap;
    const float x=px+pw+gap,span=right-x;
    ui.rect(0,0,w,720,dark,.927f);
    for(int j=0;j<3;j++)ui.rect(left+j*7,29,4,25,orange);
    ui.text(left+32,25,"CHOOSE RAIDER",30);
    ui.text(right,35,"SAFEHOUSE     /     05 FILES",14,mint,1);
    ui.rect(left,74,right-left,1,gray,.31f);
    for(int i=0;i<raiderCount;++i) {
        const float y=99+104*i;
        bool hot=mx>=left && mx<left+col && my>=y && my<y+93;
        if(hot && click) {click=false;audition(-1);casting=i;chime();}
        bool selected=casting==i;
        Color tint=selected ? mint:hot?white:gray;
        ui.rect(left,y,col,93,hot?slate:ink,selected?1:.72f);
        ui.rect(left,y,3,93,tint,selected?1:.38f);
        ui.portrait(dialogue::plate(i),left+12,y+16,60,60,selected || hot?1:.67f);
        fit(ui,left+83,y+21,col-96,dialogue::names[i],20,selected?paper:white);
        fit(ui,left+83,y+51,col-96,i==user().raider?"SELECTED":upper(occupation[i]),13,
            i==user().raider?mint:gray);
    }
    const int who=casting;
    ui.rect(px,99,pw,509,ink,.8f);
    if(rosterPortrait || !scene.program) {
        const float dw=std::min(465.f*2/3,pw),dh=dw*1.5f;
        ui.plate(dialogue::plate(who),0,px+(pw-dw)/2,99+(465-dh)/2,dw,dh);
    } else {
        for(int i=0;i<60;++i) {
            float t=(i-29.5f)/30;
            ui.rect(px,102+i*7.7f,pw,7.7f,{.12f,.275f,.291f},.67f-.63f*t*t);
        }
        auto a=fittedActor(user().wardrobe.looks[who]);
        a.yaw=pi-.34f;
        ui.flush();
        scene.outfitPreview(a,v.time,-1,px,102,pw,462);
    }
    if(button(px,570,pw,rosterPortrait?"P    SHOW GEAR":"P    PORTRAIT",false,38))
        rosterPortrait=!rosterPortrait;
    ui.rect(px,99,pw,3,orange);
    fit(ui,x,102,span,"0"+to_string(who+1)+"    /    "+upper(district[who]),15,orange);
    fit(ui,x,134,span,upper(dialogue::names[who]),43,paper);
    paragraph(ui,x,196,span,notes[who],clamp(span/22.2f,13.f,18.f),white);
    fit(ui,x,334,span,game.cast?"VOICE    /    [ ] OR SCROLL TO PREVIEW    /    TAB NEXT CUE":"VOICE    /    PREVIEW",14,mint);
    const float seconds=v.time-soundedAt;
    const auto playing=selectedLine(who,sounding);
    if(sounding>=0 && seconds>(playing?playing->samples:dialogue::take(who,sounding).samples)/float(dialogue::rate))sounding=-1;
    for(int n=0;n<3;n++) {
        const auto &line=dialogue::take(who,n);
        const auto clip=selectedLine(who,n);
        const bool empty=game.cast && !clip;
        const string name=clip ? dialogue::cueNames[int(clip->cue)] : empty?"NO TAKES":line.cue;
        const string counter=clip ? "    "+to_string(choice[who][n]+1)+"/"+to_string(game.cast->count(who,n)) : "";
        const float y=361+85*n;
        bool hot=mx>=x && mx<right && my>=y && my<y+76;
        if(hot && click && !empty) {click=false;audition(sounding==n?-1:n);}
        bool on=sounding==n;
        auto tint=shades[n];
        ui.rect(x,y,span,76,hot?slate:ink,.92f);
        fit(ui,x+13,y+10,span-84,to_string(1+n)+"    /    "+rangeName[n]+"    /    "+upper(name)+counter,13,tint);
        ui.text(right-13,y+10,empty?"":on?"STOP":"PLAY",13,on?pink:hot?mint:white,1);
        const string text=clip ? clip->words : empty ? "" : line.words;
        const float em=std::min(clamp(span/22.f,12.f,16.f),1.78f*(span-24)/std::max(.1f,ui.measure(text,1)));
        paragraph(ui,x+13,y+31,span-24,text,em,paper);
        if(on)ui.rect(x,y+74,span*clamp((v.time-soundedAt)*dialogue::rate/(clip?clip->samples:line.samples),0.f,1.f),2,tint);
    }
    ui.rect(left,631,right-left,1,gray,.31f);
    if(button(left,646,154,"ESC    BACK",false,42)) {show(returnTo);return;}
    if(button(left+166,646,170,"W    WARDROBE",false,42)) {show(Closet);return;}
    if(right-left>900)fit(ui,left+355,661,right-left-598,"Hold T to call in a raid.",15,gray);
    if(button(right-218,646,218,user().raider==who?"CONTINUE":"SELECT RAIDER",true,42))pickRaider();
}

void App::voiceWheel() {
    const int role=me().raider();
    const float cx=ui.w/2,cy=337;
    const bool busy=voiceRest>game.time;
    ui.rect(0,0,ui.w,720,dark,.48f);
    auto band=[&](float inner,float outer,float bearing,float span,Color color,float alpha) {
        auto point=[&](float angle,float radius) {
            ui.data.push_back({(cx+radius*std::sin(angle))*2/ui.w-1,
                               1-(cy-radius*std::cos(angle))*2/ui.h,8.f/1024,484.f/uiAtlasHeight,
                               color.x,color.y,color.z,alpha});
        };
        for(int j=0;j<32;j++) {
            float a=bearing+span*(j/32.f-.5f),b=a+span/32;
            point(a,inner);point(a,outer);point(b,outer);
            point(a,inner);point(b,outer);point(b,inner);
        }
    };
    for(int i=0;i<3;++i) {
        const auto clip=selectedLine(role,i);
        const bool empty=game.cast && !clip;
        bool on=i==quadrant && !busy && !empty;
        float a=i*2*pi/3;
        Color tint=busy||empty?gray:shades[i];
        band(68,222,a,2*pi/3-.031f,on?tint:dark,on?.95f:.9f);
        band(222,on?230:225,a,2*pi/3-.031f,tint,on?1:.75f);
        float x=cx+135*std::sin(a),y=cy-135*std::cos(a);
        ui.text(x,y-25,to_string(i+1)+"   "+rangeName[i],13,on?ink:tint,.5f);
        fit(ui,x,y,135,clip?dialogue::cueNames[int(clip->cue)]:empty?"Empty":dialogue::take(role,i).cue,
            20,on?dark:white,.5f);
        if (clip) ui.text(x,y+24,to_string(choice[role][i]+1)+" / "+to_string(game.cast->count(role,i)),12,on?ink:tint,.5f);
    }
    band(0,64,0,2*pi,dark,.98f);
    ui.portrait(dialogue::plate(role),cx-30,cy-41,60,60);
    ui.text(cx,cy+28,busy?"ON AIR":"CANCEL",12,busy?orange:white,.5f);
    if(quadrant>=0) {
        const Vec aim=pointer*(218.f/std::max(pointer.len(),1.f));
        float dx=cx+aim.x,dy=cy+aim.z;
        ui.rect(dx-6,dy-6,12,12,ink);
        ui.rect(dx-4,dy-4,8,8,paper);
    }
    const auto selected=selectedLine(role,quadrant);
    const string words=busy?"Voice in use":quadrant<0?"Hold T and point, or press 1, 2 or 3.":
                game.cast && !selected ? "No takes available" :
        string("\"")+(selected?selected->words:dialogue::take(role,quadrant).words)+"\"";
    const float width=std::min(ui.w-60,std::max(451.f,ui.measure(words,20)+68));
    ui.rect(cx-width*.5f,591,width,81,dark,.96f);
    fit(ui,cx,605,width-34,words,20,paper,.5f);
    fit(ui,cx,641,width-35,quadrant>=0 && !busy ?
        (game.cast ? "SCROLL  CHANGE LINE      TAB  NEXT CUE      RELEASE T  SPEAK" :
         "RELEASE T TO CALL    /    CENTRE TO CANCEL") :
        upper(dialogue::names[role])+"    /    VOICE WHEEL",14,mint,.5f);
}
} // namespace dc
