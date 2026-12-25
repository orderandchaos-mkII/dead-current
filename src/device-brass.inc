// Third-person arms use the same articulation as the viewmodel. A remote
// client's inventory is private. Animate only the frame revealed by sound.
namespace {
float humanScale(Item frame) {return isSidearm(frame)?.705f:.803f;}
WeaponJoint shoulderFrame(HumanPose &person,const Kit &k,const DevicePose &act,float age,bool laser) {
    const auto &mount=mounts[frameIndex(k.frame)];
    const V3 chest=person.neck+V3{.158f,person.crawl?-.036f:-.181f,.257f};
    const V3 ready=person.neck+V3{.133f,-.083f,.291f};
    WeaponJoint frame;
    if(laser) {
        const auto &hit=person.melee;
        const float swing=clamp(hit.prepare+hit.drive+hit.follow,0.f,1.f);
        if(!person.crawl)person.hand=blend(ready,person.hand,swing);
        const auto tilt=handlingAngles(k,act,hit);
        const auto grip=WeaponJoint::pose({},tilt.roll,tilt.pitch,tilt.yaw);
        const auto look=WeaponJoint::pose({},0,-person.pitch);
        frame={look.turn(grip.x),look.turn(grip.y),look.turn(grip.z)};
        person.aim=frame.z;
        person.hand=blend(person.hand,chest,act.lift)-person.aim*(act.setback*.00068f);
    } else {
        if(!person.crawl) {
            const float brace=1-DevicePose::ease(.241f,.565f,age);
            person.hand=blend(person.hand,ready,brace);
            person.aim=V3::unit(blend(person.aim,{-.109f,std::sin(person.pitch),1},brace));
        }
        person.hand=blend(person.hand,chest,act.lift)-person.aim*(act.setback*.00068f);
        person.aim=V3::unit(blend(person.aim,{-.64f,.147f,.707f},act.lift)+V3{0,act.rise,0});
        auto x=V3::unit(V3::cross({0,1,0},person.aim));
        auto up=V3::cross(person.aim,x);
        const float turn=act.twist-act.lift*(k.frame==Breaker?1.36f:.37f);
        const float c=std::cos(turn),s=std::sin(turn);
        frame={x*c+up*s,up*c-x*s,person.aim};
    }
    if(person.over>0) {
        person.carryWeapon(person.hand,person.aim);
        const V3 side=V3::unit(V3::cross({0,1,0},person.aim));
        frame={side,V3::cross(person.aim,side),person.aim};
    }
    const float scale=humanScale(k.frame);
    frame.origin=person.hand-frame.turn({0,-.138f*scale,(.011f+mount.trigger*.001f)*scale});
    return frame;
}

struct FieldPose {
    Kit kit;
    DevicePose action;
    WeaponJoint joint;
};
FieldPose fieldPose(HumanPose &person,const WeaponCue &cue,bool laser) {
    Kit k{cue.frame};
    // Only the barrel class and suppression flag travel with a report.
    // Use the common sleeve for either suppressor on a remote silhouette.
    if(cue.timbre&4)k.parts[2]=Hush;
    if(cue.timbre&8)k.parts[8]=Stub;
    if(cue.timbre&16)k.parts[8]=Lance;
    if(laser)k.parts[4]=Laser;
    else if(cue.railTorch)k.parts[items[Torch].slot]=Torch;
    k.charge=std::max(0,k.capacity()-std::max(1,cue.rounds));
    DevicePose act(k,cue.age,cue.remain,cue.span,cue.rounds);
    return {k,act,shoulderFrame(person,k,act,cue.age,laser || cue.railTorch)};
}
} // namespace

void Renderer::fieldDevice(HumanPose &person,const WeaponCue &cue,bool laser,bool detail) {
    auto [k,act,frame]=fieldPose(person,cue,laser);
    const auto &mount=mounts[frameIndex(k.frame)];
    const float scale=humanScale(k.frame);
    if(act.swing>0) {
        // Shift the belt for the distant view only after the cell has
        // cleared its guide. The insertion axis stays exact in both views.
        act.pack.origin.y*=1-(person.crawl?.78f:.409f)*act.swing;
        act.pack.origin.x-=65*act.swing;
    }
    const auto left=support(k,act,mount);
    person.handling=true;
    person.guide=frame.at(left.palm*(scale*.001f));
    const auto start=data.size();
    Assembly weapon{{{*this},k},act};
    if(detail)weapon.assemble(k.charge,false,cue.railTorch,k.ammo());
    else {
        // At distance keep the barrel hinge and lens, without paying for
        // a full assembly or leaving the beam beside a generic weapon.
        const bool pistol=isSidearm(k.frame);
        weapon.band(0,0,pistol?-49:-240,pistol?140:221,58,53,lead,6,3);
        weapon.move(act.hinge,[&]{
            weapon.band(0,0,pistol?135:211,mount.muzzle,42,28,oil,6,2);
            const auto [x,y,z]=laserMount(weapon.kit.frame);
            weapon.band(x,y,z,z+laserGlass-3,21,21,brass,4,3);
            weapon.band(x,y,z+laserGlass-3,z+laserGlass,12,12,pink,4,2,1);
        });
        for(size_t i=start;i<data.size();++i)data[i].p=data[i].p*.001f;
    }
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
        auto &last=handling[e.who];
        const bool same=last.frame==f;
        const uint8_t tone=loading ? (same?last.timbre:0) : e.timbre;
        // A twin shotgun alternates barrels until its hinge opens.
        const int twin=f==Toll && same && !last.span && last.rounds==1 ? 2:1;
        last={f,loading?2.f:0.f,span,span,loading?int(e.hit):f==Toll?twin:0,tone,
                         unsigned(e.who+1)*19349663u ^ (e.take+1u)*2654435761u};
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
