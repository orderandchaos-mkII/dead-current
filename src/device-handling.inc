namespace {
void brassModel(Renderer &r,const SpentCase &h,V3 p,bool inHand);
V3 blend(V3 a,V3 b,float t) {return a+(b-a)*t;}

// A stock swing turns the muzzle out to the side, a pistol strike lifts
// it overhead. Both cameras must carry the rail through the same arc.
struct GripAngles { float roll,pitch,yaw; };
GripAngles handlingAngles(const Kit &kit,const DevicePose &pose,Swing::Pose hit,float snap=1) {
    const bool compact=isSidearm(kit.frame),tube=kit.frame==Breaker,twin=kit.frame==Toll;
    const float set=hit.prepare,drive=hit.drive,over=hit.follow;
    const float roll=compact ? -.36f*set+1.06f*drive+.61f*over :
                               .23f*set-.44f*drive-.43f*over;
    const float yaw=compact ? .35f*set-.49f*drive-.57f*over :
                              -.67f*set-1.96f*drive-.53f*over;
    const float pitch=compact ? -.45f*set-1.32f*drive-.41f*over :
                                .16f*set-.24f*drive+.19f*over;
    const float cant=tube?-1.345f:twin?.281f:compact?(isMagazine(kit.parts[9])?-.57f:-.454f):-.391f;
    const float swivel=twin?-.437f:tube?-.922f:compact?-1.146f:-1.053f;
    const float raise=twin?.159f:tube?-.158f:compact?-.346f:-.212f;
    const float shake=pose.rack+pose.pump,tilt=pose.press*(twin?.074f:.028f);
    return {roll+pose.lift*cant+snap*pose.twist+.046f*shake-tilt,
            pitch+pose.lift*raise-snap*pose.rise+.049f*shake,
            yaw+pose.lift*swivel+snap*pose.twist*.36f};
}

// Work the entire receiver from one transform. The muzzle flash, beam,
// irons, stock, two hand contacts and casing port all share this basis.
struct Shoulder {
    WeaponJoint frame;
    HandTravel travel;
    float scale;
    Shoulder(const Player &p,const View &v,Swing::Pose hit,const DevicePose &pose)
        : travel(v.gait,(1-v.ads)*(1-v.ads)*(1-.91f*pose.lift)*
                       (1-DevicePose::ease(0,.42f,hit.prepare+hit.drive+hit.follow))*
                       (1-.53f*DevicePose::arc(p.shotAge,0,.09f,.171f,.41f))) {
        const auto &kit=p.kit();
        const bool compact=isSidearm(kit.frame), tube=kit.frame==Breaker, twin=kit.frame==Toll;
        const bool extended=isMagazine(kit.parts[9]);
        const float loose=1-v.ads, load=pose.lift, set=hit.prepare, drive=hit.drive, over=hit.follow;
        const float rest=loose*(1-load);
        const float shake=pose.rack+pose.pump;
        scale=compact?.828f:kit.frame==Shrike?.915f:1;
        const float eye=(v.optic && kit.zoom() ? .128f : .096f)*scale;
        const V3 hip{compact?.20f:.282f,compact?-.224f:hasCoil(kit.frame)?-.222f:-.252f,
                     compact?.461f:.452f};
        const V3 restAt{loose*hip.x,loose*hip.y-v.ads*eye,hip.z};
        constexpr float hipRoll=-.108f;
        float hipPitch=-.07f,hipYaw=-.084f;
        if(kit.laser()) {
            // Keep the existing 14 m hip-fire zero by adjusting the resting
            // grip. The beam itself stays rigid through every animation.
            const V3 mount=WeaponJoint::pose(hip,hipRoll).at(laserMount(kit.frame)*(.001f*scale));
            const float reach=14.f-hip.z;
            hipPitch=mount.y/reach;
            hipYaw=-mount.x/reach;
        }
        const V3 feedAt=compact ? V3{.131f,extended?.052f:.004f,.488f} :
                          tube ? V3{.191f,-.092f,.562f} :
                          twin ? V3{.122f,-.126f,.56f} : V3{.185f,extended?.012f:-.017f,.559f};
        V3 shoulder=blend(restAt,feedAt,load)+travel.shoulder(compact);
        shoulder=shoulder+V3{pose.twist*.156f,.014f*pose.kick+.013f*shake+.014f*pose.press,
                               -.001f*pose.setback-.027f*shake};
        shoulder=shoulder+(compact ?
            V3{.116f*set-.265f*drive-.205f*over,.151f*set+.186f*drive-.09f*over,
               -.067f*set+.142f*drive+.06f*over} :
            V3{-.04f*set-.505f*drive-.19f*over,.102f*set+.17f*drive-.079f*over,
               .099f*set+.274f*drive+.061f*over});
        const auto angles=handlingAngles(kit,pose,hit,1-.33f*v.ads);
        const V3 carry=travel.angles(compact);
        frame=WeaponJoint::pose(shoulder,angles.roll+hipRoll*rest+carry.x,
                                angles.pitch+hipPitch*rest+carry.y,
                                angles.yaw+hipYaw*rest+carry.z);
    }
    V3 at(V3 q) const {return frame.at(q*scale);}
};

struct Grasp {
    struct Finger {V3 root,joint,tip;};
    V3 wrist,palm;
    std::array<Finger,5> digits{};
    template<class F> void each(F fn) {
        wrist=fn(wrist);
        palm=fn(palm);
        for(auto &finger:digits) {
            finger.root=fn(finger.root);
            finger.joint=fn(finger.joint);
            finger.tip=fn(finger.tip);
        }
    }
    Grasp placed(const WeaponJoint &joint) const {
        Grasp out=*this;
        out.each([&](V3 v){return joint.at(v);});
        return out;
    }
    Grasp reach(const Grasp &b,float t,V3 arc) const {
        const auto travel=[&](V3 a,V3 c){return blend(a,c,t)+arc*(4*t*(1-t));};
        Grasp result{travel(wrist,b.wrist),travel(palm,b.palm)};
        for(int i=0;i<5;++i) {
            const auto &u=digits[i], &v=b.digits[i];
            result.digits[i]={travel(u.root,v.root),travel(u.joint,v.joint),travel(u.tip,v.tip)};
        }
        return result;
    }
    // Cup a horizontal fore-end or the heel of a detachable power pack.
    static Grasp under(V3 base,float radius,float span=1) {
        Grasp g{{-radius-66,-60,-82},{-radius+4,-23,-12}};
        g.digits[0]={{-radius-18,-9,-33},{-radius-19,34,-7},{-radius+1,59,31}};
        for(int i=0;i<4;i++) {
            const float z=(1.5f-i)*29*span;
            g.digits[i+1]={{-radius+4,-18,z},{11,-18,z+2},{radius-1,4,z-2}};
        }
        g.each([&](V3 q){return q+base;});
        return g;
    }
    // Wrap an upright grip. Index finger lies at the top, little finger
    // curls below. The thumb runs over the near face, clear of the gate.
    static Grasp vertical(V3 base,float radius,float span=1) {
        Grasp g{{-radius-56,-41,-69},{-radius-12,0,-6}};
        g.digits[0]={{-radius-17,13,-20},{-radius-7,36,-48},{-1,49,-39}};
        for(int i=0;i<4;++i) {
            const float y=(1.5f-i)*26*span;
            g.digits[i+1]={{-radius-9,y,4},{-radius+10,y,radius+12},{21,y-3,radius+6}};
        }
        g.each([&](V3 q){return q+base;});
        return g;
    }
    static Grasp trigger(float z,float fire) {
        Grasp g{{58,-158,-60},{35,-113,-17}};
        g.digits[0]={{49,-94,-34},{10,-80,-60},{-33,-72,-36}};
        g.digits[1]={{45,-74,4},{43,-63,73-10*fire},{1,-73,86-9*fire}};
        for(int i=0;i<3;i++) {
            const float y=-90-25*i;
            const float depth=53-i*8;
            g.digits[i+2]={{39,y,2},{32,y,depth+15},{-23,y-4,depth}};
        }
        g.each([&](V3 q){return q+V3{0,0,z};});
        return g;
    }
    void draw(Sculpt &s) const {
        constexpr Color hide{.26f,.153f,.135f};
        const auto start=s.r.data.size();
        s.section(wrist,palm,48,52,1.09f,hide,9,3);
        s.section(blend(wrist,palm,.15f),blend(wrist,palm,.56f),50,54,1.11f,lead,9,3);
        for(int i=0;i<5;i++) {
            auto finger=digits[i];
            const float rad=i==0?20:i==4?13:15;
            s.section(blend(palm,finger.root,.33f),finger.root,rad+5,rad+1,1.1f,hide,7);
            s.section(finger.root,finger.joint,rad+2,rad,1.06f,lead,7,3);
            s.section(blend(finger.root,finger.joint,.36f),blend(finger.root,finger.joint,.62f),
                      rad+2,rad+2,1.08f,i==1?brass:slate,7);
            s.section(finger.joint,finger.tip,rad+1,rad-2,1,hide,7,3);
        }
        for(size_t i=start;i<s.r.data.size();++i) {
            auto &v=s.r.data[i];
            v.paint=v.p=v.p*.001f;
        }
    }
};

Grasp support(const Kit &kit,const DevicePose &pose,const FrameMount &mount) {
    const Item f=kit.frame;
    const bool compact=isSidearm(f), tube=f==Breaker, twin=f==Toll;
    const float z=mount.fore;
    Grasp hold=compact ? Grasp::vertical({0,-119,25},61,.79f) :
               kit.has(Post)||kit.has(Rake) ? Grasp::vertical({0,kit.has(Post)?-139.f:-117.f,z},35) :
               Grasp::under({0,tube?-84.f:twin?-66.f:-73.f,z},tube?55:61);
    if(tube) {
        hold=hold.placed(WeaponJoint::pose({0,0,-mount.slide*pose.pump}));
        if(!pose.loading)return hold;
        const V3 rim=pose.carrier();
        Grasp feed=Grasp::under({0,-22,27},26,.68f)
                        .placed(WeaponJoint::pose(rim+V3{22,-11,0},1.28f));
        // Heel of the thumb follows the brass rim through the loading gate.
        feed.digits[0]={rim+V3{25,-46,8},rim+V3{13,-33,-17},rim+V3{0,0,-16}};
        return hold.reach(feed,pose.grasp,{17,-73,0});
    }
    if(twin) {
        hold=hold.placed(pose.hinge);
        if(!pose.loading)return hold;
        const float x=pose.count>1 ? 0 : kit.charge&&!pose.change?37:-37;
        const V3 pair{x,6,155};
        const V3 hand=pose.hinge.at(pair+pose.carrier());
        Grasp feed=Grasp::under(hand+V3{-33,43,-24},44,.78f);
        feed.digits[0]={hand+V3{-67,42,-12},hand+V3{-54,28,-19},hand+V3{-18,15,-13}};
        return hold.reach(feed,pose.grasp,{-157,12,0});
    }
    if(!pose.loading)return hold;
    auto cup=Grasp::under({},compact?39:47,.73f);
    // Reach round the front of the pistol grip. Reaching from behind it
    // crosses the trigger wrist when the heel enters at a steep angle.
    if(compact)cup.wrist={-94,-84,57};
    const auto carry=cup.placed(pull(kit.parts[9])).placed(heel(kit)).placed(pose.pack);
    const float gripAt=compact?21:f==Keel?181:f==Shrike?174:159;
    auto charge=Grasp::vertical({compact?-48.f:-101.f,22,gripAt-mount.slide*pose.slide},
                                compact?23:18,.71f);
    charge.wrist=charge.palm+V3{-24,-97,59};
    auto hand=hold.reach(carry,DevicePose::ease(.039f,.197f,pose.time),{-67,-53,0});
    hand=hand.reach(charge,DevicePose::ease(.681f,.755f,pose.time),{-86,0,-16});
    return hand.reach(hold,DevicePose::ease(.869f,.981f,pose.time),{-59,-27,0});
}
struct LaserRay {
    V3 lens,forward;
};
LaserRay mountedLaser(Item frame,const DevicePose &pose,const WeaponJoint &joint,float scale) {
    const V3 glass=laserMount(frame)+V3{0,0,laserGlass};
    return {joint.at(pose.hinge.at(glass)*(.001f*scale)),joint.turn(pose.hinge.z)};
}
} // namespace

