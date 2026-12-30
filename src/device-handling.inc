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
        // Present a sidearm at arm's length. Bring the support wrist and
        // cuff into view without changing the sight picture at full aim.
        const float sightDepth=compact?.461f:.452f;
        const V3 hip{compact?.185f:.282f,compact?-.179f:hasCoil(kit.frame)?-.213f:-.242f,
                     sightDepth+(compact?.089f:.021f)};
        const V3 restAt{loose*hip.x,loose*hip.y-v.ads*eye,sightDepth+loose*(hip.z-sightDepth)};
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
        // Tuck the stock to the right as the support hand comes off.
        const float low=v.gait.over;
        shoulder=shoulder+V3{.097f,-.118f,-.035f}*low;
        const float fold=v.heave.brace;
        shoulder=shoulder+V3{.126f*fold,-.154f*fold-.063f*v.heave.squeeze,-.064f*fold};
        frame=WeaponJoint::pose(shoulder,angles.roll+hipRoll*rest+carry.x-.34f*low-.52f*fold,
                                angles.pitch+hipPitch*rest+carry.y+.38f*low+.39f*fold,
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
    // Release the old grip before crossing to the other side of a fitting.
    // Approach along the new contact normal on the last part of the move.
    Grasp transfer(const Grasp &to,float t,V3 exit,V3 arc,V3 enter) const {
        const auto off=placed(WeaponJoint::pose(exit));
        const auto near=to.placed(WeaponJoint::pose(enter));
        if(t<.21f)return reach(off,DevicePose::ease(0,.21f,t),{});
        if(t>.79f)return near.reach(to,DevicePose::ease(.79f,1,t),{});
        return off.reach(near,DevicePose::ease(.21f,.79f,t),arc);
    }
    // Cup a horizontal fore-end or the heel of a detachable power pack.
    static Grasp under(V3 base,float radius,float span=1) {
        Grasp g{{-radius-56,-62,-75},{-radius-9,-28,-12}};
        g.digits[0]={{-radius-18,-9,-33},{-radius-19,29,-7},{-radius+1,49,31}};
        for(int i=0;i<4;i++) {
            const float z=(1.5f-i)*29*span;
            g.digits[i+1]={{-radius+4,-18,z},{11,-18,z+2},{radius+4,-9,z-2}};
        }
        g.each([&](V3 q){return q+base;});
        return g;
    }
    // Wrap an upright grip. Index finger lies at the top, little finger
    // curls below. The thumb runs over the near face, clear of the gate.
    static Grasp vertical(V3 base,float radius,float span=1) {
        Grasp g{{-radius-63,-27,-54},{-radius-21,-3,-7}};
        g.digits[0]={{-radius-18,12,-19},{-radius-10,24,-radius-15},{-3,26,-radius-16}};
        for(int i=0;i<4;++i) {
            const float y=(1.5f-i)*23*span;
            g.digits[i+1]={{-radius-15,y,4},{-radius-3,y,radius+16},{17,y-3,radius+16}};
        }
        g.each([&](V3 q){return q+base;});
        return g;
    }
    static Grasp trigger(const Kit &kit,float fire) {
        Grasp g{{102,-166,-79},{78,-139,-17}};
        g.digits[0]={{55,-111,-29},{21,-101,-53},{-28,-96,-42}};
        g.digits[1]={{63,-112,10},{51,-95,77-6*fire},{3,-92,89-5*fire}};
        for(int i=0;i<3;i++) {
            const float y=-139-21*i;
            // The knuckles wrap the sloping front strap, with room on
            // either side for a fitted pair of grip scales.
            const float depth=58.f-6*i;
            g.digits[i+2]={{59,y,1},{45,y,depth+4},{-21,y-2,depth}};
        }
        g.each([&](V3 q){return q+V3{0,0,layout(kit.frame).trigger};});
        return g;
    }
    // Sidearms use a two-hand hold. The forward thumb runs beside the
    // frame and the fingers wrap outside the shooting hand.
    static Grasp brace() {
        Grasp g{{-109,-158,-46},{-76,-147,20}};
        g.digits[0]={{-62,-127,7},{-65,-90,40},{-59,-82,91}};
        for(int i=0;i<4;++i) {
            const float y=-142-18*i,z=86-6*i;
            g.digits[i+1]={{-59,y,24},{-36,y,z-6},{19,y-1,z}};
        }
        return g;
    }
    static Grasp rack(V3 lever) {
        Grasp g{{-118,-75,2},{-73,0,0}};
        g.digits[0]={{-52,16,-13},{-37,22,-31},{-13,12,-31}};
        for(int i=0;i<4;++i) {
            const float y=30-20*i;
            g.digits[i+1]={{-51,y,7},{-36,y,25},{-7,y-1,29}};
        }
        return g.placed(WeaponJoint::pose(lever));
    }
    void draw(Sculpt &s) const {
        constexpr Color hide{.26f,.153f,.135f};
        const auto start=s.r.data.size();
        s.section(wrist,palm,38,32,1.07f,hide,9,3);
        s.section(blend(wrist,palm,.15f),blend(wrist,palm,.56f),40,38,1.09f,lead,9,3);
        for(int i=0;i<5;i++) {
            auto finger=digits[i];
            const float rad=i==0?15:i==4?10:12;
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

// The palm tracks the same world point as the third-person skeleton.
// Match the two projections before bringing the hand into the foreground.
// When the player looks away, withdraw below the camera without turning it.
Grasp braceHand(V3 wrist) {
    // Palm down, four fingers fanned, thumb catching against the thigh.
    Grasp hand{wrist,wrist+V3{.026f,.005f,.078f}};
    hand.digits[0]={{.021f,0,-.015f},{.054f,-.013f,.001f},{.077f,-.036f,.024f}};
    for(int i=0;i<4;++i) {
        float x=(1.5f-i)*.023f;
        float len=i==3?.084f:i==1?.124f:.112f;
        hand.digits[i+1]={{x,0,.041f},{x*1.28f,-.008f,len*.72f},{x*1.52f,-.037f,len}};
    }
    for(auto &finger:hand.digits) {
        finger.root=finger.root+hand.palm;
        finger.joint=finger.joint+hand.palm;
        finger.tip=finger.tip+hand.palm;
    }
    return hand;
}
// Grip the cheek rim from the outside, thumb inside the seal. The wrist
// shares the mask joint with the two-bone arm target and the first-person rig.
Grasp maskHand(const WeaponJoint &joint,float grasp) {
    Grasp hand{maskPose::wrist,{-.142f,-.007f,-.074f}};
    hand.digits[0]={{-.125f,-.017f,-.103f},{-.11f,.013f,-.132f},{-.064f,.019f,-.154f+.026f*grasp}};
    for(int i=0;i<4;++i) {
        const float y=.029f-.021f*i;
        const float curl=(i==0?.92f:i==3?.72f:1)*grasp;
        hand.digits[i+1]={{-.131f,y,-.062f},{-.113f,y+.005f,-.025f},
                          {-.087f,y+.009f,.006f-.039f*curl}};
    }
    return hand.placed(joint);
}

Grasp vaultHand(const Vault &move,const View &v,V3 eye,float focal) {
    const float sy=std::sin(v.yaw),cy=std::cos(v.yaw),sp=std::sin(v.pitch),cp=std::cos(v.pitch);
    const auto project=[&](V3 d) {
        const float f=d.x*sy-d.z*cy,ratio=focal/View::deviceFocal;
        return V3{(d.x*cy+d.z*sy)*ratio,(d.y*cp-f*sp)*ratio,f*cp+d.y*sp};
    };
    const V3 anchor=project(V3{move.hand.x,move.handY+.035f,move.hand.z}-eye);
    const float visible=DevicePose::ease(.10f,.28f,anchor.z);
    const float load=DevicePose::ease(.48f,1.f,move.plant());
    const float out=DevicePose::ease(.08f,.63f,(int(move.frame)-move.rise)/float(move.cross));
    const float k=std::min(1.f,.75f/std::max(.01f,anchor.z));
    const V3 clear{-.253f,-.138f-.388f*out,.545f-.111f*out};
    const V3 low{-.35f,-.58f,.315f};
    Grasp hand{{-.042f,.041f,-.102f},{}};
    hand.digits[0]={{.034f,0,-.018f},{.067f,-.008f,.008f},{.083f,-.019f,.043f}};
    for(int n=0;n<4;++n) {
        const float x=(1.5f-n)*.025f,z=n==3?.092f:n==1?.128f:.117f;
        hand.digits[n+1]={{x,.002f,.043f},{x*1.23f,-.003f,.074f},{x*1.42f,-.022f,z}};
    }
    hand.each([&](V3 d) {
        const V3 delta=project({-d.x*move.dir.z+d.z*move.dir.x,d.y,d.x*move.dir.x+d.z*move.dir.z});
        return blend(clear+d,blend(low+d,(anchor+delta)*k,visible),load);
    });
    return hand;
}

Grasp support(const Kit &kit,const DevicePose &pose,const FrameMount &mount) {
    const Item f=kit.frame;
    const bool compact=isSidearm(f), tube=f==Breaker, twin=f==Toll;
    const float z=mount.fore;
    const float radius=tube?74:(twin||f==Vesper||f==Shrike)?88:80;
    Grasp hold=compact ? Grasp::brace() :
               kit.has(Post)||kit.has(Rake) ?
                   Grasp::vertical({0,-79,0},32).placed(foreJoint(kit)) :
                   Grasp::under({0,railBottom,z},radius);
    const V3 away=compact?V3{-60,-49,21}:kit.has(Post)||kit.has(Rake)?
                  V3{-81,-14,0}:V3{-9,-56,0};
    if(tube) {
        hold=hold.placed(WeaponJoint::pose({0,0,-mount.slide*pose.pump}));
        if(!pose.loading)return hold;
        const V3 rim=pose.carrier();
        Grasp under{{-95,-89,-53},{-55,-62,9}};
        under.digits[0]={{-41,-54,4},{-15,-43,-25},{0,-12,-17}};
        for(int i=0;i<4;++i) {
            const float d=40-16*i;
            under.digits[i+1]={{-48,-56,d},{-19,-42,d},{10,-32,d}};
        }
        const auto feed=under.placed(WeaponJoint::pose(rim));
        return hold.transfer(feed,pose.grasp,away,{-53,-73,0},{0,-55,0});
    }
    if(twin) {
        hold=hold.placed(pose.hinge);
        if(!pose.loading)return hold;
        const float x=pose.count>1 ? 0 : kit.charge&&!pose.change?37:-37;
        const V3 pair{x,6,DevicePose::breech};
        Grasp push{{-174,-55,-72},{-102,2,-53}};
        push.digits[0]={{-77,22,-36},{-63,45,-19},{-27,39,-20}};
        for(int i=0;i<4;++i) {
            const float y=27-17*i;
            push.digits[i+1]={{-78,y,-43},{-45,y,-25},{i==0?12.f:-4.f,y,-16}};
        }
        const auto feed=push.placed(WeaponJoint::pose(pair+pose.carrier())).placed(pose.hinge);
        return hold.transfer(feed,pose.grasp,away,{-188,10,0},{-124,43,0});
    }
    if(!pose.loading)return hold;
    const bool spool=(f==Shrike||f==Vesper) && kit.parts[9]==None;
    auto cup=Grasp::under({0,kit.has(SpineMag)?-4.f:0.f,0},spool?61:51,.73f);
    cup.digits[0].tip.x-=11;
    // Reach round the front of the pistol grip. Reaching from behind it
    // crosses the trigger wrist when the heel enters at a steep angle.
    if(compact)cup.wrist={-94,-84,57};
    const auto carry=cup.placed(pull(kit.parts[9])).placed(heel(kit)).placed(pose.pack);
    const auto charge=Grasp::rack({chargerX(f),10,mount.bolt-mount.slide*pose.slide});
    constexpr V3 below{-16,-54,0},out{-96,0,0};
    if(pose.time<.681f)
        return hold.transfer(carry,DevicePose::ease(.039f,.197f,pose.time),away,{-113,-81,0},below);
    if(pose.time<.869f)
        return carry.transfer(charge,DevicePose::ease(.681f,.755f,pose.time),below,{-122,0,-16},out);
    return charge.transfer(hold,DevicePose::ease(.869f,.981f,pose.time),out,{-108,-61,0},away);
}
std::pair<V3,V3> gloves(Assembly &model,const HandTravel &step,Sections *sections=nullptr,
                        const Grasp *hand=nullptr,float reach=0) {
    const auto &kit=model.kit;
    const auto &pose=model.pose;
    const auto &mount=model.mount;
    Grasp right=Grasp::trigger(kit,pose.kick);
    Grasp left=support(kit,pose,mount);
    // Shift the supporting glove on a bare handguard. Both paired hands
    // and vertical grips stay planted. Only the pump drives a pump hand.
    if(!isSidearm(kit.frame) && kit.frame!=Breaker && !kit.has(Post) && !kit.has(Rake)) {
        const float shift=(16*step.move*step.swing-21*step.run)*(1-pose.lift);
        left.each([&](V3 u){u.z+=shift;return u;});
    }
    // Wrist lag tapers at contact. Keep each cuff outside the grip,
    // including on the inward half of a sprint or when leaning.
    left.wrist=left.wrist+step.wrist(-1)*.48f;
    left.wrist.x=std::min(left.wrist.x,-98.f);
    // Anchor the palm to its backstrap even when the forearm swings.
    right.wrist=right.wrist+step.wrist(1)*.48f;
    const auto first=model.r.data.size();
    if(kit.frame==Shrike) {
        // The bullpup's wrist exits beside the spool. Keep the hand wrapped
        // around the backstrap, letting the cuff flex out as the elbow swings.
        right.wrist.x=std::max(right.wrist.x+26,125.f);
        right.wrist.z=std::max(right.wrist.z+28,mount.trigger-54);
    } else right.wrist.x=std::max(right.wrist.x,101.f);
    right.draw(model);
    const auto middle=model.r.data.size();
    if(hand)left=left.reach(*hand,reach,{-102,57,34});
    left.draw(model);
    if(sections) {
        (*sections)[Right]={first,middle};
        (*sections)[Left]={middle,model.r.data.size()};
    }
    return {right.wrist,left.wrist};
}
struct LaserRay {
    V3 lens,forward;
};
LaserRay mountedLaser(Item frame,const DevicePose &pose,const WeaponJoint &joint,float scale) {
    const V3 glass=laserMount(frame)+V3{0,0,laserGlass};
    return {joint.at(pose.hinge.at(glass)*(.001f*scale)),joint.turn(pose.hinge.z)};
}
} // namespace

fit::Sections fit::inspect(Renderer &renderer,const Kit &kit,const DevicePose &pose,const Gait &gait,bool hands) {
    Sections parts{};
    Assembly model{{{renderer},kit},pose,&parts};
    model.assemble(kit.shots(),true,true,kit.ammo());
    if(hands)gloves(model,HandTravel(gait,1-.91f*pose.lift),&parts);
    return parts;
}

static V3 barrelTip(const Kit &k,int remaining) {
    const auto &m=mounts[frameIndex(k.frame)];
    const float thread=m.thread+(k.has(Lance)?extension:0);
    const float end=k.has(Hush)?thread+133:k.has(Surge)?thread+116:k.has(Veil)?thread+202:
                    k.has(Choke)?thread+86:k.has(Lance)?thread:m.muzzle;
    const float x=k.frame==Toll && end==m.muzzle ? (remaining?37.f:-37.f) : 0;
    const float y=k.frame==Breaker?7:k.frame==Morrow?9:k.frame==Toll?6:0;
    return {x,y,end};
}

V3 weaponPoint(const Player &p,const View &v,const Swing &motion,bool laser) {
    const auto &k=p.kit();
    if(p.grip()==Grip::Fists)return {};
    const DevicePose pose(p);
    const Shoulder aim(p,v,motion.pose(),pose);
    if(laser)return mountedLaser(k.frame,pose,aim.frame,aim.scale).lens;
    return aim.at(pose.hinge.at(barrelTip(k,p.energy()))*.001f);
}

static V3 casePort(Item frame,const DevicePose &pose,float hand) {
    if(frame==Toll)return pose.hinge.at({37*hand,6,DevicePose::breech-38})*.001f;
    return {isSidearm(frame)?.057f:.073f,.029f,isSidearm(frame)?.102f:.138f};
}

V3 casingPoint(const Player &p,const View &v,const Swing &motion,float hand) {
    if(p.grip()==Grip::Fists)return {};
    const DevicePose pose(p);
    const Shoulder aim(p,v,motion.pose(),pose);
    return aim.at(casePort(p.kit().frame,pose,hand));
}

void maskPose::emptyHand(Renderer &r,const WeaponJoint &joint,float grasp) {
    auto hand=maskHand(joint,grasp);
    hand.each([](V3 p){return p*1000;});
    Sculpt glove{r};
    hand.draw(glove);
}

void Renderer::device(const Player &p,const View &v,const Swing &motion,
                      const Vault &vault,V3 eye,float focal,const wear::Sleeves &sleeves,const wear::Outfit &style) {
    const auto strike=motion.pose();
    const float off=vault.hands()?vault.reach():v.heave.reach;
    const bool masked=v.heave.masked && !style.off(wear::Mask);
    const auto joint=masked?maskPose::view(v.heave):WeaponJoint{};
    if(masked && v.heave.release>0)
        maskPose::firstPerson(*this,style,p.gear.wear(Head)!=None,joint,v.heave.release);
    Grasp hand=masked?maskHand(joint,v.heave.grasp):
        v.heave.reach?braceHand({-.267f-.056f*v.heave.squeeze,
        -.048f-.144f*v.heave.bend+.033f*v.heave.breath,.416f+.066f*v.heave.squeeze}):
        off?vaultHand(vault,v,eye,focal):Grasp{};
    if(p.grip()==Grip::Fists) {
        fists(*this,strike,v,hand,off,sleeves,p.health);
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
    const auto &step=aim.travel;
    if(off) {
        // Use the inverse weapon joint so the existing grip, cuff and
        // sleeve all follow the wrist through the release and re-grip.
        hand.each([&](V3 pt){
            const V3 d=pt-aim.frame.origin;
            auto component=[&](V3 axis){return (axis.x*d.x+axis.y*d.y+axis.z*d.z)*1000/aim.scale;};
            return V3{component(aim.frame.x),component(aim.frame.y),component(aim.frame.z)};
        });
    }
    const auto [right,left]=gloves(model,step,nullptr,off?&hand:nullptr,off);
    for(size_t i=start;i<data.size();++i) {
        auto &q=data[i];
        q.p=aim.at(q.p);
        q.n=aim.frame.turn(q.n);
    }
    for(const auto &h:casings) {
        if(!h.local || h.frame!=kit.frame || h.elapsed<0 || h.elapsed>=h.handoff())continue;
        const float t=h.elapsed;
        const V3 port=casePort(kit.frame,pose,h.hand);
        const V3 drift{h.hand*t*(3.72f+.47f*std::cos(h.spin)),t*(1.75f-8.27f*t),-t*.87f};
        brassModel(*this,h,aim.at(port)+drift,true);
    }
    // The elbows swing in opposition, independently of the hands. Keep
    // the cut ends of the sleeves below the lens throughout that travel.
    const float reach=clamp(strike.prepare+strike.drive+strike.follow,0.f,1.f);
    const float brace=std::max(reach,pose.lift);
    auto elbow=[&](V3 rest,V3 out,V3 wrist,float side) {
        V3 position=blend(aim.at(rest),out,std::max(brace,step.weight))+step.elbow(side);
        // Keep the forearms outboard of the stock and rear feed as the
        // gun turns. At the belt the elbow follows the carrying wrist.
        const auto axis=aim.frame.x*side;
        const auto delta=position-aim.frame.origin;
        const float offset=delta.x*axis.x+delta.y*axis.y+delta.z*axis.z;
        const float span=std::max(.222f,wrist.x*side*.001f+.064f);
        // The Breaker rolls its loading gate outwards. In this pose its
        // local left points almost straight up, so keep that elbow low.
        const float weight=kit.frame==Breaker&&side<0?1-pose.grasp:1;
        return position+axis*(weight*std::max(0.f,span*aim.scale-offset));
    };
    const float swing=step.move*step.swing;
    // Reserve the two largest fitted cuffs within the 9,000 triangle
    // foreground budget even with a drum, long optic and muzzle shroud.
    const int stitching=data.size()-start>8100*3?std::min(1,detailTier):detailTier;
    sleeve(model,elbow({.222f,-.267f,-.257f},{.415f,-.507f,.10f},right,1),aim.at(right*.001f),aim.scale,sleeves,1,
           stitching,swing,p.health.bleed[zoneIndex(Zone::RightArm)],true);
    const auto arm=elbow({-.4f,-.268f,-.099f},{-.319f,-.481f,.15f},left,-1);
    sleeve(model,blend(arm,{-.39f,-.45f,.087f},off),aim.at(left*.001f),aim.scale,sleeves,-1,
           stitching,swing,p.health.bleed[zoneIndex(Zone::LeftArm)],true);
}
