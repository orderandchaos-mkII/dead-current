// Included inside VisitorPose. All three types of luggage stay on the
// animal. Only the selected one has a starting transform on the floor.
    float unpack=1,buried=0,lurch=0;
    array<float,4> mouths{};
    // Whole-body rotation is evaluated in model space. Keep both boots
    // planted during a swing, then take their weight off for the jump.
    float heave=-40, twist=0, press=0, fists=0, lifted=0, crash=0, braceDown=0;
    float twistX=1,twistZ=0;
    V3 turnLoad(V3 p) const {
        return {p.x*twistX+p.z*twistZ,p.y,p.z*twistX-p.x*twistZ};
    }
    void openPacks(Gesture motion,float u,int frame) {
        using namespace threat::porter;
        if(motion==Gesture::Coil || motion==Gesture::Strike || motion==Gesture::Land) {
            float clock=motion==Gesture::Coil?beat(0,closeSwing)-(1-u)*profile(Visitor::Porter).wind:
                        motion==Gesture::Strike?float(beat(clamp(frame,0,closeSwing?finish:finish-crouch),closeSwing)):
                        finish+u*profile(Visitor::Porter).recovery;
            heave=clock;
            auto riseAt=[&](float start,float length){return smooth((clock-start)/length);};
            auto lift=[&](float at,float ramp,float release,float decay) {
                return riseAt(at,ramp)*(1-riseAt(release,decay));
            };
            // Each shoulder leads its own stroke. One quick, nervous
            // twitch signals the windup before the first full gape.
            if(closeSwing) {
                twist=.657f*riseAt(-34,28)-1.851f*riseAt(1,20)
                     +2.418f*riseAt(28,23)-1.224f*riseAt(50,21);
                mouths[3]=std::max(.37f*lift(-35,5,-29,6),lift(-24,17,16,18));
                mouths[2]=lift(9,13,44,18);
                mouths[1]=lift(-8,13,10,15);
                mouths[0]=lift(22,12,49,11);
            }
            // A short backswing is followed by a much faster downward
            // stroke. Keep the fists on the concrete through the recoil.
            braceDown=lift(closeSwing?52:29,closeSwing?15:30,67,10);
            lifted=lift(64,17,89,13);
            crash=lift(90,12,117,39);
            press=lift(96,6,102,8);
            fists=lift(58,13,121,22);
            twist+=.187f*lift(62,16,81,15)-.089f*lift(96,6,106,26);
            twistX=std::cos(twist);twistZ=std::sin(twist);
            float load=lift(closeSwing?52:27,closeSwing?17:29,63,14);
            mouths[3]=std::max(mouths[3],.919f*lift(65,15,99,15));
            mouths[2]=std::max(mouths[2],.83f*lift(74,13,107,18));
            mouths[1]=std::max(mouths[1],std::max(.43f*load,lift(87,13,111,17)));
            mouths[0]=std::max(mouths[0],lift(92,9,123,24));
            act=std::max({braceDown,lifted,.804f*crash,closeSwing?lift(-32,23,48,18):0.f});
            shift=walk=wind=attack=settle=0;
        }
        if(motion==Gesture::Challenge) {
            mouths[2]=smooth(u*3)*smooth((1-u)*2.41f)*.84f;
            mouths[3]=smooth((u-.279f)*3)*smooth((1-u)*5)*.73f;
            mouths[0]=smooth((u-.416f)*4)*smooth((1-u)*4)*.693f;
        }
        if(motion==Gesture::Forage) {
            mouths[3]=smooth((u-.387f)*5)*smooth((1-u)*3.8f);
            mouths[1]=smooth((u-.509f)*5)*smooth((1-u)*4.4f);
            mouths[0]=smooth((u-.6f)*7)*smooth((1-u)*5);
        }
    }
    Pool bait=Pool::Search;
    V3 anchor{};
    float initialYaw=0;
    void riseFromBag(const Actor &a) {
        unpack=(-1-a.focusHeight)/float(BagWake::duration);
        float lift=smooth((unpack-.176f)*2.08f);
        lurch=std::sin(pi*lift);
        buried=3.17f*(1-lift)+.121f*smooth((unpack-.65f)*8)*(1-smooth((unpack-.78f)*4.6f));
        gaze=0;
        investigate=.57f*smooth((unpack-.41f)*3)*(1-smooth((unpack-.76f)*4.17f));
    }
    void luggageAnchor(const Actor &a,WorldState state) {
        const auto &sites=world(state).sites;
        if(!a.emerging() || unsigned(a.glance)>=sites.size())return;
        const auto &source=sites[a.glance];
        const auto left=right(a.yaw)*-1,f=front(a.yaw),d=source.display()-a.pos;
        anchor={d.x*left.x+d.z*left.z,source.sy-elevation(a.pos,state),d.x*f.x+d.z*f.z};
        initialYaw=std::atan2(left.z,f.z)+source.axis*.5f*pi;
        bait=source.pool;
    }
    // Roll in the plane of the chest before tipping a lid outwards.
    static Axes sling(V3 p,float yaw,float tilt,float roll) {
        Axes basis(p,yaw,0,roll);
        V3 up=basis.y,front=basis.z;
        basis.y=up*std::cos(tilt)-front*std::sin(tilt);
        basis.z=front*std::cos(tilt)+up*std::sin(tilt);
        return basis;
    }
    struct PorterJoints { Axes load,hood; };
    PorterJoints porterJoints() const {
        float stepDown=walk*(.5f-.5f*std::cos(4*pi*phase+.316f));
        float mass=.096f*act+.183f*braceDown+.273f*crash+.072f*press;
        Axes load({.112f*shift-.132f*lurch-.061f*twist,1.18f-.109f*stepDown+.016f*breath-mass,
                   .126f*crash-.171f*braceDown},
                  .187f*shift-.169f*investigate+.25f*lurch,
                  -.057f-.119f*act+.18f*lurch+.383f*lifted-.235f*crash-.109f*press,
                  .101f*shift-.069f*investigate-.158f*lurch-.103f*twist);
        Axes hood=sling(load.at(-.064f,.674f,.1f),.13f*shift+.098f*investigate+.23f*lurch-.302f*twist,
                        -.014f-.207f*investigate-.192f*act-.22f*lurch-.47f*crash+.26f*lifted,
                        -.314f+.072f*shift+.045f*breath);
        return {load,hood};
    }
    struct Parcel {
        Pool type;
        Axes mount;
        float size;
        bool open;
        float caught,aperture;
        float halfHeight()const {
            if(type==Pool::Duffel)return open?.119f:.17f;
            return type==Pool::Suitcase?.131f:.185f;
        }
        V3 half()const {
            if(type==Pool::Field)return {.275f,.185f,.135f};
            if(type==Pool::Suitcase)return {.355f,.131f,.238f};
            return {.36f,halfHeight(),.18f};
        }
    };
    Parcel parcel(const Axes &load,int index)const {
        const float swing=std::sin(t*3.15f-.422f)*(.042f+.077f*walk)+.104f*lurch;
        Pool type=index==0?Pool::Duffel:index==1?Pool::Suitcase:Pool::Field;
        bool moving=bait==type && index<3;
        float catchUp=moving?smooth((unpack-.171f)*1.73f):1.f;
        // Swing the handle of the flat suitcase up over the shoulder.
        V3 p;float size,yaw,pitch,roll;
        switch(index) {
            case 0:
                p=load.at(-.086f,.095f,.492f);size=1.54f;
                yaw=-.136f;pitch=-1.013f+.61f*swing;roll=.229f+swing;
                break;
            case 1:
                p=load.at(.428f+.122f*mouths[1],1.181f+.045f*mouths[1],.101f);size=1.149f;
                yaw=pi+.386f;pitch=1.462f+.44f*swing;roll=.27f-.83f*swing;
                break;
            case 2:
                p=load.at(.603f,.499f,.267f);size=1.087f;
                yaw=.754f;pitch=-.393f+.28f*swing-.417f*mouths[index];roll=.182f+.72f*swing;
                break;
            default:
                p=load.at(-.579f,.929f,.205f);size=1.104f;
                yaw=-.612f;pitch=-.331f-.42f*swing-.424f*mouths[index];roll=-.34f-.74f*swing;
        }
        yaw+=.194f*shift-.177f*investigate+.193f*lurch;
        pitch-=(index==1?-1:1)*(.255f*act+.094f*investigate+.12f*run);
        roll+=(index==1?-1:1)*(.113f*shift-.127f*lurch);
        Parcel out{type,sling(p,yaw,pitch,roll),size,index==0,catchUp,mouths[index]*smooth((catchUp-.68f)*4)};
        if(!moving || catchUp>=1)return out;
        float twist=std::sin(97*unpack)*smooth(unpack*13)*(1-catchUp);
        float kick=std::sin(pi*catchUp);
        out.size=1+(size-1)*catchUp;
        out.open=out.open && catchUp>.69f;
        // Interpolate the centre in world space. Compensate for the body
        // still beneath the floor. Never push the original mesh through it.
        V3 start=anchor+V3{0,out.halfHeight()+buried+.019f*std::abs(twist),0};
        V3 mid=start*(1-catchUp)+p*catchUp;
        // The low pack stays below the face during the ascent. Its base
        // rolls away from the camera as the lid turns to face the viewer.
        mid.y=std::max(mid.y,buried+out.halfHeight())+kick*.195f+.025f*std::abs(twist);
        mid.z+=.127f*kick;
        float bearing=initialYaw+std::remainder(yaw-initialYaw,2*pi)*catchUp;
        out.mount=sling(mid,bearing+.035f*twist,pitch*catchUp-.15f*kick,roll*catchUp+.055f*twist);
        return out;
    }
