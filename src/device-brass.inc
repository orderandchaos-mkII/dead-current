// Third-person arms use the same articulation as the viewmodel. A remote
// client's inventory is private. Animate only the frame revealed by sound.
namespace {
float humanScale(Item frame) {return isSidearm(frame)?.705f:.803f;}
WeaponJoint shoulderFrame(HumanPose &person,const Kit &k,const DevicePose &act,float age,bool laser) {
    const auto &mount=mounts[frameIndex(k.frame)];
    // Bring the grip back from the extended stance to reach the magazine.
    const float brace=laser ? 1.f : 1-DevicePose::ease(.241f,.565f,age);
    if(!person.crawl) {
        person.hand=blend(person.hand,person.neck+V3{.133f,-.083f,.291f},brace);
        person.aim=V3::unit(blend(person.aim,{-.109f,std::sin(person.pitch),1},brace));
    }
    if(laser)person.aim={0,std::sin(person.pitch),std::cos(person.pitch)};
    const V3 chest=person.neck+V3{.158f,person.crawl?-.036f:-.181f,.257f};
    person.hand=blend(person.hand,chest,act.lift)-person.aim*(act.setback*.00068f);
    person.aim=V3::unit(blend(person.aim,{-.64f,.147f,.707f},act.lift)+V3{0,act.rise,0});
    auto x=V3::unit(V3::cross({0,1,0},person.aim));
    auto up=V3::cross(person.aim,x);
    const float turn=act.twist-act.lift*(k.frame==Breaker?1.36f:.37f);
    const float c=std::cos(turn),s=std::sin(turn);
    WeaponJoint frame{x*c+up*s,up*c-x*s,person.aim};
    const float scale=humanScale(k.frame);
    frame.origin=person.hand-frame.turn({0,-.097f*scale,(.024f+mount.trigger*.001f)*scale});
    return frame;
}
} // namespace

void Renderer::fieldDevice(HumanPose &person,const WeaponCue &cue,bool laser) {
    Kit k{cue.frame};
    if(laser)k.parts[4]=Laser;
    k.charge=std::max(0,k.capacity()-std::max(1,cue.rounds));
    DevicePose act(k,cue.age,cue.remain,cue.span,cue.rounds);
    const auto &mount=mounts[frameIndex(k.frame)];
    const auto frame=shoulderFrame(person,k,act,cue.age,laser);
    const float scale=humanScale(k.frame);
    if(act.draw>0) {
        // In third person the belt remains in view, just above the hip.
        act.pack.origin.y*=person.crawl?.22f:.591f;
        act.pack.origin.x-=65*act.draw;
    }
    const auto left=support(k,act,mount);
    person.handling=true;
    person.guide=frame.at(left.palm*(scale*.001f));
    const auto start=data.size();
    Assembly weapon{{{*this},k},act};
    weapon.assemble(k.charge,false,false,k.ammo());
    for(size_t i=start;i<data.size();++i) {
        auto &v=data[i];
        v.p=frame.at(v.p*scale);
        v.n=frame.turn(v.n);
    }
}

namespace {
void brassModel(Renderer &r,const SpentCase &h,V3 p,bool inHand) {
    Sculpt shape{r};
    const bool tube=isShotgun(h.frame);
    const float radius=(tube?.0135f:.0085f)*(inHand?1.26f:1);
    const float half=radius*(tube?2.49f:2.01f);
    const float t=std::min(h.elapsed,h.flight+.254f);
    const float spin=h.spin+t*(tube?17:29);
    const float lift=std::sin(spin*1.4f)*(1-DevicePose::ease(h.flight-.061f,h.flight+.21f,t));
    const auto axis=V3::unit({std::sin(spin),lift,std::cos(spin)});
    const auto at=[&](float offset){return p+axis*(half*offset);};
    shape.section(at(-1),at(-.58f),radius*1.12f,radius,1,edge,7,1);
    const Color hull=tube ? burgundy : brass;
    shape.section(at(-.58f),at(1),radius,radius*.91f,1,hull,7,2);
    shape.section(at(.99f),at(1.04f),radius*.75f,radius*.75f,1,oil,7,2);
}

} // namespace

V3 SpentCase::position() const {
    if(elapsed<=0 || flight<=0)return start;
    const float rest=elapsed-flight;
    const V3 landing{contact.x,height,contact.z};
    if(rest<=0) {
        V3 p=blend(start,landing,travel>0 ? std::min(1.f,elapsed/travel) : 1.f);
        p.y=start.y+(height-start.y)*(elapsed/flight)+elapsed*(flight-elapsed)*8.27f;
        return p;
    }
    V3 p=blend(landing,stop,DevicePose::ease(0,.24f,rest));
    if(floor!=Waterway && rest<.24f) {
        const float hop=rest<.148f ? rest/.148f : (rest-.148f)/.092f;
        p.y+=hop*(1-hop)*(rest<.148f?.193f:.064f);
    }
    return p;
}

void Renderer::weaponEffects(const Game &g,float dt,int id) {
    for(int i=0;i<actors;++i) {
        auto &cue=handling[i];
        if(cue.frame==None)continue;
        const Actor &a=g.a[i];
        if(a.hp<=0 || (i<clients && a.swing.grip!=(isSidearm(cue.frame)?Grip::Short:Grip::Long))) {
            cue={};
            continue;
        }
        cue.remain=std::max(0.f,cue.remain-dt);
        cue.age=std::min(2.f,cue.age+dt);
    }
    for(auto &h:casings) {
        if(h.frame==None)continue;
        h.elapsed+=dt;
        if(h.elapsed>8)h={};
    }
    for(const auto &e:g.events) {
        if((e.kind!=Sound::Mag && e.kind!=Sound::Pulse) || e.who<0 || e.who>=actors)continue;
        const bool loading=e.kind==Sound::Mag;
        Item f=loading ? (e.tone<frameCount?frames[e.tone]:None) : reportFrame(e.tone);
        if(!loading && e.tone==3 && e.who>=clients)
            f=isFrame(handling[e.who].frame)?handling[e.who].frame:Vesper;
        if(!isFrame(f))continue;
        const float span=loading ? e.mass*.05f : 0;
        handling[e.who]={f,loading?2.f:0.f,span,span,loading?int(e.hit):0};
        if(dist(g.a[id].pos,e.pos)>22)continue;
        for(int i=0;i<(loading?2:1);i++) {
            auto path=shellContact(e,g.bits,g.time,i);
            if(path.frame==None)break;
            auto &h=*std::max_element(casings.begin(),casings.end(),[](const auto &a,const auto &b){
                return (a.frame==None?9:a.elapsed)<(b.frame==None?9:b.elapsed);
            });
            h=path;
            h.local=e.who==id;
        }
    }
}

void Renderer::drawCases(Vec eye) {
    for(const auto &h:casings) {
        if(h.frame==None || h.elapsed<h.handoff())continue;
        const V3 p=h.position();
        if(dist(eye,{p.x,p.z})<16)brassModel(*this,h,p,false);
    }
}
