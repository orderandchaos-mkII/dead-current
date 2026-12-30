#include "contract-view.hpp"
#include "app.hpp"
#include "raid-clock.hpp"
#include "ui-ink.hpp"
#include <cctype>

namespace dc {
void App::mapEvent(const SDL_Event &e) {
    if(!focused)return;
    const Bounds b=MapView::panel(ui.w);
    const Vec cursor{float(mx),float(my)};
    if(e.type==SDL_EVENT_MOUSE_BUTTON_UP && e.button.button==SDL_BUTTON_LEFT) mapView.dragging=false;
    if(e.type==SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button==SDL_BUTTON_LEFT) {
        // Resume during the actual mouse gesture so WebGL can recapture
        // the pointer without consuming a second click on the world.
        if(mapReturn==Raid && MapView::resume(ui.w).hit(mx,my)) {
            show(Raid);
            return;
        }
        mapView.dragging=b.hit(mx,my);
        mapView.last=cursor;
        click=!mapView.dragging;
    }
    if(e.type==SDL_EVENT_MOUSE_MOTION && mapView.dragging) {
        mapView.pan(b,mapView.last-cursor);
        mapView.last=cursor;
    }
    if(e.type==SDL_EVENT_MOUSE_WHEEL && e.wheel.y && b.hit(mx,my))
        mapView.magnify(b,cursor,e.wheel.y>0?1.4f:1/1.4f);
    if(e.type!=SDL_EVENT_KEY_DOWN)return;
    const auto key=e.key.scancode;
    const bool select=!alive && !online && (key==SDL_SCANCODE_LEFT || key==SDL_SCANCODE_RIGHT);
    if(select) {
        if(!e.key.repeat) {
            chooseDistrict(mapSize::cycle(game.bits.district,key==SDL_SCANCODE_RIGHT?1:-1));
            mapView.reset(game.bits.district);
        }
        return;
    }
    switch(key) {
    case SDL_SCANCODE_M:
    case SDL_SCANCODE_ESCAPE: if(!e.key.repeat)show(mapReturn);break;
    case SDL_SCANCODE_HOME: mapView.reset(game.bits.district);break;
    case SDL_SCANCODE_F: if(alive)mapView.locate(b,mapPosition());break;
    case SDL_SCANCODE_MINUS: mapView.magnify(b,MapView::middle(b),1/1.4f);break;
    case SDL_SCANCODE_EQUALS: mapView.magnify(b,MapView::middle(b),1.4f);break;
    case SDL_SCANCODE_UP: case SDL_SCANCODE_W: mapView.pan(b,{0,-36});break;
    case SDL_SCANCODE_DOWN: case SDL_SCANCODE_S: mapView.pan(b,{0,36});break;
    case SDL_SCANCODE_LEFT: case SDL_SCANCODE_A: mapView.pan(b,{-36,0});break;
    case SDL_SCANCODE_RIGHT: case SDL_SCANCODE_D: mapView.pan(b,{36,0});break;
    default:break;
    }
}

namespace {
using std::to_string;
using drawing::Strokes;
using drawing::Point;
constexpr Color paper{.03f,.071f,.11f}, slate{.072f,.127f,.159f}, amber{1,.8f,.34f};
string upper(string s) {
    for(auto &k:s)k=char(std::toupper(static_cast<unsigned char>(k)));
    return s;
}
enum class Symbol { Exit, Target, Landmark };
struct Mark {
    Vec pos;
    const char *name;
    Symbol symbol;
    Color tint;
    bool lit=false;
    float radius=0;
};
void symbol(Ui &ui,float x,float y,Symbol type,Color tint) {
    Strokes p(ui);
    if(type==Symbol::Exit) {
        ui.rect(x-10,y-10,20,20,ink);
        ui.rect(x-8,y-8,16,16,tint);
        ui.rect(x-6,y-6,7,12,ink);
        ui.rect(x-4,y-1,9,2,tint);
        ui.rect(x+1,y-1,5,2,ink);
        p.stroke({x+3,y-3},{x+6,y},1.6f,ink);
        p.stroke({x+3,y+3},{x+6,y},1.6f,ink);
    } else if(type==Symbol::Target) {
        auto diamond=[&](float d,Color c){p.quad({x,y-d},{x+d,y},{x,y+d},{x-d,y},c);};
        diamond(12,ink);diamond(9,tint);diamond(5.5f,ink);diamond(2,tint);
    } else {
        ui.rect(x-4,y-4,8,8,ink);
        ui.rect(x-2,y-2,4,4,tint);
    }
}
void heading(Ui &ui,Vec pos,float yaw) {
    Strokes p(ui);
    const Vec side=right(yaw),ahead=front(yaw);
    auto tip=[&](float x,float y) {
        const Vec point=pos+side*x+ahead*y;
        return Point{point.x,point.z};
    };
    p.arc(tip(0,0),14,0,360,4,ink);
    p.arc(tip(0,0),14,0,360,1.7f,blue);
    // Draw the two sides separately to keep the V at the tail concave.
    for(int sign:{-1,1}) {
        p.quad(tip(0,13),tip(10*sign,-11),tip(0,-7),tip(0,0),ink);
        p.quad(tip(0,9.5f),tip(6.8f*sign,-7.5f),tip(0,-4),tip(0,0),sign>0?blue:white);
    }
}

// Reserve the runner and all the symbols first. A label may change sides
// or step up/down to avoid them, but its map coordinate never moves.
bool overlaps(Bounds a,Bounds b) {
    return a.x<b.x+b.w+3 && b.x<a.x+a.w+3 && a.y<b.y+b.h+3 && b.y<a.y+a.h+3;
}
float segmentDistance(Vec a,Vec b,Vec q) {
    Vec d=b-a,p=q-a;
    const float t=(d.x*p.x+d.z*p.z)/std::max(.01f,d.x*d.x+d.z*d.z);
    return dist(q,a+d*std::clamp(t,0.f,1.f));
}
void plot(Ui &ui,int area,Bounds b,const MapView &view,const vector<Mark> &marks,bool live,Vec pos,float yaw) {
    const float r=b.x+b.w, bottom=b.y+b.h, scale=view.scale(b);
    const Vec origin=view.screen(b,{-sheet::width*.5f*view.extent,-sheet::height*.5f*view.extent});
    const float w=sheet::width*scale*view.extent,h=sheet::height*scale*view.extent;
    const float top=std::max(b.y,origin.z), left=std::max(b.x,origin.x);
    const float edge=std::min(r,origin.x+w), base=std::min(bottom,origin.z+h);
    ui.rect(b.x,b.y,b.w,b.h,paper);
    const float unit=scale>3?10:25;
    const auto zero=view.screen(b,{});
    for(float x=zero.x-std::floor((zero.x-b.x)/(unit*scale))*unit*scale;x<r;x+=unit*scale)
        ui.rect(x,b.y,1,b.h,blue,.06f);
    for(float y=zero.z-std::floor((zero.z-b.y)/(unit*scale))*unit*scale;y<bottom;y+=unit*scale)
        ui.rect(b.x,y,b.w,1,blue,.06f);
    ui.mapSheet(area,left,top,edge-left,base-top,(left-origin.x)/w,(top-origin.z)/h,
                (edge-left)/w,(base-top)/h);
    for(float x:{left,edge-1})ui.rect(x,top,1,base-top,gray,.38f);
    for(float y:{top,base-1})ui.rect(left,y,edge-left,1,gray,.38f);

    const Strokes p(ui);
    // The lower left scale is in ground metres, independent of the display.
    int metres=scale<2.1f?50:scale<4.2f?25:10;
    const float bar=scale*metres;
    vector<Bounds> reserved{{b.x+8,b.y+7,56,24},{b.x+8,bottom-27,bar+60,24}};
    const auto inFrame=[&](Vec a,float pad) {
        return a.x>=b.x+pad && a.x<=r-pad && a.z>=b.y+pad && a.z<=bottom-pad;
    };
    const auto me=view.screen(b,pos);
    if(live)reserved.push_back({me.x-16,me.z-16,32,32});
    struct Label {const Mark &mark;Vec anchor;float row;};
    vector<Label> labels;
    for(auto &m:marks) {
        const Vec t=view.screen(b,m.pos);
        if(m.radius) {
            // Project the search or combat radius in world metres. Clip to the
            // map even when the player has panned its centre out of view.
            const float radius=m.radius*scale;
            for(int i=0;i<120;i+=2) {
                Vec a=t+front(i*pi/60)*radius,c=t+front((i+1)*pi/60)*radius;
                if(inFrame(a,1) && inFrame(c,1))p.stroke({a.x,a.z},{c.x,c.z},1.5f,m.tint);
            }
        }
        const float d=m.symbol==Symbol::Landmark?5:11;
        if(!inFrame(t,d))continue;
        labels.push_back({m,t,t.z});
        reserved.push_back({t.x-d,t.z-d,d*2,d*2});
    }
    // Separate close neighbours before placing the priority labels. Sharing
    // the displacement keeps a cluster in its original north-to-south order.
    const auto eastOfCentre=[&](Vec q) {return q.x>=b.x+b.w*.5f;};
    for(int i=0;i<5;i++)for(auto &a:labels)for(auto &c:labels) {
        if(a.anchor.z>=c.anchor.z || eastOfCentre(a.anchor)!=eastOfCentre(c.anchor))continue;
        float push=std::max(0.f,26.5f-(c.row-a.row))*.5f;
        a.row-=push;
        c.row+=push;
    }
    for(auto &entry:labels) {
        const auto &m=entry.mark;
        const Vec t=entry.anchor;
        bool small=m.symbol==Symbol::Landmark;
        const float size=small?13.5f:15;
        const string name=upper(m.name);
        const float width=ui.measure(name,size)+14;
        bool placed=false;
        // Keep roads clear in the overview by using the two outside margins.
        // In a close-up use short leaders next to the actual premises.
        const bool eastFirst=eastOfCentre(t);
        for(int pass=0;pass<4 && !placed;++pass) {
            const bool east=(pass%2==0)==eastFirst;
            for(float dy:{0.f,12.f,-12.f,27.f,-27.f,42.f,-42.f,56.f,-56.f,70.f,-70.f}) {
                const float y=std::clamp(entry.row+dy,b.y+15,bottom-15);
                const float gap=std::max(17.f,std::abs(y-t.z)+6);
                float end=east?t.x+gap:t.x-gap;
                if(view.zoom<1.25f)end=east?std::max(end,edge+10):std::min(end,left-10);
                end=std::clamp(end,b.x+(east?6:width+6),r-(east?width+6:6));
                Bounds label{end-(east?0:width),y-11,width,22};
                if((east?end-t.x:t.x-end)<13 ||
                   std::any_of(reserved.begin(),reserved.end(),[&](Bounds v){return overlaps(label,v);}))continue;
                const Point kink{t.x+(east?1:-1)*std::min(std::abs(y-t.z),std::abs(end-t.x)),y};
                // Prefer a clear leader to the near margin. At high zoom, an
                // adjacent marker can obstruct every angle, so allow a crossing
                // under a symbol before dropping the label entirely.
                auto crosses=[&](Vec q,float clearance) {
                    Vec bend{kink.x,kink.y};
                    return dist(t,q)>clearance && (segmentDistance(t,bend,q)<clearance ||
                           segmentDistance(bend,{end,y},q)<clearance);
                };
                if(pass<2 && ((live && crosses(me,18)) ||
                   std::any_of(marks.begin(),marks.end(),[&](const Mark &v) {
                       return crosses(view.screen(b,v.pos),v.symbol==Symbol::Landmark?8:13);
                   })))continue;
                reserved.push_back(label);
                for(bool shadow:{true,false}) {
                    float weight=shadow?3:1.2f;
                    Color c=shadow?ink:m.tint;
                    float opacity=shadow?.7f:small?.6f:1;
                    p.stroke({t.x,t.z},kink,weight,c,opacity);
                    p.stroke(kink,{end,y},weight,c,opacity);
                }
                ui.rect(label.x,label.y,width,label.h,m.lit?m.tint:ink,small?.84f:.97f);
                if(!small)ui.rect(end-(east?0:3),label.y,3,label.h,m.tint);
                ui.text(label.x+7,y-size*.5f,name,size,m.lit?ink:m.tint);
                placed=true;
                break;
            }
        }
    }
    for(auto &label:labels)
        symbol(ui,label.anchor.x,label.anchor.z,label.mark.symbol,label.mark.tint);
    const float north=b.x+23,ny=b.y+20;
    ui.rect(north-15,ny-13,51,25,ink,.8f);
    ui.text(north+14,ny-9,"N",16,white);
    p.quad({north,ny-11},{north+8,ny+9},{north,ny+4},{north-8,ny+9},white);
    p.quad({north,ny-11},{north+8,ny+9},{north,ny+4},{north,ny},orange);
    const float bx=b.x+17,by=bottom-16;
    ui.rect(bx-7,by-11,bar+55,22,ink,.86f);
    ui.text(bx+bar+8,by-7,to_string(metres)+" M",13,white);
    for(int i=0;i<4;i++)ui.rect(bx+bar*i*.25f,by-2,bar*.25f,4,i%2?gray:white);
    for(int i=0;i<3;i++)ui.rect(bx+bar*i*.5f-1,by-5,2,9,white);
    for(int i:{0,1})for(int j:{0,1}) {
        float x=i?r-2:b.x,y=j?bottom-2:b.y;
        ui.rect(x-i*10,y,12,2,gray);
        ui.rect(x,y-j*10,2,12,gray);
    }
    if(live && inFrame(me,16))heading(ui,me,yaw);
}
} // namespace
void App::raidMap() {
    const auto &district=world(game.bits);
    const Bounds b=MapView::panel(ui.w);
    mapView.confine(b);
    const float x=b.x+b.w+24,r=ui.w-52,w=r-x;
    const bool raid=alive && !game.walking;
    const bool choose=!alive && !online;
    ui.rect(0,0,ui.w,720,{.013f,.024f,.05f},.95f);
    for(int j=0;j<3;j++)ui.rect(x+6*j,29,3,17,orange);
    ui.text(x+26,29,raid && w<390?"MAP":"DISTRICT MAP",16,white);
    if(!raid)ui.text(r,29,alive?"WALK":online?"HOST DISTRICT":"ROUTE PLANNING",14,mint,1);
    const string title=upper(district.name);
    ui.text(x,69,title,std::min(35.f,(w-(choose?94:0))/std::max(1.f,ui.measure(title,1))));
    if(choose) {
        for(int i:{0,1})if(button(r-87+i*46,68,41,i?">":"<",false,39)) {
            chooseDistrict(mapSize::cycle(game.bits.district,i?1:-1));
            mapView.reset(game.bits.district);
            return;
        }
    }
    ui.text(x,113,string(district.region)+(game.night?"   /   BLACKOUT":"   /   DUSK"),14,gray);
    ui.rect(x,145,w,1,steel);
    vector<Mark> marks;
    const Vec pos=alive?mapPosition():Vec{};
    const auto range=[&](Vec a,float right,float y) {
        const float metres=dist(a,pos);
        ui.text(right,y,to_string(int(metres+.5f))+" M",14,gray,1);
        if(metres>=1)ui.text(right-58,y,Bearing(a-pos).direction(),14,white,1);
    };
    const auto focus=[&](Vec point,float y,float h) {
        if(!Bounds{x,y,w,h}.hit(mx,my) || mapView.dragging)return false;
        if(click) {
            click=false;
            mapView.locate(b,point);
        }
        return true;
    };
    const RaidClock clock(game.time);
    ui.text(x,162,"EXTRACTIONS",16,mint);
    ui.text(r,164,raid?"DIR    RANGE       CLOSES":alive?"ALL EXITS":"ASSIGNED ON ENTRY",13,gray,1);
    float y=188;
    for(int i=0;i<int(district.exits.size());i++) {
        int ticks=raid?clock.exitTicks(game,id,i):0;
        if(ticks<0)continue;
        const auto &gate=district.exits[i];
        const bool hot=focus(gate,y,31);
        const Color tint=raid && ticks<=30*RaidClock::rate?orange:mint;
        marks.push_back({gate,gate.name,Symbol::Exit,tint,hot});
        ui.rect(x,y,w,31,hot?steel:slate,hot?.95f:.73f);
        symbol(ui,x+20,y+15,Symbol::Exit,tint);
        const float size=std::min(17.f,(w-(raid?204:140))/std::max(.1f,ui.measure(gate.name,1)));
        ui.text(x+42,y+15-size*.5f,gate.name,size,hot?tint:white);
        if(raid) {
            range(gate,r-78,y+8);
            ui.text(r-11,y+7,RaidClock::digits((ticks+RaidClock::rate-1)/RaidClock::rate),17,tint,1);
        } else if(alive)range(gate,r-11,y+8);
        else ui.text(r-12,y+8,">",15,gray,1);
        y+=34;
    }
    y+=9;
    ui.rect(x,y,w,1,steel);
    ui.text(x,y+10,"CONTRACTS",16,amber);
    auto local=contracts::local(user(),game.bits.district);
    if(alive)local.erase(std::remove_if(local.begin(),local.end(),[&](int j){
        return !(user().accepted&(1<<j));
    }),local.end());
    const int pages=std::max(1,(int(local.size())+4)/5);
    jobPage=clamp(jobPage,0,pages-1);
    if(pages>1) {
        ui.text(r-70,y+11,to_string(jobPage+1)+" / "+to_string(pages),14,gray,.5f);
        if(button(r-132,y+4,34,"<",false,27))jobPage=(jobPage+pages-1)%pages;
        if(button(r-34,y+4,34,">",false,27))jobPage=(jobPage+1)%pages;
    } else ui.text(r,y+12,local.empty()?"NONE ACTIVE":"SELECT TO LOCATE",13,gray,1);
    y+=36;
    vector<bool> tracked(district.rooms.size());
    for(int row=0;row<int(local.size());++row) {
        const int j=local[row];
        const auto &job=jobs[j];
        const int mask=1<<j;
        const bool active=user().accepted&mask, secure=user().secured&mask, done=user().done&mask;
        const bool locked=!jobOpen(j,user().done);
        bool carrying=alive && active && (pack().found&mask) &&
            (job.objective!=Objective::Recover || game.carries(id,job.item));
        const auto &home=districts[job.district];
        const auto &site=home.sites[job.site];
        Vec point=site.display();
        const char *label=job.venue[0]?job.venue:home.rooms[job.building].name;
        float radius=combatJob(job)?float(contractRadius):0.f;
        const string location=contracts::location(job)+(site.level?" upstairs":"");
        string detail=alive?location+" / "+contracts::action(job):location;
        bool searchKey=false,missingKey=false;
#ifdef DC_FULL_DISTRICTS
        if(const auto *lock=locks::mission(j)) {
            if(lock->source==game.bits.district){
                // Centre the whole candidate area, even when no key spawned.
                // This never consults live loot or the selected patrol.
                label=lock->area;
                searchKey=true;
                const auto area=contracts::searchArea(*lock);
                point=area.centre;
                radius=area.radius;
                carrying=alive && locks::carrying(game,id,lock->key);
                detail=carrying?"Extract with "+string(items[lock->key].name):string(label)+" / "+items[lock->key].name;
            } else if(active && (alive?!locks::eligible(pack(),j):!contracts::packed(user(),lock->key))){
                missingKey=true;
                detail=string("Bring ")+items[lock->key].name+" / "+districts[lock->source].name;
            }
        }
#endif
        const bool visible=row/5==jobPage;
        const bool hot=visible && focus(point,y,42);
        const bool target=!done && !secure && !carrying && !locked && (active || (!alive&&visible));
        const Color tint=target?amber:carrying||secure?mint:gray;
        if(target || hot) {
            marks.push_back({point,label,Symbol::Target,hot?amber:tint,hot,radius});
            if(!searchKey && job.building>=0)tracked[job.building]=true;
        }
        if(!visible)continue;
        const char *status=done?"DELIVERED":secure?"SECURED":carrying?"EXTRACT":searchKey?"FIND KEY":
            missingKey?"NEED KEY":active?"ACTIVE":locked?"LOCKED":"OPEN";
        ui.rect(x,y,w,42,hot?steel:slate,hot?.9f:.75f);
        symbol(ui,x+20,y+21,target?Symbol::Target:Symbol::Landmark,tint);
        ui.text(x+42,y+3,contracts::code(j)+"   "+job.name,16,done?gray:white);
        ui.text(r-11,y+4,status,13,tint,1);
        ui.text(x+42,y+23,detail,std::min(14.f,(w-(alive?152:54))/std::max(.1f,ui.measure(detail,1))),gray);
        if(alive)range(point,r-11,y+23);
        y+=45;
    }
    for(int k=0;k<int(district.rooms.size());k++) {
        const auto &room=district.rooms[k];
        if(!tracked[k])marks.push_back({room,room.name,Symbol::Landmark,white});
    }
    plot(ui,game.bits.district,b,mapView,marks,alive,pos,v.yaw);
    if(y>567 && y<=602) {
        if(alive) {
            const Bearing facing(v.yaw);
            heading(ui,{x+17,622},v.yaw);
            ui.text(x+44,615,string("FACING   ")+facing.direction()+"   "+facing.digits(),14,blue);
            if(raid)ui.text(r,615,"RAID IN PROGRESS",13,gray,1);
        } else ui.text(x,615,"Select an exit or contract to centre the map.",14,gray);
    } else if(y<=567) {
        ui.rect(x,570,w,1,steel);
        if(alive) {
            heading(ui,{x+18,604},v.yaw);
            const Bearing facing(v.yaw);
            ui.text(x+48,585,"YOUR POSITION",15,blue);
            ui.text(r,585,string("FACING   ")+facing.direction()+"  "+facing.digits(),15,white,1);
            ui.text(x+48,607,raid?"Time keeps running with the map open.":"Explore the district at your own pace.",14,gray);
        } else {
            ui.text(x,585,"FIELD NOTES",14,mint);
            ui.text(x,607,"Choose an exit or contract to inspect the route.",14,gray);
        }
    }
    if(button(b.x,650,39,"-",false,42))mapView.magnify(b,MapView::middle(b),1/1.4f);
    if(button(b.x+45,650,39,"+",false,42))mapView.magnify(b,MapView::middle(b),1.4f);
    if(button(b.x+91,650,155,"OVERVIEW   /   HOME",false,42))mapView.reset(game.bits.district);
    if(alive && button(b.x+253,650,144,"LOCATE ME   /   F",false,42))mapView.locate(b,pos);
    ui.text(b.x+b.w,663,"WHEEL   Zoom     DRAG   Pan",14,gray,1);
    const string back=mapReturn==Raid?"RESUME RAID":mapReturn==Help?"FIELD MANUAL":
                      mapReturn==Briefing?"DEPLOYMENT":"SAFEHOUSE";
    if(!alive && mapReturn!=Briefing) {
        if(button(x,650,w*.5f-4,"BACK   /   M",false,42))show(mapReturn);
        if(button(x+w*.5f+4,650,w*.5f-4,"DEPLOYMENT",true,42))show(Briefing);
    } else {
        const auto bounds=MapView::resume(ui.w);
        if(button(bounds.x,bounds.y,bounds.w,back+"    /    M",true,bounds.h))show(mapReturn);
    }
}
} // namespace dc
