// Third-person arms share the first-person weapon's joints. A shot or
// reload animates the model already visible in the movement snapshot.
namespace {
float humanScale(Item frame) {return isSidearm(frame)?.705f:.803f;}
WeaponJoint shoulderFrame(HumanPose &person,const Kit &k,const DevicePose &act,float age,bool laser) {
    const auto &mount=mounts[frameIndex(k.frame)];
    const float scale=humanScale(k.frame);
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
    if(person.sighted>0 && !person.over) {
        // Raise the sights to the eye about a point at the shoulder.
        // Suppress the lift during a strike or while feeding the gun.
        const auto &hit=person.melee;
        const float t=person.sighted*(1-act.lift)*clamp(1-hit.prepare-hit.drive-hit.follow,0.f,1.f);
        const float depth=isSidearm(k.frame)?.417f:.284f;
        const float height=(.138f+(k.zoom()?.128f:.096f))*scale;
        const V3 target{person.head.x+.046f,person.head.y+depth*std::sin(person.pitch)-height,
                        person.neck.z+depth*std::cos(person.pitch)};
        const auto sight=WeaponJoint::pose({},0,-person.pitch-act.rise,-.017f);
        person.aim=V3::unit(blend(frame.z,sight.z,t));
        person.hand=blend(person.hand,target-person.aim*(act.setback*.00068f),t);
        frame.x=V3::unit(V3::cross(blend(frame.y,sight.y,t),person.aim));
        frame.y=V3::cross(person.aim,frame.x);
        frame.z=person.aim;
    }
    if(person.heave.brace>0) {
        const float drop=person.heave.brace;
        const auto rest=person.neck+V3{.293f,person.crawl?-.11f:-.381f,.141f};
        person.hand=blend(person.hand,rest,drop);
        person.aim=V3::unit(blend(person.aim,{.47f,person.crawl?.015f:-.67f,.58f},drop));
        const auto side=V3::unit(V3::cross({0,1,0},person.aim));
        frame={side,V3::cross(person.aim,side),person.aim};
    }
    if(person.over>0) {
        person.carryWeapon(person.hand,person.aim);
        const V3 side=V3::unit(V3::cross({0,1,0},person.aim));
        frame={side,V3::cross(person.aim,side),person.aim};
    }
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
    if(cue.gun.frame==cue.frame)k=cue.gun.model();
    else {
        // Use the shot's winding when the fitted model has already changed.
        if(hasCoil(k.frame) && (cue.timbre&3)<std::size(windings))
            k.parts[coilSlot]=windings[cue.timbre&3].part;
        k.parts[2]=cue.muzzle;
        if(cue.timbre&8)k.parts[8]=Stub;
        if(cue.timbre&16)k.parts[8]=Lance;
    }
    if(laser)k.parts[4]=Laser;
    else if(cue.railTorch)k.parts[items[Torch].slot]=Torch;
    k.charge=std::max(0,k.capacity()-std::max(1,cue.rounds));
    DevicePose act(k,cue.age,cue.remain,cue.span,cue.rounds);
    return {k,act,shoulderFrame(person,k,act,cue.age,laser || cue.railTorch)};
}
// At street distance keep the receiver, grip and feed in the same
// sockets as the full assembly. All measurements here are millimetres.
void distantWeapon(Assembly &gun,bool lit) {
    const auto &k=gun.kit;
    const auto &m=gun.mount;
    const auto &act=gun.pose;
    const bool pistol=gun.small,twin=k.frame==Toll,pump=k.frame==Breaker;
    const bool coil=hasCoil(k.frame);
    const float rear=pistol?-57.f:-78.f-m.tail;
    const float tip=pistol?m.tip-16:twin?194.f:pump?279.f:k.frame==Keel?314.f:245.f;
    const float wide=pistol?44.f:twin?72.f:60.f;
    const auto start=gun.r.data.size();
    gun.shell(0,0,rear,tip,wide,pistol?44:54,17,gun.enamel);
    for(float side:{-1.f,1.f})
        gun.side(side*(wide+1),2,rear+32,pistol?62:105,14,gun.glow,1,6);
    gun.section({0,-28,m.trigger+30},{0,-218,m.trigger-9},36,33,1.34f,
                k.has(Walnut)?walnut:lead,5,2);
    if(k.parts[7]!=None) {
        gun.band(0,-33,rear-148,rear+4,23,23,slate,5);
        gun.shell(0,-103,rear-222,rear-133,39,75,23,k.has(Cradle)?walnut:lead);
    }
    if(k.zoom()) {
        const float end=k.has(Horizon)?248.f:k.has(Pinpoint)?70.f:180.f;
        gun.band(0,128,-16,end,58,59,lead,7,3);
        gun.band(0,128,end-25,end+1,64,64,brass,7);
        gun.section({0,46,34},{0,98,34},36,32,1.2f,oil,4);
    }
    if(coil) {
        gun.move(act.pack,[&]{
            const float depth=m.heelY-(k.has(SpineMag)?108:k.has(WellMag)?84:0);
            gun.section({0,-45,m.feed},{0,depth,m.feed},50,44,1.15f,lead,6,2);
            gun.section({0,depth+34,m.feed},{0,depth+19,m.feed},46,46,1.17f,gun.glow,6,0,1);
        });
        if(k.parts[1]!=None)gun.band(-74,-4,19,117,k.has(Drum)?72:48,48,brass,6,3);
    }
    gun.move(act.hinge,[&]{
        const V3 end=barrelTip(k,k.charge);
        const float base=m.thread+(k.has(Lance)?extension:0);
        if(twin)for(float x:{-37.f,37.f})gun.band(x,6,tip-20,base,36,31,lead,6,2);
        else gun.band(0,end.y,tip-21,base,37,26,oil,6,2);
        if(coil) {
            gun.band(0,0,tip-3,m.tip,61,47,lead,7);
            for(int i=1;i<=3;++i) {
                const float z=tip+(m.tip-tip)*(.21f*i);
                gun.band(0,0,z,z+17,62-i*2,62-i*2,gun.glow,7,0,1);
            }
        }
        if(pump) {
            gun.band(0,-56,tip-12,m.tip,27,26,slate,5,2);
            const float slide=m.slide*act.pump;
            gun.band(0,-48,349-slide,519-slide,53,51,lagoon,7,3);
        }
        if(k.parts[6]!=None) {
            const float z=m.fore-m.slide*act.pump;
            gun.section({0,-13,z},{0,-248,z-(k.has(Rake)?40.f:0.f)},36,26,1.2f,lead,5,2);
        }
        if(k.parts[2]!=None)gun.band(0,end.y,base-5,end.z,54,k.has(Choke)?41:54,
                                     k.has(Veil)?indigo:k.has(Surge)?brass:lead,7,3);
        else gun.band(0,end.y,base-32,base,twin?68:37,twin?68:37,brass,7,3);
        if(k.has(Laser) || k.has(Torch)) {
            const auto [x,y,z]=laserMount(k.frame);
            gun.section({0,y,z+31},{x,y,z+31},22,22,1,slate,4);
            gun.band(x,y,z,z+laserGlass-3,23,23,brass,5,3);
            gun.band(x,y,z+laserGlass-3,z+laserGlass,14,14,k.has(Laser)?pink:edge,4,2,k.has(Laser)||lit);
        }
    });
    for(size_t i=start;i<gun.r.data.size();++i) {
        auto &v=gun.r.data[i];
        v.p=v.p*.001f;
        v.paint=v.p;
    }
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
    if(!person.near)weapon.finish=0;
    if(detail) {
        weapon.assemble(k.shots(),true,cue.railTorch,k.ammo(),false);
        if(person.near && !person.over && isFrame(cue.gun.frame)) {
            Grasp brace;
            if(person.heave.reach>0) {
                brace=person.heave.masked?maskHand(person.filter,person.heave.grasp):braceHand(person.bracingWrist());
                const WeaponJoint joint=frame;
                brace.each([&](V3 p) {
                    auto d=p-joint.origin;
                    auto along=[&](V3 axis){return (axis.x*d.x+axis.y*d.y+axis.z*d.z)*1000/scale;};
                    return V3{along(joint.x),along(joint.y),along(joint.z)};
                });
            }
            const auto [trigger,support]=gloves(weapon,HandTravel({},1),nullptr,&brace,person.heave.reach);
            person.gloved=true;
            person.triggerWrist=frame.at(trigger*(scale*.001f));
            person.guide=frame.at(support*(scale*.001f));
        }
    }
    else distantWeapon(weapon,cue.railTorch);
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
        const Item muzzle=loading ? (same?last.muzzle:None) : e.muzzle;
        // A twin shotgun alternates barrels until its hinge opens.
        const int twin=f==Toll && same && !last.span && last.rounds==1 ? 2:1;
        last={f,loading?2.f:0.f,span,span,loading?int(e.hit):f==Toll?twin:0,tone,
                         unsigned(e.who+1)*19349663u ^ (e.take+1u)*2654435761u};
        last.muzzle=muzzle==None && (tone&4)?Hush:muzzle;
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
    for(int i=0;i<actors;++i) {
        const auto &a=g.a[i];
        if(i!=id && a.hp>0 && a.faction!=2 && isFrame(a.weapon.frame) && a.swing.grip!=Grip::Fists)
            handling[i]=handling[i].carriedBy(a);
    }
}

void Renderer::drawCases(Vec eye) {
    for(const auto &h:casings) {
        if(h.frame==None || h.elapsed<h.handoff())continue;
        const V3 p=h.position();
        if(dist(eye,{p.x,p.z})<16)brassModel(*this,h,p,false);
    }
}
