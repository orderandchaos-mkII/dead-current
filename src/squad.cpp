#include "acoustic-space.hpp"
#include "audio.hpp"
#include "navigation.hpp"
#include "orders.hpp"

namespace dc {
namespace {
using Response=Bot::Response;
using Duty=Bot::Order;
using orders::decision;

bool hearsOrder(const Game &g,int caller,int partner) {
    const auto &ear=g.a[partner], &voice=g.a[caller];
    if (dist(ear.pos,voice.pos)>dialogue::carry(dialogue::Challenge)) return false;
    auto paths=acoustics(ear.pos,ear.yaw,voice.pos,g.bits);
    for (int i=0;i<paths.count;++i) {
        auto &p=paths.route[i];
        float length=p.delay*343;
        if (length<dialogue::carry(dialogue::Challenge)*p.gain*(1+.13f*length)) return true;
    }
    return false;
}

// Sample destinations only when a new order is considered. Work from a
// fixed report and the building plan, even if the quarry is long gone.
struct Manoeuvre {
    const Game &g;
    int lead,partner;
    Vec mark,look{};
    vector<Vec> path;
    float cost=1e5f;

    void consider(Vec end,Vec watch,float penalty) {
        const Vec from=g.a[partner].pos;
        if (blocked(end,g.bits,.42f) || dist(from,end)+penalty>=cost ||
            dist(end,mark)<2.5f || dist(from,end)>28 || !clear(end,watch,g.bits)) return;
        for (int j=clients;j<firstVisitor;++j) {
            const auto &ally=g.a[j];
            if (j==partner || ally.hp<=0 || ally.faction!=1)continue;
            const auto &b=g.bots[j];
            if (dist(ally.pos,end)<2 || (!b.approach.empty() && dist(b.approach.front(),end)<2))return;
        }
        vector<Vec> route;
        if (!nav::path(from,end,g.bits,route) || route.empty()) return;
        float length=0;
        Vec prior=from;
        for (auto it=route.rbegin();it!=route.rend();++it) {
            const Vec delta=*it-prior;
            const float d=delta.len();
            length+=d;
            // Reject shortcuts right past the reported threat.
            const Vec gap=mark-prior;
            const float t=clamp((gap.x*delta.x+gap.z*delta.z)/std::max(.01f,d*d),0.f,1.f);
            if (dist(mark,prior+delta*t)<2.4f || length>34) return;
            prior=*it;
        }
        if (length+penalty>=cost) return;
        cost=length+penalty;
        path=std::move(route);
        look=watch;
    }

    bool rear() {
        int zone=acoustic::roomAt(mark,g.bits);
        // An indirect sound can end right on the threshold.
        for (int i=0;i<4 && zone<0;++i)
            zone=acoustic::roomAt(mark+front(i*.5f*pi)*.86f,g.bits);
        if (zone<0) return false;
        const auto &plan=acoustic::plan(g.bits);
        const auto &room=plan.spaces[zone];
        if (room.count<2) return false;
        const auto *first=&plan.portals[room.first];
        const auto *near=first;
        const Vec from=g.a[lead].pos;
        for (int i=1;i<room.count;++i)
            if (dist(from,first[i].at)<dist(from,near->at))near=&first[i];
        for (int i=0;i<room.count;++i) {
            const auto &other=first[i];
            if (dist(near->at,other.at)<3.f || other.width<.85f) continue;
            Vec out=other.outward;
            if (out.len()<.5f) out=(other.at-room.centre)*(1.f/std::max(.1f,dist(other.at,room.centre)));
            const Vec side={-out.z,out.x};
            for (float sign:{1.f,-1.f})
                consider(other.at+out*2.5f+side*(sign*1.75f),other.at+out*.54f,
                         other.opening(g.bits)>.5f ? 0.f : 3.f);
        }
        return !path.empty();
    }

