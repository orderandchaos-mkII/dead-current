#include "app.hpp"
#include <cctype>

namespace dc {
namespace {
using std::to_string;
constexpr Color slate{.063f,.103f,.14f},dark{.016f,.025f,.048f},paper{.984f,.933f,.831f};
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
    if (page==Closet) audition(tone);
}

void App::audition(int cue) {
    auto clip=selectedLine(fitting.voice,cue);
    if (game.cast && !clip) cue=-1;
    if (clip) audio.mixer.prepare(clip->key);
    if (cue>=0) previewLane=cue;
    audio.lock();
    audio.mixer.monitor(fitting.voice,cue,dialogue::wearing(fitting.look,None),clip?clip->key:0);
    audio.unlock();
    sounding=cue;
    soundedAt=v.time;
}
bool App::voiceEvent(const SDL_Event &e) {
    const bool down=e.type==SDL_EVENT_KEY_DOWN && !e.key.repeat;
    const int scroll=e.type==SDL_EVENT_MOUSE_WHEEL ? int(e.wheel.y<0)-int(e.wheel.y>0) : 0;
    const int step=scroll ? scroll : down ? int(e.key.scancode==SDL_SCANCODE_RIGHTBRACKET)-
                                            int(e.key.scancode==SDL_SCANCODE_LEFTBRACKET) : 0;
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

void App::voiceSamples(float x,float y0,float span) {
    const int who=fitting.voice;
    const float right=x+span;
    const float seconds=v.time-soundedAt;
    const auto playing=selectedLine(who,sounding);
    if(sounding>=0 && seconds>(playing?playing->samples:dialogue::take(who,sounding).samples)/float(dialogue::rate))sounding=-1;
    for(int n=0;n<3;n++) {
        const auto &line=dialogue::take(who,n);
        const auto clip=selectedLine(who,n);
        const bool empty=game.cast && !clip;
        const string name=clip ? dialogue::cueNames[int(clip->cue)] : empty?"NO TAKES":line.cue;
        const string counter=clip ? "    "+to_string(choice[who][n]+1)+"/"+to_string(game.cast->count(who,n)) : "";
        const float y=y0+79*n;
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
    characterPreview(cx-34,cy-44,68,68);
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
