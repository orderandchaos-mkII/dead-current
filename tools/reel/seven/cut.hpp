#pragma once
#include <cmath>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace warnings {
// One three-beat attack per creature in the square cast film. Slot and
// frame address the original 30 Hz animation studies in turntables/.
struct Study {
    int slot,start;
    const char *name;
    int color;
};
constexpr Study lineup[]{
    {6,341,"NIGHT OPERATOR",0xeaff43},
    {2,387,"HALO",0x55e4ff},
    {9,376,"LOST PROPERTY MAN",0xffb53a},
    {8,339,"RELAY HART",0x53f5d5},
    {0,378,"RASP",0xff5981},
    {11,339,"TRANSFORMER MOTH",0x46e0fc},
    {12,335,"TOLL COLLECTOR",0xebf34b},
    {1,382,"VENIN",0xff60a9},
    {7,339,"THE LISTENER",0x5bfad2},
    {10,350,"NIGHT BELL",0xff5289},
    {3,384,"CANKER",0xd3fa4d},
    {13,341,"THE NEGATIVE",0xd081f7},
    {14,343,"KILN OX",0xffac34},
    {5,309,"UNDERTIDE",0x51e3ff},
    {4,236,"THE CHOIR",0xff4666},
};

// Times are frames at 30 fps. The seven title colours double as the chapter
// colours on the closing spread. The number is the order in this cut.
struct Subject {
    int id;
    const char *top,*bottom,*warning;
    int pigment, strike;
};
constexpr Subject cast[]{
    {2,"RELAY","HART","CUT SIDEWAYS",0x46efd7,17},
    {1,"THE","LISTENER","FIND SOLID COVER",0xff578b,33},
    {3,"LOST PROPERTY","MAN","DODGE THE SLAM",0xffb235,8},
    {4,"NIGHT","BELL","JUMP BOTH WAVES",0xff549d,27},
    {7,"THE","NEGATIVE","LEAVE THE MARK",0xcf8cff,35},
    {5,"TRANSFORMER","MOTH","LEAD IT TO THE NEXT LAMP",0x50e5fe,16},
    {9,"THE","CHOIR","DODGE THE RUSH",0xff435b,28}
};
struct Chapter {
    Subject who;
    int index,start,action,end,trim;
    int hit() const {return action+36-trim;}
    int attack() const {return action+who.strike-trim;}
    int release() const {return who.id==9?end-20:-1;}
    int roll(int f) const {
        if(f<action)return int(std::round(47.*(f-start)/(action-1-start)));
        int n=f-action+trim;
        // The short cut drops a moment on each side of the POV. The
        // impact and the throw are still the complete original events.
        if(trim && who.id==9) {
            if(n>=61)n+=12;
            else if(n>=46)n+=4;
        }
        return 60+n;
    }
};
struct Cut {
    bool shortFilm;
    int intro,frames,title;
    std::vector<Chapter> chapters;
    explicit Cut(bool teaser):shortFilm(teaser),intro(teaser?12:36),frames(teaser?450:900){
        int f=intro;
        for(auto s:cast) {
            if(teaser && (s.id==1 || s.id==4 || s.id==5))continue;
            int end=f+(teaser?90:108);
            if(s.id==9)end+=teaser?24:36;
            chapters.push_back({s,int(chapters.size())+1,f,f+(teaser?36:48),end,teaser?6:0});
            f=end;
        }
        title=f;
        if(frames-title!=(teaser?54:72))throw std::runtime_error("Wrong picture length");
    }
    void cues(std::ostream &out) const {
        out<<frames<<' '<<title<<'\n';
        for(const auto &c:chapters)out<<c.who.id<<' '<<c.start<<' '<<c.action<<' '<<c.attack()
            <<' '<<c.hit()<<' '<<c.release()<<' '<<c.end<<'\n';
    }
};
} // namespace warnings
