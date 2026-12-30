// Included in VisitorPose. This is also the host's shot skeleton. Each
// wing gets a curved spar and a series of pitching ribs. A stroke travels
// outwards from the thorax, reverses at the root, then cracks the tip.
    struct Deflection {V3 normal{};float clearance=4;};
    array<Deflection,4> guard{};
    float ceiling=6;
    void shelterMoth(const Actor &a,WorldState state) {
        guard={};
        ceiling=mothCeiling(a.pos,state)-a.jump;
        // Measure the nearest obstacle on each side of the room once,
        // before sampling a wing. Keep the spar tangent along the wall.
        const auto left=right(a.yaw)*-1,forward=front(a.yaw);
        const float floor=elevation(a.pos,state)+a.jump;
        const Vec area{3.37f,3.37f};
        auto bound=[&](const Block &b) {
            const float x=b.x-a.pos.x,z=b.z-a.pos.z;
            const float dx=std::abs(x)-.5f*b.w,dz=std::abs(z)-.5f*b.d;
            if(dx>=3.37f || dz>=3.37f || (dx<0 && dz<0))return false;
            float base=elevation(b,state)+b.y-floor;
            if(base+b.h<1.36f || base>3.65f)return false;
            bool across=dx>dz;
            float d=across?dx:dz,corner=across?dz:dx;
            d+=std::max(0.f,corner)*1.28f;
            float sign=(across?x:z)>0?1.f:-1.f;
            auto &plane=guard[(across?0:2)+(sign>0)];
            if(d<plane.clearance) {
                plane.normal=V3{across?left.x:left.z,0,across?forward.x:forward.z}*sign;
                plane.clearance=d;
            }
            return false;
        };
        spatial(state).visitSolids(a.pos-area,a.pos+area,bound);
        const auto &gates=world(state).barriers();
        for(int i=0;i<int(gates.size());i++)gateContact(state,i,gates[i],bound);
    }
    struct MothJoints {
        Axes thorax,hood,belly;
        V3 light;
        float beat,lift,flight,lunge;
    };
    MothJoints mothJoints() const {
        float flight=std::max(walk,air);
        // Decouple the wingbeat from ground speed. Gliding, an occasional
        // tremor at rest, and a much faster stroke while chasing a lamp.
        float beat=t*18.13f+1.06f*std::sin(t*3.71f)+.28f*std::sin(t*6.41f);
        beat+=1.62f*bound.drive-.71f*bound.stretch;
        float quiver=std::sin(beat-.76f);
        float hover=flight*(.32f+.132f*std::sin(t*4.07f)-.061f*quiver);
        float lift=hover+.176f*wind-.242f*settle-.163f*attack;
        // Tuck the thorax under a beam before the wings fold. The
        // shutters ride on the same spars as the hittable membranes.
        const float tuck=std::max(0.f,2.79f+lift-ceiling);
        lift-=tuck*tuck/(.111f+tuck);
        float roll=.056f*std::sin(t*1.93f)+flight*(.214f*std::sin(3.06f*t)-.173f*gaze)
                   +.14f*investigate-.094f*attack;
        float cant=.122f*std::sin(1.4f*t)+.19f*flight*std::sin(t*3.2f+.35f)+.17f*gaze;
        float pitch=-.12f-.18f*investigate-.32f*run+.209f*wind-.78f*attack
                    +.139f*settle+.058f*flight*quiver;
        float sway=.067f*std::sin(t*1.706f)+flight*.176f*std::sin(t*3.06f-.614f);
        roll+=.214f*bound.fold-.36f*bound.rail;
        pitch+=.28f*bound.drive-.19f*bound.stretch;
        Axes thorax({sway,1.54f+lift+.042f*breath,-.136f*attack},cant,pitch,roll);
        // The light in its face keeps looking at the quarry as the body
        // rolls under it. The abdomen swings the opposite way to brake.
        Axes hood(thorax.at(.018f*breath,.652f,.086f),.53f*gaze+.45f*investigate+.16f*std::sin(2.36f*t),
                  -.123f*investigate-.112f*attack+.048f*breath,
                  .077f*std::sin(t*2.33f)+.383f*investigate-.31f*roll);
        Axes belly(thorax.at(0,.018f,-.042f),cant*.64f,
                   -.08f-.39f*flight+.15f*std::sin(3.17f*t-.75f)-.536f*attack+.57f*settle,
                   .097f*std::sin(1.96f*t-.83f)-.28f*roll);
        belly.c=belly.at(0,-.276f,0);
        float lunge=smooth((strike-.22f)*3.4f)*(1-smooth((strike-.81f)*5.27f));
        V3 light=thorax.at(.032f*std::sin(2.77f*t),.247f+.074f*wind+.039f*std::sin(t*3.19f),
                            .402f+.37f*lunge+.086f*investigate);
        return {thorax,hood,belly,light,beat,lift,flight,lunge};
    }
    Chain mothLeg(const MothJoints &j,float side) const {
        // Keep a perched foot planted. Legs trail the lifted abdomen, then
        // the two ankles unfold at different times before the flare.
        const V3 hip=j.thorax.at(.088f*side,-.022f,-.039f);
        float floaty=clamp(j.flight+.68f*wind+.862f*attack,0.f,1.f);
        float lag=std::sin(t*4.84f-1.3f*side);
        V3 tip={side*(.24f+.17f*floaty)+floaty*(.14f*lag+.076f*breath),
                .066f+floaty*(.392f+.134f*lag+.47f*attack)+.122f*wind,
                .085f*side-floaty*(.52f+.144f*std::sin(t*3.22f+side)+.418f*attack)};
        if(dot(tip-hip,tip-hip)>1.74f*1.74f)tip=hip+unit(tip-hip)*1.74f;
        V3 knee=hinge(hip,tip,{side*(.494f+.341f*floaty),.06f,-1},.861f,.887f);
        return {hip,knee,tip};
    }
    Chain mothArm(const MothJoints &j,float side,bool lower) const {
        auto &ch=j.thorax;
        V3 socket=ch.at(.125f*side,lower?.212f:.407f,.059f);
        V3 hand=j.light+V3{.097f*side,-.035f,-.02f};
        if(!lower)
            return {socket,hinge(socket,hand,ch.x*side-ch.y*(.71f+.18f*breath),.53f,.56f),hand};
        // Long hunting arms start low. Draw both elbows back, flare the
        // claws on the downswing, and snap inwards just before contact.
        float sweep=smooth((strike-.26f-.039f*side)*3.85f)*(1-smooth((strike-.76f)*4.17f));
        float idle=std::sin(t*3.09f+.726f*side);
        float together=.5f+.5f*std::sin(t*1.73f+.792f*side);
        V3 tail=ch.at(side*(.107f+.30f*together+.24f*j.flight+.68f*wind),
                    -.637f-.35f*together-.08f*idle+.414f*wind-.14f*settle,
                    .33f-.54f*j.flight+.13f*idle-.278f*wind);
        V3 claw=socket+V3{side*(.582f-.431f*sweep),-.196f-.47f*sweep,1.375f};
        hand=tail+(claw-tail)*sweep;
        V3 elbow=hinge(socket,hand,{side,.179f,-.821f},.718f,.846f);
        return {socket,elbow,hand};
    }
    struct Wing {
        // Frames are in model metres. A panel always has the same span,
        // even when the leading edge turns almost edge on to the viewer.
        struct Rib {V3 centre,chord,normal;float camber;};
        static constexpr int count=16;
        array<Rib,count+1> ribs;
        Axes axes;
        bool high;
        float side;
        Wing(const Axes &frame,bool front,float s):axes(frame),high(front),side(s){}
        V3 point(float u,float v) const {
            u=clamp(u,0.f,1.f)*count;
            int j=std::min(int(u),count-1);
            auto section=[v](const Rib &r) {
                return r.centre+r.chord*v+r.normal*((1-v*v)*r.camber);
            };
            return section(ribs[j])*(1-(u-j))+section(ribs[j+1])*(u-j);
        }
        V3 eye() const {return point(high?.564f:.618f,high?.133f:-.047f)+axes.z*.066f;}
    };
    Wing panel(const Axes &ch,float side,bool high,float beat) const {
        float flight=std::max(walk,air);
        // During a dip the hindwing unfurls a fraction later. Keep one
        // deep stroke, a swept dive and a cupped landing in the attack.
        const float lag=(high?0:.51f)+.057f*side;
        const float stow=.5f+.5f*std::sin(2.29f*t+.46f*std::sin(4.35f*t)+lag);
        const float twitch=smooth((std::sin(3.29f*t+lag)-.52f)*2.083f);
        const float power=(.044f+.124f*twitch+.576f*flight)*(1-.81f*attack);
        const float drive=-.287f-.353f*stow+.33f*investigate+.26f*flight
                          -.732f*wind+.165f*settle;
        Wing w(ch,high,side);
        V3 spar=ch.at(.108f*side,high?.385f:.279f,high?-.051f:-.128f);
        for(int i=0;i<=Wing::count;++i) {
            float u=float(i)/Wing::count;
            const float flex=u*u;
            const float cycle=beat-lag-.35f*u-1.08f*flex;
            const float v=strike-.061f*lag-.089f*flex;
            const float pulse=1.22f*smooth(v*6.85f)-2.31f*smooth((v-.139f)*3.64f)
                            +1.94f*smooth((v-.57f)*4.91f)-.85f*smooth((v-.752f)*6.27f);
            float theta=drive+power*std::cos(cycle)+pulse
                       -.177f*u+.204f*flex*std::sin(4.98f*t+lag-2*u);
            if(!high)theta=.825f*theta-.11f;
            theta=clamp(theta,-1.482f,1.19f);
            float sn=std::sin(theta),cs=std::cos(theta);
            V3 span=ch.x*(side*cs)+ch.z*sn,face=ch.z*cs-ch.x*(side*sn);
            for(const auto &plane:guard) {
                if(plane.clearance>3.36f)continue;
                float pressure=smooth((dot(spar,plane.normal)-plane.clearance+.982f)/.76f);
                float into=dot(span,plane.normal);
                if(pressure<=0 || into<=0)continue;
                V3 slip=span-plane.normal*into;
                if(dot(slip,slip)<.24f)slip=slip-face*.67f;
                span=unit(span*(1-pressure)+unit(slip)*pressure);
                V3 out=unit(V3{-span.z*side,0,span.x*side});
                face=unit(face*(1-pressure)+out*pressure);
            }
            if(i)spar=spar+span*((high?2.604f:2.48f)/Wing::count);
            float twist=(.045f+.314f*flight)*std::sin(cycle-.48f)*u
                       +.176f*flex*std::sin(t*4.78f-2.65f*u+lag)
                       +pulse*.14f-.16f*wind;
            V3 chord=ch.y*std::cos(twist)+face*std::sin(twist);
            V3 normal=face*std::cos(twist)-ch.y*std::sin(twist);
            float envelope=std::sqrt(std::max(0.f,4*u*(1-u)));
            const float bulge=smooth(u*3.42f);
            float mid=high?.036f+.64f*u+.699f*flex:-.074f-.942f*u+.107f*envelope;
            float width=high?.035f+.701f*envelope*(.34f+.66f*bulge)+.18f*flex*envelope
                            :.043f+.635f*envelope*(.37f+.63f*bulge);
            if(high) {
                // A steep broken forewing leading to a scimitar tip.
                mid+=.091f*envelope*bulge+.204f*smooth((u-.647f)*4.41f);
                width+=.053f*bulge-.078f*smooth((u-.37f)*8.3f);
            }
            if(!high)mid-=.138f*envelope*bulge;
            const float cup=.129f*std::sin(pi*u)*std::sin(cycle+.45f)*flight;
            V3 centre=spar+ch.y*mid+face*(cup+.132f*flex-.072f*envelope);
            // Either spar can become the uppermost one when she banks.
            // Bound the full pitched rib including its convex membrane.
            // Sweep backwards in the horizontal plane so the dive angle
            // cannot carry the tucked wing back up through a lintel.
            const float camber=(.095f+.048f*std::cos(cycle))*envelope;
            const float reach=std::abs(chord.y)*width+std::abs(normal.y)*camber;
            const float press=std::max(0.f,centre.y+reach+.24f-ceiling);
            const float droop=press*press/(.173f+press);
            centre.y-=droop;
            centre=centre-V3{face.x,0,face.z}*(.32f*droop);
            const float low=std::max(0.f,reach+.24f-centre.y);
            centre.y+=low*low/(.147f+low);
            w.ribs[i]={centre,chord*width,normal,camber};
        }
        // Orient the lamp to its own patch of the membrane.
        float p=high?.564f:.618f;
        V3 along=unit(w.point(p+.061f,0)-w.point(p-.061f,0));
        V3 upright=unit(w.point(p,.42f)-w.point(p,-.42f));
        const auto cross=[](V3 a,V3 b) {
            return V3{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
        };
        w.axes.c=w.point(p,0);
        w.axes.z=unit(cross(along,upright))*side;
        w.axes.x=unit(cross(upright,w.axes.z))*side;
        w.axes.y=upright;
        return w;
    }
