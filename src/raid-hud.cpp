#include "app.hpp"
#include <cctype>
#include <cstdio>

namespace dc {
namespace {
using std::to_string;
constexpr Color dark{.017f,.053f,.086f}, ice{.78f,.975f,1.f}, cyan{.38f,.885f,.993f},
                amber{1.f,.757f,.354f}, red{1.f,.277f,.359f}, track{.105f,.219f,.263f};

struct Point { float x,y; };

// Use the solid texel of the UI atlas. The figure, gauges and type all
// go into the normal UI batch, after the camera and weather passes.
struct Paint {
    Ui &ui;
    void quad(Point a,Point b,Point c,Point d,Color ink,float opacity=1) const {
        auto vertex=[&](Point p) {
            ui.data.push_back({p.x*2/ui.w-1,1-p.y*2/ui.h,8.f/1024,484.f/uiAtlasHeight,
                               ink.x,ink.y,ink.z,opacity});
        };
        vertex(a);vertex(b);vertex(c);
        vertex(c);vertex(d);vertex(a);
    }
    void stroke(Point a,Point b,float width,Color col,float opacity=1) const {
        const float dx=b.x-a.x, dy=b.y-a.y;
        const float length=std::sqrt(dx*dx+dy*dy);
        if(length<.001f)return;
        const float x=dx*width/(2*length), y=dy*width/(2*length);
        // Slightly extend square caps to close the joins at shoulders and knees.
        a.x-=x*.43f; a.y-=y*.43f; b.x+=x*.43f; b.y+=y*.43f;
        quad({a.x-y,a.y+x},{a.x+y,a.y-x},{b.x+y,b.y-x},{b.x-y,b.y+x},col,opacity);
    }
    void arc(Point p,float r,float start,float span,float width,Color col) const {
        if(span<=0)return;
        const int steps=std::max(3,int(std::ceil(span*std::sqrt(r)/30)));
        auto edge=[&](int step,float size) {
            float radians=(start+span*step/steps)*(pi/180);
            return Point{p.x+size*std::sin(radians),p.y-size*std::cos(radians)};
        };
        Point a=edge(0,r-width*.5f),b=edge(0,r+width*.5f);
        for(int i=1;i<=steps;++i) {
            Point c=edge(i,r+width*.5f),d=edge(i,r-width*.5f);
            quad(a,b,c,d,col);
            a=d;b=c;
        }
    }
    void gauge(Point p,float r,float start,float span,float value,Color col) const {
        arc(p,r,start-1,span+2,7.5f,dark);
        arc(p,r,start,span,4,track);
        arc(p,r,start,span*clamp(value,0.f,1.f),4,col);
    }
    void label(float x,float y,const string &text,float size,Color col,float align=0) const {
        // Outline type over bright windows without a permanent backplate.
        for(auto off : {Point{-1,0},Point{1,0},Point{0,-1},Point{0,1.5f}})
            ui.text(x+off.x,y+off.y,text,size,dark,align);
        ui.text(x,y,text,size,col,align);
    }
};

// Each cross-section is one row in the runner's local 100 x 184 grid.
// Mirroring a limb never swaps its health source. The runner faces us.
struct Section { float y,left,right; };
constexpr Section head[]={{1,46,54},{3,42,58},{7,40,60},{12,39,61},{19,40,60},
                          {24,43,57},{28,46,54}};
constexpr Section chest[]={{31,41,59},{35,31,69},{43,31,69},{54,34,66},{64,37,63},
                           {68,49,51}};
constexpr Section abdomen[]={{69,37,38},{72,36,50},{85,33,50},{90,42,50},{96,50,50}};
constexpr Section arm[]={{35,74,75},{39,73,81},{44,72,83},{54,69,84},{65,77,85},
                         {74,78,91},{87,83,94},{96,88,96},{103,88,96},{106,91,92}};
constexpr Section leg[]={{89,66,67},{93,59,69},{99,52,70},{108,51,70},{117,52,68},
                         {126,55,67},{131,55,68},{140,55,71},{152,58,69},{161,59,68},
                         {168,59,68},{175,59,74},{178,60,75},{182,61,74}};

Point bodyPoint(float x,float y) { return {53+.8f*x,35+.8f*y}; }

template<size_t N>
void segment(const Paint &p,const Health &h,Zone zone,const Section (&rows)[N],bool mirror=false) {
    const int i=zoneIndex(zone);
    const float fraction=float(h.hp[i])/zoneMax[i];
    const bool urgent=h.impaired(zone) || h.bleed[i]==Bleed::Heavy;
    const bool hurt=urgent || h.fractured(zone) || h.bleed[i]==Bleed::Light || fraction<=.75f;
    const Color tone=urgent?red:hurt?amber:cyan;
    const float top=rows[0].y,bottom=rows[N-1].y;
    const float level=fraction==1 ? top : clamp(bottom-(bottom-top)*fraction,top+3,bottom-5);
    auto point=[&](float x,float y) { return bodyPoint(mirror?100-x:x,y); };
    const bool half=zone==Zone::Abdomen;
    auto outline=[&](float width,Color col) {
        for(size_t j=1;j<N;j++) {
            const auto &a=rows[j-1],&b=rows[j];
            p.stroke(point(a.left,a.y),point(b.left,b.y),width,col);
            if(!half || j==1)p.stroke(point(a.right,a.y),point(b.right,b.y),width,col);
        }
        for(auto row:{rows[0],rows[N-1]})
            p.stroke(point(row.left,row.y),point(row.right,row.y),width,col);
    };
    outline(4.2f,dark);
    for(size_t j=1;j<N;j++) {
        const auto &a=rows[j-1],&b=rows[j];
        auto edge=[&](float y,float from,float to) {
            return point(from+(to-from)*((y-a.y)/(b.y-a.y)),y);
        };
        auto band=[&](float y0,float y1,Color colour,float opacity=1.f) {
            if(y0>=y1)return;
            p.quad(edge(y0,a.left,b.left),edge(y0,a.right,b.right),
                   edge(y1,a.right,b.right),edge(y1,a.left,b.left),colour,opacity);
        };
        band(a.y,b.y,dark);
        if(!h.hp[i])continue;
        band(a.y,std::min(level,b.y),tone,urgent?.74f:hurt?.56f:.14f);
        band(std::max(level,a.y),b.y,tone,hurt?1.f:.46f);
        // The scan lines stop at each contour, including the inner elbows.
        for(float y=top+2;y<b.y;y+=4)
            band(std::max(y,a.y),std::min(y+1.23f,b.y),dark,hurt?.26f:.52f);
    }
    outline(h.hp[i]?1.72f:2.2f,hurt?tone:ice);
}

void runner(const Paint &p,const Health &h) {
    segment(p,h,Zone::Head,head);
    segment(p,h,Zone::Chest,chest);
    segment(p,h,Zone::Abdomen,abdomen);
    segment(p,h,Zone::Abdomen,abdomen,true);
    segment(p,h,Zone::LeftArm,arm);
    segment(p,h,Zone::RightArm,arm,true);
    segment(p,h,Zone::LeftLeg,leg);
    segment(p,h,Zone::RightLeg,leg,true);
    auto seam=[&](float x,float y,float u,float v) {
        p.stroke(bodyPoint(x,y),bodyPoint(u,v),1.5f,dark,.88f);
    };
    seam(40,14,60,14);seam(44,21,56,21);
    seam(50,32,50,66);
    for(int y:{42,49,56}) {
        seam(37,y,50,y+6);seam(50,y+6,63,y);
    }
    seam(37,79,63,79);
    seam(33,124,44,124);seam(56,124,67,124);
}

void vitals(const Paint &p,const Player &b) {
    runner(p,b.health);
    p.gauge({93,109},62,219,104,b.stam/b.maxStam(),b.stam<20?amber:cyan);
    // Small paired lungs below the breath arc.
    p.stroke({57,161},{57,168},4,dark);
    p.stroke({57,161},{57,168},1.8f,ice);
    for(float side:{-1.f,1.f}) {
        auto at=[&](float x,float y) {return Point{57+side*x,168+y};};
        p.quad(at(.5f,-3),at(5,-5),at(10,7),at(.5f,7),dark);
        p.quad(at(1.7f,0),at(4,-3.7f),at(7.5f,5.8f),at(1.7f,4),ice);
        p.stroke(at(0,-2),at(3,1),1.6f,ice);
    }
    const auto bar=[&](float x,float percent) {
        const Color colour=percent<25?amber:cyan;
        p.ui.rect(x-1,674,50,7,dark);
        p.ui.rect(x,675,48,4,track);
        p.ui.rect(x,675,48*clamp(percent*.01f,0.f,1.f),4,colour);
        return colour;
    };
    const auto water=bar(57,b.water),food=bar(145,b.food);
    for(int under:{1,0}) {
        const float r=6+1.5f*under;
        const auto c=under?dark:water;
        p.quad({40,667.f-2*under},{40+r,680},{40,683},{40-r,680},c);
        p.arc({40,680},r*.5f,90,180,r,c);
        const float stroke=under?5.7f:3;
        p.stroke({121,683},{135,669},stroke,under?dark:food);
        for(int i=-1;i<=1;++i) {
            float x=128+i*3.f,y=676-i*3.f;
            p.stroke({x-4,y-1.5f},{x+4,y+1.5f},stroke,under?dark:food);
        }
    }
    p.stroke({37,680},{39,683},1.5f,dark);

    // Temporary equipment and systemic warnings have fixed positions.
    // They never append a row for each injury.
    if(b.venom || b.slick) {
        Color tint=b.venom?red:amber;
        p.arc({40,645},9,0,360,6,dark);
        p.arc({40,645},9,0,360,2,tint);
        p.ui.rect(36,642,8,8,dark);
        if(b.venom) {
            p.stroke({36,641},{44,649},3,tint);
            p.stroke({44,641},{36,649},3,tint);
        } else {
            p.stroke({35,645},{40,649},2,tint);
            p.stroke({40,649},{45,645},2,tint);
        }
    }
    for(int slot:{Head,Body}) {
        if(b.gear.wear(slot)==None || b.gear.condition(slot)>25)continue;
        const auto col=b.gear.condition(slot)?amber:red;
        if(slot==Head) {
            p.arc({69,646},5,270,180,10,dark);
            p.arc({69,646},4,270,180,7,col);
            p.ui.rect(60,645,18,3,col);
        } else {
            p.quad({86,637},{106,637},{103,649},{96,654},dark);
            p.quad({89,639},{103,639},{101,647},{96,652},col);
            p.quad({89,639},{96,652},{91,648},{89,644},col);
        }
    }
    if(b.load()>=loadWarning || (b.gear.capacity() && b.gear.cargo()==b.gear.capacity()))
        p.label(128,638,"PACK",15,amber);
}

void compass(const Paint &p,float yaw) {
    static constexpr const char *dirs[]={"N","NE","E","SE","S","SW","W","NW"};
    int deg=(int(std::round((yaw+(mapSize::full?pi*.5f:0))*180/pi))%360+360)%360;
    const float x=p.ui.w*.5f;
    for(float side:{-1.f,1.f}) {
        Point tip{x+side*50,36};
        for(int under:{1,0}) {
            float width=under?3.8f:1.45f;
            p.stroke({x+side*108,36},tip,width,under?dark:ice);
            p.stroke(tip,{x+side*43,43},width,under?dark:ice);
        }
        Point arrow{x+side*53,36};
        p.quad({x+side*60,31},arrow,arrow,{x+side*60,41},cyan);
    }
    p.label(x-27,27,dirs[((deg+22)/45)%8],18,cyan,.5f);
    p.label(x+11,27,to_string(1000+deg).substr(1),18,ice,.5f);
    p.arc({x+33,31},2.25f,0,360,4,dark);
    p.arc({x+33,31},2.25f,0,360,1.6f,ice);
}

void reticle(const Paint &p,const View &v,Action interaction) {
    const float x=p.ui.w*.5f;
    if(v.hit>0) {
        for(float sign:{-1.f,1.f})for(float side:{-1.f,1.f}) {
            Point a{x+sign*5,360+side*5},b{x+sign*10,360+side*10};
            p.stroke(a,b,4,dark);
            p.stroke(a,b,2,amber);
        }
    } else if(v.ads<.7f) {
        bool pickup=interaction==Action::Inspect || interaction==Action::Pickup;
        for(float angle:{10,130,250}) {
            p.arc({x,360},7,angle,74,3,dark);
            p.arc({x,360},7,angle,74,1.5f,pickup?mint:cyan);
        }
        if(pickup) {
            p.ui.rect(x-14,359,6,2,mint);
            p.ui.rect(x+8,359,6,2,mint);
        }
        p.ui.rect(x-2,358,4,4,dark);
        p.ui.rect(x-1.5f,358.5f,3,3,pickup?mint:ice);
    }
}

string upper(string text) {
    for(char &ch:text)ch=char(std::toupper((unsigned char)ch));
    return text;
}

void device(const Paint &p,const Player &b,const View &v) {
    const float x=p.ui.w-66;
    if(b.vision || b.torch)
        p.label(x+34,581,b.vision ? b.torch?"NV   +   LIGHT":"NV" : "LIGHT",14,cyan,1);
    const auto &kit=b.kit();
    const Item ammo=b.gear.reserveType(b.gear.active);
    if(b.holstered || ammo==None) {
        p.label(x+34,631,"FISTS",19,ice,1);
        p.label(x+34,655,b.holstered?"J   DRAW":"TAB   GEAR",14,cyan,1);
        return;
    }
    const int rounds=b.energy(),spares=b.reserve();
    const float fraction=float(rounds)/std::max(1,kit.capacity());
    const auto colour=rounds==0?red:fraction<=.25f?amber:cyan;
    const bool loading=b.reload>0;
    const float progress=loading && b.reloadSpan>0 ? 1-b.reload/b.reloadSpan : fraction;
    p.gauge({x,650},35,218,284,progress,loading?ice:colour);
    p.label(x,630,to_string(rounds),26,colour,.5f);
    p.ui.rect(x-13,659,26,3,dark);
    p.ui.rect(x-13,660,26,1.25f,colour);
    p.label(x,665,to_string(spares),14,spares?ice:amber,.5f);
    const float right=x-51;
    const bool coil=hasCoil(kit.frame);
    p.label(right,632,upper(items[kit.frame].name),18,ice,1);
    string mode=coil?coilNames[kit.mode]:upper(items[ammo].name);
    if(coil && kit.payload!=None)mode+="  /  "+upper(items[ammo].name);
    p.label(right,654,mode,14,coil && kit.mode==2?red:cyan,1);
    if(kit.zoom()>0) {
        char sight[24]="IRON";
        if(v.optic)std::snprintf(sight,sizeof(sight),"%.1fx",double(v.zoom));
        p.label(right,610,sight,13,ice,1);
    }
    const Item next=b.gear.nextCharge(b.gear.active);
    if(loading)p.label(right,676,"RELOADING",14,ice,1);
    else if(next!=None && !spares)p.label(right,676,"SHIFT R   "+upper(items[next].name),14,amber,1);
    else if(!spares)p.label(right,676,rounds?"NO SPARES":"NO AMMO",14,rounds?amber:red,1);
    else if(fraction<=.25f)p.label(right,676,"R   RELOAD",14,amber,1);
}
} // namespace

void App::raidInstruments(Action interaction) {
    const Paint p{ui};
    vitals(p,pack());
    compass(p,v.yaw);
    reticle(p,v,interaction);
    device(p,pack(),v);
    if(audio.mic)p.label(150,36,"LIVE MIC",15,mint);
    else if(audio.muteChat)p.label(150,36,"VOICE MUTED",14,gray);
}
} // namespace dc
