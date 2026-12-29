    // Device parts use drawing-space Y for the insertion axis. A well
    // consists of an outer shell, a return lip and recessed inner faces.
    // There is deliberately no cap across its opening.
    using Loop = array<V3,8>;
    static Loop profile(float y,float w,float d,float c) {
        return {{{w-c,y,-d},{w,y,c-d},{w,y,d-c},{w-c,y,d},
                 {c-w,y,d},{-w,y,d-c},{-w,y,c-d},{c-w,y,-d}}};
    }
    void loft(const Loop &a,const Loop &b,Color colour) {
        for(int i=0;i<8;++i) {
            const int j=(i+1)%8;
            const V3 n=unit(cross(b[i]-a[i],a[j]-a[i]));
            strip(a[i],b[i],b[j],a[j],n,colour*(.92f+.12f*n.y-.07f*n.x));
        }
    }
    void endPlate(const Loop &a,Color c,bool up) {
        for(int i=1;i<7;++i)
            face(a[0],a[up?i+1:i],a[up?i:i+1],up?top:top*-1,c);
    }
    void socket(float mouth,float roof,float w,float d,float thickness,Color lip) {
        const Loop rim=profile(mouth,w+thickness,d+thickness,9);
        const Loop entry=profile(mouth,w+2,d+2,6);
        const Loop throat=profile(mouth+5,w,d,5),stop=profile(roof,w,d,5);
        loft(entry,rim,lip);
        loft(throat,entry,nickel);
        loft(stop,throat,oil);
        endPlate(stop,lead,false);
        for(float x:{-1.f,1.f})
            r.box(x*(w-.8f),mouth+6,0,2,roof-mouth-7,7,brass);
    }
    void handle() {
        move(handleJoint(),[&]{
            const auto base=profile(pistolMouth,35,40,9);
            const auto lower=profile(-141,36,41,10);
            const auto heel=profile(-132,31,36,9);
            loft(base,lower,nickel);
            loft(lower,heel,enamel);
            if(small)socket(pistolMouth,pistolRoof,24,29,11,brass);
            else endPlate(base,oil,false);
            // Moulded ribs on the outside only. Nothing spans the cell path.
            Loop last=heel;
            for(int i=0;i<5;i++) {
                const float y=-121+16*i;
                auto a=profile(y,30,35,9),b=profile(y+2,31,36,10);
                loft(last,a,lead);
                loft(a,b,slate);
                last=profile(y+6,30,35,9);
                loft(b,last,oil);
            }
            loft(last,profile(11,30,35,9),lead);
            for(float s:{-1.f,1.f}) {
                // Flush bosses accept the two replacement cheek plates.
                r.box(31*s,-126,0,3,99,21,indigo);
                for(float y:{-113.f,-47.f})
                    section({s*31,y,0},{s*33,y,0},5,5,1,brass,6,2);
            }
        });
        // Leave an open finger window under the receiver and a gap
        // between the forward edge of the bow and the nearest feed.
        constexpr V3 bow[]={{0,-44,103},{0,-103,114},{0,-119,102},{0,-119,46}};
        for(int i=1;i<4;i++)section(bow[i-1],bow[i],6,6,1.3f,steel,6);
        section({0,-48,71},{0,-90,65},7,6,1,brass,7,2);
        section({0,-90,65},{0,-101,70},6,5,1,brass,7,2);
    }
    void feedWell() {
        const float z=mount.feed;
        // The socket sits below the continuous upper shroud. The upper
        // shroud terminates above the stop, even on a ribbed fore-end.
        shell(0,-60,z-43,z+43,44,15,10,lead,5);
        move(WeaponJoint::pose({0,0,z}),[&]{
            const auto a=profile(wellMouth,40,42,9),b=profile(wellMouth+7,41,43,10);
            const auto c=profile(wellMouth+14,38,40,9);
            loft(a,b,nickel);
            loft(b,c,enamel);
            loft(c,profile(-68,40,42,9),lead);
            socket(wellMouth,wellRoof,28,30,12,brass);
            // Latch and a painted insertion witness on the near wall.
            for(float s:{-1.f,1.f}) {
                shell(40*s,-87,-14,14,4,8,3,slate,2);
                side(45*s,-89,-9,18,4,brass);
            }
        });
    }
    // A toothed T section, mirrored under the support hand. The crossbar
    // of the shoe drops into the central gap and two jaws wrap the flanges.
    void track(bool bottom) {
        const float centre=bottom?mount.fore:62;
        const float height=bottom?railBottom:railTop;
        const float root=bottom?(kit.frame==Breaker?78:kit.frame==Vesper?66:57):mount.deck;
        move(WeaponJoint::pose({0,height,centre},bottom?pi:0),[&]{
            const float y=root-std::abs(height);
            shell(0,(y-14)*.5f,-71,71,26,(-14-y)*.5f,3,lead,1.5f);
            // Narrow spine under the overhanging teeth. Keep the central
            // keyway empty and give the end stops a lighter finish.
            r.box(0,-15,0,23,8,142,oil);
            for(int i=0;i<8;i++){
                const float z=i*18-63;
                r.box(0,-8,z,44,8,12,i==0||i==7?brass:nickel);
            }
            if(bottom && root<=66)for(float s:{-1.f,1.f}) {
                side(s*26.4f,-22,-50,100,4,slate);
                side(s*26.8f,-22,-29,28,4,enamel);
            }
        });
    }
    void shoe(bool bottom) {
        move(WeaponJoint::pose({0,bottom?railBottom:railTop,bottom?mount.fore:62},bottom?pi:0),[&]{
            r.box(0,0,0,60,6,73,lead);
            r.box(0,-6,0,22,7,5,nickel);
            const size_t first=r.data.size();
            for(float s:{-1.f,1.f}) {
                r.box(s*27,-12,0,8,17,73,slate);
                r.box(s*18,-12,0,11,3,73,steel);
                for(float z:{-24.f,24.f})
                    section({s*31,-3,z},{s*34,-3,z},5,5,1,brass,6,2);
                side(s*31.6f,-5,-13,26,4,bottom?lagoon:coral);
            }
            if(sections)sections->jaws[bottom]={first,r.data.size()};
        });
    }

    void sideDock(float x,float y,float z,float depth,float width) {
        const float sign=x<0?-1.f:1.f;
        const float end=x+sign*depth;
        section({x,y,z},{end,y,z},width,width,1,lead,8,2);
        section({end,y,z},{end+sign*3,y,z},width-2,width-2,1,nickel,8,2);
        r.box(end+sign*4,y-4,z,4,8,width+3,oil);
    }
    // The two single-sided cores have different outer rims. Close each
    // against the same flat seat, leaving a recess for the projecting tab.
    void coreSeat(float radius,int sides) {
        constexpr V3 centre{-84,-4,68},depth{-5,0,0};
        auto ring=[&](int i) {
            const float angle=(i%sides)*2*pi/sides;
            const V3 d{0,std::sin(angle),std::cos(angle)};
            const V3 edge=d*(1/std::max(std::abs(d.y),std::abs(d.z)));
            return std::array<V3,3>{centre+d*radius+V3{-1,0,0},
                                    centre+d*18,centre+V3{0,6*edge.y,14*edge.z}};
        };
        auto a=ring(0);
        for(int i=1;i<=sides;++i) {
            const auto b=ring(i);
            strip(a[0],a[1],b[1],b[0],unit(cross(a[1]-a[0],b[0]-a[0])),lead);
            strip(a[1],a[2],b[2],b[1],{1,0,0},brass);
            strip(a[2],a[2]+depth,b[2]+depth,b[2],unit(cross(depth,b[2]-a[2])),slate);
            face(centre+depth,b[2]+depth,a[2]+depth,{1,0,0},oil);
            a=b;
        }
    }
    void sideTrack() {
        const auto [x,y,z]=laserMount(kit.frame);
        // The light is outboard of the fore-end and above the sliding pump.
        const bool window=hasCoil(kit.frame);
        const float frame=window?-52:small?-38:-32;
        const float lip=x+36;
        for(int i:{24,84}) {
            // The light rail hangs from the upper guard, leaving a clear
            // path through the opposite side for the removable winding.
            r.box((frame+lip)*.5f,y-7,z+i,frame-lip,14,16,lead);
            if(window)r.box(-49,y-7,z+i,6,47,16,lead);
        }
        shell(lip,y,z+7,z+103,6,11,4,slate,2);
        for(int i=0;i<5;i++)r.box(lip-7,y-12,z+16+19*i,5,24,10,i==0?brass:lead);
    }
    void sockets() {
        if(hasCoil(kit.frame))for(float s:{-1.f,1.f})sideDock(62*s,-4,68,19,21);
        if(small)sideDock(-44,4,-33,23,14);
        else sideDock(-62,4,-33,18,15);
        if(!small)for(float s:{-1.f,1.f})
            shell(s*36,-40,-72-mount.tail,-33-mount.tail,14,12,6,steel,3);
    }
    // Seat an existing sculpt on a new boss without scaling the receiver,
    // camera or hand. Symmetric tanks have independent left/right anchors.
    template<class Draw> void onBoss(V3 source,V3 target,float scale,bool pair,Draw draw) {
        const auto first=r.data.size();
        draw();
        for(size_t i=first;i<r.data.size();++i) {
            auto &p=r.data[i].p;
            const V3 offset=target-source*scale;
            p=p*scale+V3{pair&&p.x>0?-offset.x:offset.x,offset.y,offset.z};
        }
    }