V3 weaponPoint(const Player &p,const View &v,const Swing &motion,bool laser) {
    const auto &k=p.kit();
    if(p.grip()==Grip::Fists)return {};
    const DevicePose pose(p);
    const Shoulder aim(p,v,motion.pose(),pose);
    if(laser)return mountedLaser(k.frame,pose,aim.frame,aim.scale).lens;
    const auto &m=mounts[frameIndex(k.frame)];
    const float thread=m.thread+(k.has(Lance)?134:0);
    const float end=k.has(Hush)?thread+133:k.has(Surge)?thread+116:k.has(Veil)?thread+202:
                    k.has(Choke)?thread+86:k.has(Lance)?thread+22:m.muzzle;
    const float x=k.frame==Toll && end==m.muzzle ? (p.energy()?37.f:-37.f) : 0;
    const float y=k.frame==Breaker?7:k.frame==Morrow?9:k.frame==Toll?6:0;
    return aim.at(pose.hinge.at({x,y,end})*.001f);
}

void Renderer::device(const Player &p,const View &v,const Swing &motion) {
    const auto strike=motion.pose();
    if(p.grip()==Grip::Fists) {
        fists(*this,strike,v);
        return;
    }
    const auto &kit=p.kit();
    const auto &mount=mounts[frameIndex(kit.frame)];
    const DevicePose pose(p);
    const Shoulder aim(p,v,strike,pose);
    const auto start=data.size();
    Assembly model{{{*this},kit},pose};
    const Item round=pose.loading && isShotgun(kit.frame) ?
                      (p.changeLoad?p.gear.nextCharge(p.gear.active):p.gear.reserveType(p.gear.active)) : kit.ammo();
    model.assemble(p.energy(),v.optic,p.torch,round);
    if(v.optic && kit.zoom() && v.ads>.14f && pose.lift<.1f) {
        float glass=kit.has(Oracle)?.191f:kit.has(Horizon)?.247f:kit.has(Pinpoint)?.054f:.104f;
        if(isSidearm(kit.frame))glass-=mount.slide*pose.slide*.001f;
        model.panel(-.0026f,.1254f,glass,.0052f,.0052f,pink*.69f,1);
        for(float d:{-1.f,1.f})
            model.panel(.022f*d-.006f,.1273f,glass,.012f,.0014f,mint*(.78f*.69f),1);
    }
    Grasp right=Grasp::trigger(mount.trigger,pose.kick);
    Grasp left=support(kit,pose,mount);
    const auto &step=aim.travel;
    // Shift the supporting glove on a bare handguard. Both paired hands
    // and vertical grips stay planted. Only the pump drives a pump hand.
    if(!isSidearm(kit.frame) && kit.frame!=Breaker && !kit.has(Post) && !kit.has(Rake)) {
        const float shift=(16*step.move*step.swing-21*step.run)*(1-pose.lift);
        left.each([&](V3 u){u.z+=shift;return u;});
    }
    left.wrist=left.wrist+step.wrist(-1);
    right.wrist=right.wrist+step.wrist(1);
    right.draw(model);
    left.draw(model);
    for(size_t i=start;i<data.size();++i) {
        auto &q=data[i];
        q.p=aim.at(q.p);
        q.n=aim.frame.turn(q.n);
    }
    for(const auto &h:casings) {
        if(!h.local || h.frame!=kit.frame || h.elapsed<0 || h.elapsed>=h.handoff())continue;
        const float t=h.elapsed;
        const V3 port=kit.frame==Toll ? pose.hinge.at({37*h.hand,6,117})*.001f :
                      V3{isSidearm(kit.frame)?.057f:.073f,.029f,isSidearm(kit.frame)?.102f:.138f};
        const V3 drift{h.hand*t*(3.72f+.47f*std::cos(h.spin)),t*(1.75f-8.27f*t),-t*.87f};
        brassModel(*this,h,aim.at(port)+drift,true);
    }
    // The elbows swing in opposition, independently of the hands. Keep
    // the cut ends of the sleeves below the lens throughout that travel.
    const float reach=clamp(strike.prepare+strike.drive+strike.follow,0.f,1.f);
    const float brace=std::max(reach,pose.lift);
    auto elbow=[&](V3 rest,V3 out,float side) {
        return blend(aim.at(rest),out,std::max(brace,step.weight))+step.elbow(side);
    };
    sleeve(model,elbow({.174f,-.267f,-.257f},{.415f,-.507f,.10f},1),aim.at(right.wrist*.001f),1);
    sleeve(model,elbow({-.4f,-.268f,-.099f},{-.319f,-.481f,.15f},-1),aim.at(left.wrist*.001f),1.08f);
}
