#include "horror-space.hpp"

namespace dc {
namespace {
constexpr int ringingTicks=445, returnTicks=90*60;

bool atReceiver(const Actor &person,const Telephone &phone,WorldState bits) {
    Vec offset=person.pos-phone.pos;
    return offset.len()<=1.9f &&
           offset.x*phone.facing.x+offset.z*phone.facing.z>.12f &&
           clear(person.pos,phone.pos+phone.facing*(mapSize::full?.46f:.32f),bits);
}
void leaveParcel(Game &g,int site,Item item) {
    // A delivery joins the unseen contents. Someone watching an open case
    // still has to search the new space, even if they emptied it earlier.
    for(int k=site;k<=site+1 && k<int(g.loot.size());++k) {
        auto &bag=g.loot[k].bag;
        Bag prior=bag;
        if(bag.add(item,1)) {
            g.stockChanged(k,prior);
            return;
        }
    }
}
void remote(Game &g,int k,int take) {
    auto &s=g.switchboard;
    auto &w=world(g.bits);
    switch(take) {
    case handset::Lastcar: case handset::Freight: case handset::Shift: case handset::Third:
        s.liftUntil=g.time+Exchange::liftTicks;
        g.emit(Sound::Door,-1,s.cage(g.bits),.7f,44);
        g.emit(Sound::Note,-1,s.cage(g.bits),.62f,2);
        break;
    case handset::Switch: case handset::Dial: case handset::Absence:
        if(s.callback>=0)break;
        for(int n=1;n<telephoneCount(g.bits);++n) {
            int target=(k+n)%telephoneCount(g.bits);
            if(s.lines[target].connected())continue;
            s.returnAt=g.time+175;
            s.callback=int8_t(target);
            s.lines[target].quietUntil=0;
            break;
        }
        break;
    case handset::Answer:
        // Three knocks at a second receiver. The matching click comes
        // from the recorder at the works, not from this phone.
        leaveParcel(g,3,Idol);
        g.emit(Sound::Clink,-1,w.sites[3],1);
        if(!open(g.bits,2))g.shiftDoor(2);
        break;
    case handset::Store: case handset::Flood: {
        int door=take==handset::Store?4:g.bits.district?6:12;
        if(!open(g.bits,door))g.shiftDoor(door);
        leaveParcel(g,door,take==handset::Store?NightGlass:Antiserum);
        g.emit(Sound::Clink,-1,w.doors[door],.76f);
        break;
    }
    default:break;
    }
}
} // namespace

void CallDeck::shuffle(unsigned seed) {
    // Separate stream so one conversation never changes a patrol or loot roll.
    std::mt19937 engine(seed^(0xe7d684afU+pass++*0x9e3779b9U));
    for(unsigned i=0;i<order.size();++i) {
        unsigned slot=engine()%(i+1);
        order[i]=order[slot];
        order[slot]=uint8_t(i);
    }
    cursor=0;
}
int CallDeck::next(unsigned seed,WorldState state) {
    for(;;) {
        if(cursor==handset::Count)shuffle(seed);
        int k=order[cursor++];
        if(k==handset::Answer)continue;
        if(state.district && (k==handset::Store || k==handset::Lastcar || k==handset::Third))continue;
        return k;
    }
}

Vec Exchange::cage(WorldState state) {
#ifdef DC_FULL_DISTRICTS
    return trial::layout(state.district).lifts.front().pos;
#else
    return state.district ? Vec{18,-3.82f} : Vec{0,-11.18f};
#endif
}
bool Exchange::platform(Vec p,int time,WorldState state) const {
    const Vec d=p-cage(state);
    return liftUntil>time && std::abs(d.x)<1.26f && std::abs(d.z)<1.14f;
}
bool Exchange::ringing(int k,int now,WorldState state) const {
    if(k<0 || k>=telephoneCount(state) || lines[k].connected() || lines[k].quietUntil>now)return false;
    if(k==callback)return now>=returnAt && now<returnAt+returnTicks;
    int elapsed=exchanges[state.district][k].beat(now);
    return elapsed>=0 && elapsed<ringingTicks;
}
bool Exchange::valid(int now,WorldState state) const {
    const int count=telephoneCount(state);
    if(callback<-1 || callback>=count || (callback<0)!=(returnAt==0) ||
       (returnAt && (returnAt>now+175 || returnAt+returnTicks<=now)) ||
       (liftUntil && (liftUntil<=now || liftUntil>now+liftTicks)))return false;
    unsigned busy=0;
    for(int k=0;k<3;k++) {
        const auto &line=lines[k];
        if(line.listener<-1 || line.listener>=clients || line.recording>=handset::Count ||
           line.replacing< -1 || line.replacing>=clients || line.reserved ||
           line.began<0 || line.began>now+Connection::lower || line.quietUntil<0 ||
           line.quietUntil>now+1800 || (k>=count && (line.connected() || line.quietUntil)))return false;
        if(line.replacing>=0) {
            if(k>=count || line.connected() || line.recording || line.began<=now ||
               line.began>now+Connection::lower || (busy&(1u<<line.replacing)))return false;
            busy|=1u<<line.replacing;
            continue;
        }
        if(!line.connected()) {
            if(line.began || line.recording)return false;
            continue;
        }
        if(k==callback || line.began>now || line.end()<=now ||
           line.quietUntil<line.end() || (busy&(1u<<line.listener)))return false;
        busy|=1u<<line.listener;
    }
    return true;
}

bool Game::canAnswer(int id,int k) const {
    if(k<0 || k>=telephoneCount(bits) || id<0 || id>=clients || a[id].hp<=0 || a[id].deck>1.2f || held(id))return false;
    auto &line=switchboard.lines[k];
    if(line.connected())return line.listener==id;
    if(switchboard.carried(id,time) || p[id].reload>0 || a[id].swing.frame || a[id].pose==2)return false;
    if(!switchboard.ringing(k,time,bits))return false;
    auto &phone=exchanges[bits.district][k];
    if(!atReceiver(a[id],phone,bits))return false;
    Vec f=front(a[id].yaw),offset=phone.pos-a[id].pos;
    return f.x*offset.x+f.z*offset.z>.2f*offset.len();
}
bool Game::answer(int id,int k) {
    if(!canAnswer(id,k))return false;
    if(switchboard.lines[k].connected())hangup(k,false);
    else connect(id,k,k==switchboard.callback ? int(handset::Answer) : callDeck.next(raidSeed,bits));
    return true;
}
void Game::connect(int id,int k,int take) {
    auto &s=switchboard;
    auto &line=s.lines[k];
    if(k==s.callback) {s.callback=-1;s.returnAt=0;}
    line={};
    line.listener=int8_t(id);
    line.began=time;
    line.recording=uint8_t(take);
    line.quietUntil=line.end()+510;
    // Reserve the same one draw as a discovery. Other raiders can answer
    // calls or rummage during this one without duplicating the encounter.
    if(invocation.remaining>0 && invocation.pending<0) {
        invocation.pending=id;
        invocation.remaining=0;
    }
    auto pos=exchanges[bits.district][k].pos;
    emit(Sound::Clink,id,pos,.82f);
    events.back().tone=2;
    hear(pos,10.f,id,false,Noise::Gear);
}
void Game::hangup(int k,bool complete) {
    auto &s=switchboard;
    const auto old=s.lines[k];
    if(!old.connected())return;
    int id=old.listener;
    s.lines[k]={};
    s.lines[k].quietUntil=old.quietUntil;
    int returning=int(std::round(old.raised(time)*Connection::lower));
    if(a[id].hp>0 && !held(id) && returning) {
        s.lines[k].replacing=int8_t(id);
        s.lines[k].began=time+returning;
    } else {
        emit(Sound::Clink,-1,exchanges[bits.district][k].pos,.61f);
        events.back().tone=3;
    }
    if(complete) {
        if(s.answered<255)++s.answered;
        remote(*this,k,old.recording);
        if(invocation.pending!=id)tuneIn(id,old.recording,exchanges[bits.district][k].pos);
    }
    if(invocation.pending!=id)return;
    invocation.pending=-1;
    auto *rule=Invocation::pick(Trigger::Receiver,raidSeed+old.began);
    if(!rule || a[id].hp<=0 || held(id) || p[id].result || !invoke(*rule,id))
        invocation.remaining=1;
}
void Game::phones() {
    auto &s=switchboard;
#ifdef DC_FULL_DISTRICTS
    // The safety edge holds the shutter up until the last body is out.
    // It never extends the extraction deadline.
    const int left=int(s.liftUntil)-time;
    if(left>44)bits.liftTravel=uint8_t(std::min(44,int(bits.liftTravel)+1));
    else if(bits.liftTravel) {
        const auto &pad=trial::layout(bits.district).lifts.front();
        bool occupied=false;
        for(const auto &v:a)if(v.hp>0&&inside(v.pos,Block{pad.pos,3.31f,3.81f,3.f},v.faction==2?nav::body(v).radius:.48f)){
            occupied=true;
            break;
        }
        if(!occupied) {
            if(bits.liftTravel==44)emit(Sound::Door,-1,s.cage(bits),.56f,44);
            --bits.liftTravel;
        }
    }
#endif
    if(s.liftUntil && s.liftUntil<=time) {
        s.liftUntil=0;
#ifndef DC_FULL_DISTRICTS
        emit(Sound::Door,-1,s.cage(bits),.56f,44);
#endif
    }
    if(s.callback>=0 && s.returnAt+returnTicks<=time) {s.callback=-1;s.returnAt=0;}
    for(int k=0;k<telephoneCount(bits);++k) {
        auto &line=s.lines[k];
        const auto &phone=exchanges[bits.district][k];
        if(!line.connected()) {
            if(line.replacing>=0 && (time>=line.began || a[line.replacing].hp<=0 || held(line.replacing))) {
                emit(Sound::Clink,-1,phone.pos,.71f);
                events.back().tone=3;
                line.began=0;line.replacing=-1;
            }
            if(time>=line.quietUntil)line.quietUntil=0;
            continue;
        }
        const int id=line.listener;
        if(a[id].hp<=0 || held(id) || !atReceiver(a[id],phone,bits))hangup(k,false);
        else if(time>=line.end())hangup(k,true);
    }
}
} // namespace dc