    bool flank() {
        Vec line=mark-g.a[lead].pos;
        const float d=line.len();
        if (d<5 || d>26) return false;
        line=line*(1.f/d);
        const Vec side{-line.z,line.x};
        for (float sign:{1.f,-1.f})
            for (float width:{5.f,8.f}) {
                const Vec end=mark-line*std::min(4.5f,d*.42f)+side*(sign*width);
                if (dist(end,g.a[partner].pos)>2.65f) consider(end,mark,0);
            }
        return !path.empty();
    }
};
}

namespace {
// Find a short run to hard cover. Paths use a stack, with the first
// corner at the back. A blocked street must not send a runner past the jaw.
struct EscapePath {
    vector<Vec> route;
    float length=0;
    bool screened=false;
};
EscapePath escapeRoute(const Game &g,int id,Vec danger,unsigned seed,
                       const EscapePath *lead=nullptr,bool split=false) {
    const Vec from=g.a[id].pos;
    const float gap=dist(from,danger);
    const Vec away=(from-danger)*(1.f/std::max(.1f,gap));
    const float bearing=std::atan2(away.x,-away.z);
    const float side=(seed&1) ? 1.f : -1.f;
    float best=1e6f;
    EscapePath result;
    int searches=0;
    const auto consider=[&](Vec end) {
        const float d=dist(end,from);
        if (d<4 || d>22 || dist(end,danger)<gap+2.2f || blocked(end,g.bits,.44f))return;
        if (lead) {
            const float separation=dist(lead->route.front(),end);
            if (split ? separation<9 : separation>4.6f || separation<1.35f)return;
        }
        const float top=elevation(end,g.bits)+1.66f;
        const bool screened=Ray{danger,end,elevation(danger,g.bits)+1.7f,top}.loss(g.bits,true)>0;
        if(!screened && result.screened)return;
        const float cost=d+(screened?0:22.f)-.24f*(dist(end,danger)-gap);
        if (cost>=best)return;
        EscapePath p;
        if (nav::walkable(from,end,g.bits))p.route.push_back(end);
        else if (++searches>6 || !nav::path(from,end,g.bits,p.route) || p.route.empty())return;
        Vec start=from;
        for (auto it=p.route.rbegin();it!=p.route.rend();++it) {
            const Vec delta=*it-start, to=danger-start;
            const float n=delta.len();
            p.length+=n;
            const float at=clamp((delta.x*to.x+delta.z*to.z)/std::max(.01f,n*n),0.f,1.f);
            if (p.length>24 || dist(start+delta*at,danger)<std::min(4.f,gap-.15f))return;
            start=*it;
        }
        if (lead && split) {
            const Vec u=lead->route.front()-danger,w=end-danger;
            if(u.x*w.x+u.z*w.z>.85f*u.len()*w.len())return;
        }
        if (cost+p.length-d>=best)return;
        best=cost+p.length-d;
        p.screened=screened;
        result=std::move(p);
    };
    if(lead && !split) {
        for(int i=0;i<8;++i)consider(lead->route.front()+front(i*pi*.25f)*2.4f);
    } else {
        for (float radius:{8.f,12.f,17.f})
            for (float turn:{.64f,-.64f,.07f,1.25f,-1.25f,.99f,-.99f})
                consider(from+front(bearing+side*turn)*radius);
    }
    return result;
}
}

bool Game::breakContact(int id) {
    auto &b=bots[id];
    auto &v=a[id];
    if (v.faction!=1 || b.target<clients || b.target>=firstScav || b.fleeing() ||
        b.escape.reconsider>time || b.seen!=time || b.distracted>time || held(id))return false;
    const int enemy=b.target;
    const auto &q=a[enemy];
    if(q.faction!=2 || q.hp<=0)return false;
    const Vec danger=b.goal;
    const float gap=dist(v.pos,danger);
    if (gap>(q.named()?16.f:11.f))return false;
    const bool rushed=q.named() ? q.action()==Gesture::Strike || q.action()==Gesture::Coil :
                                  (q.look&5)!=0;
    if(!rushed && gap>3.f && time-b.committed<61 && v.hp>31)return false;
    const unsigned pick=decision(raidSeed^0x19f0865u,id,time);
    b.escape.reconsider=time+145+int(pick%104);
    int partner=-1;
    float best=1000;
    int friends=0, extra=0;
    for (int j=clients;j<firstScav;++j) {
        const auto &m=bots[j];const auto &ally=a[j];
        if (j==id || ally.hp<=0 || dist(v.pos,ally.pos)>11.f)continue;
        if (ally.faction==2) {
            if (j!=enemy && sight(id,j))++extra;
            continue;
        }
        if (m.fleeing() || held(j) || m.dazed>time || m.trapped>time || !hearsOrder(*this,id,j))continue;
        ++friends;
        if (m.target>=0 && m.target!=enemy)continue;
        const float cost=dist(v.pos,ally.pos)+(m.post!=b.post?6.f:0.f);
        if (cost<best) {best=cost;partner=j;}
    }
    // If the leader is already warning this partner, let the short call
    // finish before deciding on a joint retreat. Never wait on a pounce.
    if (partner>=0 && !rushed && gap>5 && chatter[id].until>time && chatter[id].warning==enemy) {
        b.escape.reconsider=chatter[id].until+8;
        return false;
    }
    const int odds=10+int(gap<6)*13+int(rushed)*17+int(q.named())*22+int(v.hp<36)*24+
                   int(b.magAt>=0)*14+std::min(2,extra)*14+(!friends?10:0)-(v.costume()==5?7:0);
    if (int((pick>>8)%100)>=std::min(90,odds))return false;
    auto single=escapeRoute(*this,id,danger,pick);
    if (single.route.empty())return false;
    bool split=((pick>>16)%100)<(v.costume()==5?31u:51u);
    bool pair=partner>=0 && (pick>>23)%100<(v.costume()==5?86u:64u);
    EscapePath second;
    if (pair) {
        second=escapeRoute(*this,partner,danger,pick^1u,&single,split);
        auto call=split?dialogue::Bark::Split:dialogue::Bark::Together;
        // No easy rally point or clean split. If the other guard has
        // their own way out, just call a withdrawal without a formation.
        if (second.route.empty()) {
            second=escapeRoute(*this,partner,danger,pick^1u);
            if (!second.route.empty() && dist(second.route.front(),single.route.front())<1.35f)
                second.route.clear();
            split=false;
            call=dialogue::Bark::Break;
        }
        pair=!second.route.empty() && bark(id,call);
    }
    if(!pair)bark(id,dialogue::Bark::Run);
    auto start=[&](int j,int other,EscapePath &plan) {
        auto &m=bots[j];auto &e=m.escape;
        m.standDown();
        m.target=m.suspect=m.leader=m.door=-1;
        m.recognition=0;
        m.alert=true;
        m.evadeUntil=m.underFire=m.relayAt=m.until=0;
        m.response=Response::None;
        m.assignment=Directive::None;
        m.goal=danger;
        m.searchUntil=time+358;
        e.path=std::move(plan.route);
        e.partner=other;
        e.split=pair && split;
        e.stalled=0;
        e.danger=danger;
        e.doors=bits.doors;
        e.end=time+clamp(int(plan.length*18)+36,106,355);
        e.reconsider=e.end+257;
        chatter[j].replyAt=chatter[j].request=0;
        chatter[j].lastSeen=-1;
    };
    start(id,pair?partner:-1,single);
    if (pair)start(partner,id,second);
    return true;
}

bool Game::escapeHorror(int id) {
    auto &v=a[id];auto &b=bots[id];auto &e=b.escape;
    if (!b.fleeing())return false;
    v.lean=0;v.pose=0;v.braced=false;v.speed=0;
    while (!e.path.empty() && dist(v.pos,e.path.back())<.13f)e.path.pop_back();
    const bool stop=time>=e.end || e.stalled>=17 || e.path.empty() ||
                    nav::interrupted(v.pos,e.path,bits,e.doors);
    if (stop) {
        const bool blocked=!e.path.empty() && time<e.end;
        if (blocked && e.partner>=0 && a[e.partner].hp>0 && hearsOrder(*this,id,e.partner))
            bark(id,dialogue::Bark::Blocked);
        e.path.clear();
        e.partner=-1;
        // Turn back onto the last sight line. Do not march straight back
        // to the same creature, or use its position after losing sight.
        respond(id,e.danger,117);
        b.response=Response::Watch;
        b.returning=true;
        return true;
    }
    if(nav::shortcut(*this,id,e.path,e.path.front(),4.76f,nav::Intent::Hurry))return true;
    const Vec from=v.pos,step=e.path.back()-from;
    orders::face(v,e.path.back(),9.f);
    walkNpc(id,step*(std::min(1.f,4.76f*tick/std::max(.001f,step.len()))));
    const float moved=dist(from,v.pos);
    e.stalled=moved<.001f ? e.stalled+1 : 0;
    v.speed=moved/tick;
    b.walk+=moved;
    if (b.walk>1.25f) {
        b.walk=0;
        emit(Sound::Step,id,v.pos,.96f,14);
    }
    return true;
}

// A magazine change can leave a gap in a firing line. Ask a ready partner
// to hold that lane. They still have to recognise the target themselves.
bool Game::coverReload(int id,int ticks) {
    const auto &v=a[id];
    const auto &b=bots[id];
    if (v.faction!=1 || b.magAt!=time || b.target<0 || a[b.target].hp<=0 ||
        b.fleeing() || b.distracted>time || b.responding(time) || time-b.seen>12)return false;
    int partner=-1;
    float best=1e5f;
    for (int j=clients;j<firstVisitor;++j) {
        const auto &other=a[j];
        const auto &m=bots[j];
        if (j==id || other.hp<=0 || other.faction!=1 || m.fleeing() || m.joining ||
            m.responding(time) || m.dazed>time || m.trapped>time || m.distracted>time ||
            m.magAt>=0 || m.underFire>time || m.usingCover() || held(j) ||
            !isFrame(m.issued.frame) || m.firedRounds>=m.issued.fullShots() ||
            (m.target>=0 && m.target!=b.target) || !clear(other.pos,b.goal,bits) ||
            !hearsOrder(*this,id,j))continue;
        const float cost=dist(v.pos,other.pos)+(m.target<0?5.f:0.f)+(m.post==b.post?0.f:6.f);
        if (cost<best) {partner=j;best=cost;}
    }
    if (partner<0 || !commandVoice(id,Directive::Cover))return false;
    auto &m=bots[partner];
    m.standDown();
    respond(partner,b.goal,ticks+20);
    m.leader=id;
    m.reportUntil=m.searchUntil;
    m.report=b.goal;
    m.assignment=Directive::Cover;
    m.response=Response::Watch;
    m.order=Duty::Hold;
    m.planAt=m.reportUntil;
    m.relayAt=0;
    return true;
}

// A posted guard can relay a confirmed sighting by radio. A sound alone
// only warrants a local exchange, with no chain of relayed investigations.
bool Game::assignSupport(int id,int partner,Vec point,bool confirmed) {
    auto &b=bots[id], &m=bots[partner];
    const bool warden=a[id].costume()==5;
    const unsigned pick=decision(raidSeed^0xa10654u,id,time+partner);
    const bool mobile=!m.sentry && a[partner].hp>27;
    const bool checking=b.response==Response::Check || b.response==Response::Rush;
    Directive job=Directive::Hold;
    Manoeuvre move{*this,id,partner,point,{},{}};
    if (mobile && pick%100<(warden?84u:41u) && move.rear()) job=Directive::Rear;
    else if (mobile && confirmed && (pick>>8)%100<(warden?78u:45u) && move.flank()) job=Directive::Flank;
    else if (!confirmed && checking && (pick>>16)%3!=0) job=Directive::Cover;
    else if (mobile && (pick>>16)%5!=0) job=Directive::Check;
    // Give a free teammate time to act. No orders through a sealed
    // wall, and no vocal order to an empty street.
    const bool local=hearsOrder(*this,id,partner);
    const bool spoken=local && commandVoice(id,job);
    if (!confirmed && !spoken) return false;
    const bool moving=job==Directive::Rear || job==Directive::Flank;
    m.standDown();
    m.evadeUntil=m.until=m.relayAt=0;
    int duration=clamp(193+int(dist(a[partner].pos,point)*27),270,660);
    if (moving) {
        // A flanker slows to a walk near the exit. Budget for the last
        // few metres at that speed, including short turns around a partner.
        float slow=std::min(move.cost,orders::approachRadius);
        float extra=slow*(1.f/orders::quietPace-1.f/orders::postPace);
        duration=clamp(262+int(move.cost*24+extra/tick),370,1020);
    }
    respond(partner,point,duration);
    m.leader=id;
    m.reportUntil=m.searchUntil;
    m.report=point;
    m.assignment=job;
    if (spoken) {
        chatter[partner].replyAt=chatter[id].until+14+partner%12;
        chatter[partner].replyTo=id;
    } else if (local && confirmed && chatter[id].until>time) {
        // A sighting can take the first voice slot. A confirmed radio
        // dispatch can be repeated locally only while the job is current.
        auto &s=chatter[id];
        s.helper=partner;
        s.pending=job;
        s.dispatchAt=s.until+18;
    }
    m.assistAt=m.reportUntil+193;
    m.nextOrder=b.nextOrder=time+490;
    if (moving) {
        m.approach=std::move(move.path);
        m.approachDoors=bits.doors;
        m.postMove=move.look;
        m.order=Duty::Skirt;
        m.planAt=m.reportUntil;
    } else if (job==Directive::Check) {
        m.response=confirmed && (pick&1) ? Response::Rush : Response::Check;
        m.pauseUntil=0;
    } else {
        m.response=Response::Cover;
        watchFromCover(partner);
    }
    if (!confirmed && job!=Directive::Cover) b.response=Response::Cover;
    return true;
}

void Game::relayOrder(int id) {
    auto &s=chatter[id];
    const int partner=s.helper;
    const auto job=s.pending;
    s.dispatchAt=0;
    if (partner<clients || partner>=firstVisitor || a[partner].hp<=0 || held(partner))return;
    const auto &m=bots[partner];
    if (m.leader!=id || !m.responding(time) || m.assignment!=job || m.fleeing() ||
        m.dazed>time || m.trapped>time || m.target>=0 || !hearsOrder(*this,id,partner) ||
        ((job==Directive::Flank || job==Directive::Rear) && m.approach.empty()))return;
    if (commandVoice(id,job)) {
        chatter[partner].replyAt=s.until+19;
        chatter[partner].replyTo=id;
    }
}

void Game::coordinate(int id) {
    auto &b=bots[id];
    const bool warden=a[id].costume()==5;
    if (b.fleeing() || b.post<0 || b.nextOrder>time || b.responding(time) || b.target>=0 ||
        b.shotHeard!=time || !b.investigating() || b.heard!=time || held(id)) return;
    const unsigned roll=decision(raidSeed^0x3c984fu,id,time);
    if (roll%100>=(warden?84u:37u)) return;
    int helper=-1;
    float best=1000;
    for (int j=clients;j<firstVisitor;++j) {
        auto &other=a[j];auto &m=bots[j];
        if (j==id || other.hp<=0 || other.faction!=1 || m.post!=b.post || m.joining || m.fleeing() ||
            m.target>=0 || m.responding(time) || m.nextOrder>time || m.usingCover() ||
            m.trapped>time || m.dazed>time || m.distracted>time || m.underFire>time ||
            time-m.seen<65 || held(j) || !hearsOrder(*this,id,j)) continue;
        const float score=dist(a[id].pos,other.pos)+(m.sentry?6.f:0.f)+float(decision(roll,j,1)%6);
        if (score<best) {best=score;helper=j;}
    }
    if (helper>=0) assignSupport(id,helper,b.goal,false);
}
} // namespace dc
