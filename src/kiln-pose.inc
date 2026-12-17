// Included in VisitorPose. Every point is in metres in the animal's
// local frame. These landmarks also drive the hit test and the smoke.
    struct KilnMotion {
        float brace=0,scrape=0,drive=0,fold=0,reach=0,impact=0,brake=0;
        float open=0,kick=0,slump=0,pressure=0,scent=0,clock=0,cool=0,hitAge=-1;
        float hipShift=0,sniff=0,settling=0,turn=0;
    } kiln;
    void sampleKiln(const Actor &a) {
        const auto motion=a.action();
        float u=a.progress();
        kiln={};
        // This species has no ranged aiming pitch. During the bound
        // and recovery its signed pitch byte carries a finer clock.
        if(motion==Gesture::Strike || motion==Gesture::Land) {
            float fine=(-1-a.focusHeight)/126.f;
            if(a.focusHeight<0 && std::abs(fine-u)<.035f)u=fine;
            walk=run=shift=0;
        } else if(a.focusHeight>0 && a.focusHeight<=24) {
            walk=smooth(a.focusHeight/12.f);
            run=smooth((a.focusHeight-12)/12.f);
            shift=walk*std::sin(phase*2*pi);
            if(!a.speed)kiln.settling=4*walk*(1-walk);
        }
        auto pulse=[](float x,float a,float b,float c,float d) {
            return smooth((x-a)/(b-a))*(1-smooth((x-c)/(d-c)));
        };
        if(motion==Gesture::Challenge)kiln.scent=std::sin(u*pi);
        if(motion==Gesture::Coil) {
            kiln.brace=smooth(u*1.32f);
            kiln.scrape=pulse(u,.08f,.34f,.4f,.68f);
            kiln.pressure=smooth(u);
        }
        if(motion==Gesture::Strike) {
            // Hind feet drive late. The folded wrists lead the extension
            // and catch the fall at the end of the ballistic arc.
            const float stop=(a.look&4)?1-smooth(a.jump/.39f):0;
            const float move=1-stop;
            kiln.brace=(1-smooth(u*4.8f))*move;
            kiln.drive=pulse(u,0,.237f,.558f,.87f)*move;
            kiln.fold=pulse(u,.038f,.275f,.378f,.666f)*move;
            kiln.reach=pulse(u,.342f,.703f,.768f,.952f)*move;
            kiln.impact=stop+(1-stop)*smooth((u-.793f)*7.8f);
            kiln.brake=stop+(1-stop)*smooth((u-.715f)*4.7f);
            kiln.pressure=1;
        }
        if(motion==Gesture::Land) {
            kiln.impact=1-smooth(u/.149f);
            kiln.brake=1-smooth(u/.469f);
            kiln.open=smooth((u-.018f)/.104f)*(1-smooth((u-.671f)/.124f));
            if(cooled)kiln.slump=smooth(u/.128f)*(1-smooth((u-.54f)/.46f));
            else {
                const float release=float(threat::ventAt)/profile(Visitor::Kiln).recovery;
                kiln.kick=pulse(u,release-.02f,release+.048f,release+.056f,release+.186f);
                kiln.pressure=1-smooth((u-release)*3.5f);
            }
        }
        // Shift the weight off one tired front leg, test the scent,
        // then set the hoof under the opposite hip. Suppress the idle
        // action gradually during a walk, a bellow or a forced stop.
        // Right turns have positive yaw but local +X points left.
        // Let the shoulders lead the hips and settle before bracing.
        if(motion!=Gesture::Strike && motion!=Gesture::Land)
            kiln.turn=gaze*(1-.795f*walk)*(1-kiln.brace);
        float rest=(1-walk)*(1-std::abs(kiln.turn));
        if(motion==Gesture::Coil)rest*=1-smooth(u*3);
        if(motion==Gesture::Strike)rest=0;
        if(motion==Gesture::Land)rest*=smooth((u-.71f)*3.45f);
        float shiftLoad=std::sin(t*1.172f+.389f*breath);
        kiln.hipShift=rest*shiftLoad*shiftLoad*shiftLoad;
        float scent=std::sin(t*1.09f+.43f*std::sin(1.78f*t));
        kiln.sniff=rest*smooth((scent-.377f)*1.7f);
        kiln.clock=u;
        if(cooled) {
            kiln.pressure=0;
            kiln.cool=motion==Gesture::Land?1-smooth((u-.74f)/.26f):1;
        }
        const auto &spec=profile(Visitor::Kiln);
        if(motion==Gesture::Strike && u>=threat::kilnContact)
            kiln.hitAge=(u-threat::kilnContact)*spec.rush*tick;
        if(motion==Gesture::Land)
            kiln.hitAge=((1-threat::kilnContact)*spec.rush+u*(spec.recovery+(cooled?63:0)))*tick;
    }
    struct KilnJoints {
        Axes body,pelvis,head;
        V3 core() const {return body.at(0,-.21f,.881f);}
        // The flues are part of the thoracic carapace in horror-meshes.py.
        V3 flue(int i) const {
            return body.at(i*.577f,i?1.186f-.048f*i:1.417f,i?-.069f:-.163f);
        }
        // Centre of the pelvis in the Blender bind pose.
        static constexpr V3 back{0,-.112f,-.854f};
    };
    KilnJoints kilnJoints() const {
        const auto &m=kiln;
        const float cycle=phase*2*pi;
        float pause=1-std::max({m.brace,m.drive,m.impact,m.open,m.slump});
        float track=walk*std::cos(cycle-.242f), land=walk*std::sin(cycle*2+.428f);
        float load=.086f*shift-.035f*track+.033f*breath*pause+.072f*m.hipShift;
        float sag=.229f*m.brace+.272f*m.impact+.159f*m.slump+.048f*m.sniff;
        float pitch=-.018f-.083f*run-.179f*m.brace-.124f*m.impact-.081f*m.slump
                   +.091f*m.fold-.124f*m.reach+.112f*m.open+.055f*m.kick+.031f*land;
        // The thorax travels over the loaded fist. The far hip rises
        // on the next quarter beat, winding the loin between them.
        Axes body({load-.068f*m.scrape+.04f*m.reach,
                   1.199f+.032f*breath-(.052f+.036f*run)*land-sag+.081f*m.fold+.094f*m.open,
                   .04f-.147f*m.brace+.101f*m.drive+.14f*m.impact-.092f*m.kick},
                  -.173f*track+.047f*shift-.062f*m.scrape+.093f*m.slump-.139f*m.turn,
                  pitch,-.093f*shift+.054f*track+.091f*m.scrape-.112f*m.slump-.064f*m.hipShift-.079f*m.fold);
        Axes pelvis({.067f*track-.053f*shift-.018f*breath-.048f*m.hipShift,
                     1.087f+.014f*breath+.059f*walk*std::sin(cycle*2+.12f)
                     -.203f*m.brace+.117f*m.reach-.082f*m.impact-.16f*m.slump,
                     -.814f-.174f*m.brace-.112f*m.drive+.15f*m.brake-.029f*land},
                    (.207f-.145f*run)*shift+(.142f*run-.022f)*track+.085f*m.brace+.091f*m.hipShift+.137f*m.turn,
                    .048f*breath+.127f*m.brace-.248f*m.drive-.19f*m.impact,
                    -.119f*track+.059f*shift-.05f*m.scrape+.087f*m.drive);
        // A scent check, then a small, delayed counter-turn of the poll.
        const float scent=std::max(investigate,m.scent)*pause;
        float nose=.5f+.5f*std::sin(t*1.407f-.8f*breath);
        float search=.084f*std::sin(t*1.47f)+.206f*scent*std::sin(t*2.31f);
        float swing=pause*(search*(1-std::abs(gaze))-.356f*gaze)
                    -.124f*shift+.143f*m.slump+.137f*m.hipShift-.096f*m.sniff;
        float nod=.064f*std::sin(t*2.238f-.728f)+.052f*land-.103f*nose*scent-m.sniff*(.092f+.021f*std::sin(t*15.22f));
        float lift=.151f*m.open-.174f*m.slump+.07f*m.scent+.073f*m.kick;
        V3 poll=body.at(.381f*swing,.332f+nod+lift-.106f*m.brace-.085f*m.impact,
                        1.132f+.061f*scent+.152f*m.drive+.083f*m.reach-.069f*m.kick);
        Axes head(poll,swing,-.087f+nod*1.24f-.34f*m.brace-.28f*m.drive-.164f*m.impact
                              +.195f*m.open+.197f*m.kick-.214f*m.slump-.167f*m.sniff,
                  -.074f+.087f*breath+.092f*track+.19f*scent-.196f*m.slump);
        return {body,pelvis,head};
    }
    float kilnOffset(bool fore)const {return fore?0:.238f+.204f*run;}
    struct KilnFoot { V3 sole; float roll; };
    KilnFoot kilnStep(float side,bool fore) const {
        const auto &m=kiln;
        // A four-beat walk becomes diagonal pairs at speed. A planted
        // contact moves exactly one replicated stride per local cycle.
        float u=phase+(side<0?.5f:0)+kilnOffset(fore);
        u-=std::floor(u);
        const float duty=.596f-.129f*run;
        const float swing=clamp((u-duty)/(1-duty),0.f,1.f);
        const float lift=std::sin(swing*pi);
        const float roll=-std::sin(swing*2*pi)*walk*lift;
        const float slide=duty*.5f-u+smooth(swing);
        const float travel=profile(Visitor::Kiln).stride*slide*walk;
        // The turn sweeps the knuckles and the opposite hoof in
        // different directions. Pick up each foot on the return arc.
        float pivot=slide*m.turn;
        float h=lift*lift*(walk*(1+.322f*run)+.68f*std::abs(m.turn));
        // The unloaded paw lifts as the last stride gathers. On the
        // bound, lead with the left arm and tuck the opposite knee.
        float reset=m.settling*(.56f+.41f*std::sin(2*pi*u));
        float ease=smooth((-side*m.hipShift-.49f)*2);
        if(fore) {
            const float drag=side>0?m.scrape:0;
            float bend=roll*.299f-.37f*m.fold+.197f*m.reach-.143f*drag;
            return {{side*(.855f+.071f*h+.127f*m.brace+.146f*m.brake-.098f*m.fold)-.703f*pivot,
                     .307f*h+(.38f-.083f*side)*m.fold+.063f*m.drive+.114f*drag
                          +(.073f-.051f*side)*m.reach+.143f*reset+.047f*ease,
                     .746f+travel+.969f*side*pivot+.051f*side-.298f*m.brace+.362f*drag-.351f*m.fold
                          +(.552f+.097f*side)*m.reach+.11f*m.brake+.083f*ease},bend};
        }
        return {{side*(.399f+.051f*h+.097f*m.brace+.084f*m.brake)+.534f*pivot,
                 .213f*h+(.263f+.066f*side)*m.drive+.116f*m.reach+.102f*reset,
                 -.903f+travel+.586f*side*pivot-.038f*side+.088f*m.brace-(.453f-.137f*side)*m.drive+.294f*m.reach+
                      .206f*m.brake},.429f*roll-.537f*m.drive+.093f*m.reach};
    }
    struct KilnArm { V3 shoulder,elbow,wrist; Axes hand; };
    KilnArm kilnArm(const KilnJoints &j,float side) const {
        auto [fist,roll]=kilnStep(side,true);
        Axes hand(fist,side*(.117f+.113f*kiln.brake),roll);
        V3 wrist=hand.at(0,.361f,-.041f);
        // Let the scapula slide over the ribs. The elbow stays outboard
        // of the chest even when the wrist folds underneath the dewlap.
        V3 socket=j.body.at(.679f*side,.213f+.179f*fist.y,.508f);
        socket.z+=.354f*(fist.z-.746f);
        socket.y-=.089f*std::abs(fist.z-.746f);
        // The scapula rolls round the rib cage on full extension.
        // Leave a few degrees of bend so the forearm cannot stretch
        // or snap over centre as the head recoils.
        V3 reach=socket-wrist;
        float excess=std::sqrt(dot(reach,reach))-1.218f;
        if(excess>0)socket=socket-unit(reach)*(excess*excess/(excess+.068f));
        V3 elbow=hinge(socket,wrist,{side*.644f,-.229f,-1},.612f,.682f);
        return {socket,elbow,wrist,hand};
    }
    struct KilnLeg { V3 hip,knee,hock,ankle; Axes hoof; };
    KilnLeg kilnLeg(const KilnJoints &j,float side) const {
        auto [sole,roll]=kilnStep(side,false);
        Axes hoof(sole,.116f*side,roll);
        V3 ankle=hoof.at(0,.154f,-.041f);
        V3 hip=j.pelvis.at(side*.333f,.025f,0);
        // A forward stifle, backward hock, then the short sloping
        // cannon to the cloven hoof. Curl the heel on the return stroke.
        hip.z+=.184f*(sole.z+.903f);
        float rake=.114f+.461f*(ankle.z-hip.z)+.699f*sole.y;
        V3 hock=ankle+unit({side*.124f,1,-rake*2.08f})*.291f;
        V3 knee=hinge(hip,hock,{side*.415f,-.266f,1},.492f,.528f);
        return {hip,knee,hock,ankle,hoof};
    }
