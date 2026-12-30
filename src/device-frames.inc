// Magazine ends below the feed socket share a common hand contact.
WeaponJoint spine(float angle) {
    return WeaponJoint::pose({0,19-115*std::sin(angle),115*(1-std::cos(angle))},0,-angle);
}
WeaponJoint pull(Item magazine) {
    if(magazine==SpineMag)return spine(1.06f);
    if(magazine==WellMag)return WeaponJoint::pose({0,-87,14});
    if(magazine==HeelMag)return WeaponJoint::pose({0,-61,0});
    if(magazine==QuickMag)return WeaponJoint::pose({0,-62,0});
    return {};
}
struct Assembly : Prop {
    const DevicePose &pose;
    Sections *sections=nullptr;
    int finish=r.detailTier;

    // Paint and geometry both start in the rest pose. A cycling bolt must
    // carry its scratches with it as well as its highlights.
    template<class Draw> void move(const WeaponJoint &joint, Draw draw) {
        const auto first=r.data.size();
        draw();
        for(size_t i=first;i<r.data.size();++i) {
            auto &v=r.data[i];
            v.paint=v.p;
            v.p=joint.at(v.p);
            v.n=joint.turn(v.n);
        }
    }
#include "device-sockets.inc"
    // Hand-painted break lines on the two sloping shoulders. The crown
    // dimensions follow the straight portion of each frame's upper shell,
    // stopping before the return bevel, raised rail and mounting sockets.
    void receiverInk() {
        if(!finish)return;
        struct Crown { float half,cut,height,from,to; };
        constexpr Crown crowns[frameCount]={
            {71,16,57,-54,40}, {69,25,55,-47,115}, {55,24,51,-35,94}, {62,11,59,-48,184},
            {72,15,61,-113,261}, {51,13,55,-37,307}, {66,14,60,-48,250}, {75,25,57,-16,122}
        };
        const auto crown=crowns[frameIndex(kit.frame)];
        const float run=crown.to-crown.from;
        const Color trim=kit.frame==Keel?indigo:kit.frame==Morrow?burgundy:enamel;
        const Color pale=trim*.39f+white*.58f;
        for(float s:{-1.f,1.f}) {
            const V3 n{s*.70710678f,.70710678f,0};
            auto at=[&](float x,float t,float offset=.52f) {
                return V3{s*(crown.half-crown.cut+crown.cut*x),crown.height-crown.cut*x,crown.from+t*run}+n*offset;
            };
            // Broad, broken edge light over a darker lacquer return.
            face(at(.036f,0),at(.33f,.018f),at(.055f,.87f),n,pale);
            face(at(.93f,.17f),at(.974f,1),at(.61f,.96f),n,trim*.52f);
            // A recessed stroke indicator travels with the pump, hinge
            // or charging lever. No lamp and no mark across the sight.
            strip(at(.34f,.14f),at(.8f,.18f),at(.8f,.65f),at(.34f,.61f),n,lead);
            const float stroke=.535f-.36f*(pose.pump+pose.slide+pose.open);
            strip(at(.40f,stroke,.96f),at(.72f,stroke+.026f,.96f),
                  at(.72f,stroke+.09f,.96f),at(.40f,stroke+.064f,.96f),n,edge);
            if(finish<2)continue;
            for(int i=0;i<3;++i) {
                const float t=.72f+.074f*i;
                strip(at(.21f,t,.87f),at(.69f,t+.032f,.87f),at(.69f,t+.064f,.87f),
                      at(.21f,t+.032f,.87f),n,i==2?coral:oil);
            }
            if(finish>=3) {
                // Chipped paint in two scales and a hairline on its lip.
                face(at(.19f,.054f,1),at(.48f,.034f,1),at(.33f,.129f,1),n,oil);
                face(at(.48f,.034f,1),at(.53f,.062f,1),at(.33f,.129f,1),n,nickel);
                face(at(.6f,.081f),at(.78f,.09f),at(.48f,.124f),n,slate);
            }
        }
        const float z=small?-58.f:-79.f-mount.tail;
        // Screen reflections sit beneath the segmented digits and LEDs.
        // Keep the metal lip off the narrower pistol instrument.
        const float w=small?34:39;
        face({-w,17,z-.31f},{-23,29,z-.31f},{-5,29,z-.31f},back,lead);
        face({-w,17,z-.31f},{-5,29,z-.31f},{-w,1,z-.31f},back,oil*.76f+slate*.37f);
        panel(-w,-13,z-.25f,2*w,1.6f,slate);
        if(finish>=2)for(float s:{-1.f,1.f}) {
            panel(s*(w-1)-1,-7,z-.39f,1.65f,11,pewter);
            panel(s*(w-2)-1,-10,z-.39f,3,2,brass);
        }
        if(finish>=3 && !small)for(float s:{-1.f,1.f})for(float h:{-28.f,28.f}) {
            float x=s*(ember?42:54);
            panel(x-2,h-.61f,z-1.32f,4,1.22f,oil);
        }
    }
    void bore(float x,float y,float z,float radius,Color rim) {
        band(x,y,z-6,z,radius,radius,rim,12,2);
        band(x,y,z,z+.8f,radius*.73f,radius*.73f,oil,12,2);
    }
    void keel() {
        // Long fluted barrel and a sprung ivory upper comb. Copper cooling
        // vanes run along the sides, leaving a dark gap under the spine.
        shell(0,-8,-67,268,67,54,14,indigo,7);
        shell(0,43,-55,194,62,16,11,bone,5);
        shell(0,-56,243,444,48,10,6,indigo,4);
        band(0,0,249,269.6f,46,45,brass,12,2);
        band(0,0,424.4f,439,45,37,brass,12,1);
        band(0,0,439,699,34,27,brass,12);
        for(float x:{-1.f,1.f}) {
            shell(x*45,53,188,436,14,7,5,indigo,3);
            for(int j=0;j<5;++j)
                side(x*60,48,257+j*31,12,10,brass,0,6);
            side(x*68,-19,-38,199,12,oil);
            for(int j=0;j<6;++j) {
                side(x*69,-16,-31+29*j,20,7,ice,1);
            }
            section({x*24,24,432},{x*20,20,649},5,4,1,pewter,6);
            r.box(x*39,57,-2,11,8,88,brass);
        }
        crown(-40,60,77,80,15,indigo,-17);
        crown(-40,60,96,80,4,lagoon,-17);
        wear(68,-11,2,182);
        for(float z:{439.f,470.f,576.f,644.f})
            band(0,0,z,z+12,37,38,indigo,12,3);
        band(0,0,652,712,44,44,lead,12,3);
        band(0,0,665,677,46,46,bone,12);
        band(0,0,712,738,39,38,brass,12);
        bore(0,0,738,39,nickel);
    }
    void shrike() {
        // Keep the spool tucked under the middle of the yellow shroud.
        // The padded tail carries on behind it, even without a stock.
        const float backEdge=-68-mount.tail;
        shell(0,-4,backEdge,281.6f,66,59,22,lead,8);
        shell(0,37,backEdge+12,281.6f,72,24,15,lime,7);
        shell(0,-31,backEdge+10,89,70,36,17,lime,6);
        shell(0,-4,backEdge-3,backEdge+15,73,68,19,oil,4);
        shell(0,-4,backEdge+12,backEdge+18,72,66,18,brass);
        shell(0,-57,256,454,59,10,7,oil,4);
        shell(0,55,263,459,69,9,6,lime,4);
        band(0,0,436.4f,470,45,41,brass,12,1);
        for(float s:{-1.f,1.f}) {
            side(s*69.5f,49,298,132,6,oil);
            side(s*73,29,backEdge+34,137,13,oil);
            for(int j=0;j<3;++j)side(s*71,-46,backEdge+32+15*j,7,30,oil,0,9);
            side(s*71,-46,-33,82,9,lead);
            side(s*71,-32,-33,64,4,brass);
            side(s*67,-41,114,150,12,oil);
            side(s*68,-38,124,57,5,lime);
            for(int j=0;j<4;j++)side(s*73,25,172+j*24,12,28,oil,0,14);
        }
        for(int i=0;i<6;i++)crown(-47,62,151+20*i,94,8,oil,15);
        band(0,0,449,473,56,58,oil,12,3);
        band(0,0,473,488,53,52,brass,12,2);
        band(0,0,488,516,42,43,lead,12);
        bore(0,0,516,44,lime);
        wear(72.5f,16,-11,275);
    }
    void morrow() {
        // A long moving upper slide with a cutaway over a hot inner tube.
        shell(0,12,-45,317,51,43,13,pewter,6);
        shell(0,46,-41,302,41,13,7,nickel,4);
        for(float s:{-1.f,1.f}) {
            side(s*52,-8,-33,94,42,lead);
            for(int i=0;i<6;++i)
                side(s*53,-5,-30+i*13,7,34,i==1?burgundy:slate,0,9);
            side(s*52,12,91,195,21,oil);
            for(int i=0;i<7;++i)
                side(s*53,15,103+i*25,18,15,neon,1,-6);
            side(s*52,-13,77,213,6,burgundy);
        }
        crown(-28,60,76,56,148,oil);
        for(int i=0;i<6;++i)crown(-22,61,86+i*23,44,12,burgundy);
        wear(52.4f,-20,74,190);
    }
    // Open loading ports. The return bevel, inner wall and inset stop
    // remain visible until a cartridge actually covers the opening.
    void chamber(float x,float y,float z,float end,float r,float outer) {
        constexpr int sides=12;
        for(int j=0;j<sides;++j) {
            auto radial=[](int i) {return V3{std::cos(i*2*pi/sides),std::sin(i*2*pi/sides),0};};
            const auto a=radial(j),b=radial(j+1),n=unit(a+b);
            auto pt=[&](V3 d,float radius,float at){return V3{x,y,at}+d*radius;};
            strip(pt(a,r+2,z),pt(a,outer,z),pt(b,outer,z),pt(b,r+2,z),back,brass);
            strip(pt(a,r,z+4),pt(a,r+2,z),pt(b,r+2,z),pt(b,r,z+4),unit(back-n*2),nickel);
            strip(pt(a,r,end),pt(a,r,z+4),pt(b,r,z+4),pt(b,r,end),n*(-1),oil);
        }
        band(x,y,z,z+9,outer,outer,brass,sides);
        band(x,y,end,end+1,r,r,lead,sides,1);
    }
    void breaker() {
        shell(0,16,-66,259,63,41,16,lead,6);
        shell(0,-39,-65,110,62,23,16,lead,5);
        for(float s:{-1.f,1.f})
            shell(s*43,-39,101,259,19,22,10,lead,4);
        chamber(0,-48,244,344,21,25);
        shell(0,37,-56,262,66,23,14,steel,5);
        band(0,9,242,645,33,31,slate,14,2);
        band(0,-48,251,581,24,24,lead,10,2);
        band(0,-48,566,591,27,28,warning,10,2);
        for(float s:{-1.f,1.f}) {
            side(s*67,26,-31,72,8,warning);
            side(s*64,-38,132,91,15,nickel);
            for(int i=0;i<4;++i)side(s*68,27,173+i*13,7,19,oil,0,7);
            shell(s*31,-53,111,244,8,13,5,nickel,3);
        }
        r.box(0,-26,173,47,4,138,oil);
        r.box(0,40,434,22,7,359,lead);
        for(int i=0;i<14;++i)r.box(0,47,266+i*24,24,4,10,slate);
        for(float z:{529.f,562.f})shell(0,-12,z,z+16,36,66,21,lead,4);
        shell(0,17,579,613,37,36,16,steel,4);
        band(0,7,611,626,38,38,warning,12,3);
        bore(0,7,651,34,nickel);
        crown(-45,61,-36,90,17,warning,14);
        wear(64,-30,-15,221);
    }
    void pump() {
        const float z=mount.fore;
        shell(0,-44,z-81,z+87,53,39,23,lagoon,8);
        for(int i=0;i<8;++i)
            shell(0,-43,z-62+18*i,z-53+18*i,57,43,22,i==6?warning:lead);
        for(float s:{-1.f,1.f})
            shell(s*45,-28,201,z-65,9,12,5,nickel,3);
    }
    void toll() {
        shell(0,-5,-65,158,72,55,24,burgundy,7);
        shell(0,9,-24,157,75,48,25,walnut,6);
        shell(0,2,124,157,77,55,19,brass,5);
        for(float s:{-1.f,1.f}) {
            shell(s*64,-51,92,236,13,14,8,brass,4);
            for(int i=0;i<3;++i)
                side(s*76,-14,9+i*14,7,43,edge,0,27);
            side(s*76,-17,4,99,4,oil);
            section({s*69,-50,226},{s*83,-50,226},16,15,1,brass,10,2);
            section({s*83,-50,226},{s*86,-50,226},9,8,1,lead,8,2);
        }
        shell(0,53,-31,94,20,8,5,brass);
        wear(75.7f,-9,13,90);
    }
    void twin() {
        for(float s:{-1.f,1.f}) {
            const float x=s*37;
            chamber(x,6,160,257,29,37);
            band(x,6,167,413,36,34,lead,12,2);
            band(x,6,168,236,36,36,burgundy,12);
            band(x,6,235,257,37,37,brass,12,2);
            band(x,6,402,426,36,35,brass,12,3);
            bore(x,6,431,35,nickel);
        }
        shell(0,-43,237,373,57,22,14,walnut,7);
        shell(0,-44,336,351,59,24,15,brass);
        r.box(0,12,291,17,35,252,slate);
        r.box(0,46,374,29,8,31,brass);
    }
    void bolt() {
        const float z=mount.bolt,x=chargerX(kit.frame);
        section({small?-46.f:-61.f,4,z},{x,10,z},10,10,1.1f,brass,7);
        shell(x,10,z-15,z+15,12,15,7,enamel,3);
        panel(x-5,3,z-16,10,13,glow,1);
    }
    void pack(bool charged) {
        const auto light=charged ? glow : slate;
        if(small) {
            move(handleJoint(),[&]{
                const auto lip=profile(-159,20,24,6);
                const auto nose=profile(pistolRoof-5,20,24,6);
                loft(lip,nose,pewter);
                endPlate(nose,brass,true);
                for(float s:{-1.f,1.f})
                    for(int j=0;j<5;j++)
                        r.box(s*20,-134+j*19,-9,1,6,12,light,charged);
                const auto mid=profile(-157,34,38,9);
                const auto shoulder=profile(-149,33,37,9);
                loft(mid,shoulder,oil);
                loft(shoulder,profile(-149,20,24,6),slate);
                // A wedge transitions from the sloping cell to a level
                // pad. This gives the pull tab a full-width seat.
                auto pad=profile((mount.heelY+53)/std::cos(cellPitch),36,39,9);
                for(auto &p:pad)p.y+=p.z*std::tan(cellPitch);
                loft(pad,mid,enamel);
                for(int i=1;i<7;++i)
                    face(pad[0],pad[i],pad[i+1],{0,-std::cos(cellPitch),std::sin(cellPitch)},lead);
            });
        } else {
            // The removable tongue stops just shy of the well roof.
            move(WeaponJoint::pose({0,0,mount.feed}),[&]{
                const auto nose=profile(wellRoof-3,24,26,6);
                loft(profile(-123,24,26,6),nose,pewter);
                endPlate(nose,brass,true);
                r.box(0,wellRoof-3,0,31,2,18,light,charged);
                shell(0,-118,-33,33,34,6,4,slate,2);
            });
        }
        if(small)return;
        if(kit.frame==Vesper||kit.frame==Shrike) {
            const float z=mount.feed;
            const float y=mount.heelY+53;
            shell(0,y+22,z-32,z+32,32,24,9,brass,4);
            for(float s:{-1.f,1.f}) {
                auto disc=[&](float a,float b,float rad,Color c,bool lit=false) {
                    section({s*a,y,z},{s*b,y,z},rad,rad,1,c,14,2,lit);
                };
                disc(0,42,53,oil);
                disc(40,46,50,brass);
                disc(46,48,43,light,charged);
                disc(48,51,33,lead);
                disc(51,54,14,enamel);
                for(int i=0;i<3;i++) {
                    V3 a{s*50,y+24*std::cos(i*2*pi/3),z+24*std::sin(i*2*pi/3)};
                    section(a,a+V3{s*3,0,0},6,6,1,light,6,2,charged);
                }
            }
            shell(0,mount.heelY+6,z-30,z+30,35,6,4,enamel,2);
        } else {
            float z=mount.feed,y=mount.heelY;
            shell(0,(y-115)/2,z-38,z+39,37,(-115-y)/2,8,slate,5);
            shell(0,y+10,z-42,z+42,41,10,6,enamel,4);
            for(float s:{-1.f,1.f}) {
                side(s*38,y+24,z-27,53,-146-y,oil);
                for(int i=0;i<(kit.frame==Keel?3:5);++i)
                    side(s*39,y+27+i*15,z-22,43,7,light,charged);
            }
            panel(-24,y+27,z-39,48,7,light,charged);
        }
    }
#include "device-parts.inc"
    void cartridge(V3 base, Item type, float radius) {
        const Color paper=type==SaltShot ? nickel : type==Furnace ? oil :
                          type==Slug ? Color{.092f,.226f,.82f} : coral;
        const Color rim=type==SaltShot ? pewter : type==Furnace ? warning : brass;
        const float x=base.x,y=base.y,z=base.z;
        band(x,y,z,z+5,radius+2,radius+2,rim,10,3);
        band(x,y,z+5,z+21,radius,radius,rim,10);
        band(x,y,z+21,z+86,radius,radius,paper,10,2);
        band(x,y,z+68,z+76,radius+.6f,radius+.6f,rim,10);
        band(x,y,z-1,z,radius*.42f,radius*.42f,oil,8,1);
        band(x,y,z-2,z-1,radius*.31f,radius*.31f,edge,8,1);
        band(x,y,z+86,z+90,radius,radius-4,paper,10,2);
    }
    void shells(int energy, Item ammo) {
        if(kit.frame==Breaker) {
            if(pose.loading && pose.shell>0 && pose.shell<.6f)
                cartridge(pose.carrier(),ammo,17);
        } else if(kit.frame==Toll) {
            if(pose.change)energy=0;
            for(int i=0;i<2;++i) {
                V3 rim{i?37.f:-37.f,6,DevicePose::breech};
                if(i<energy)cartridge(rim,kit.ammo(),24);
                else if(pose.loading && pose.time<.24f)
                    cartridge(rim-V3{0,0,pose.spent*38},kit.ammo(),24);
                if(pose.time>=.313f && i>=energy && i<energy+pose.count)
                    cartridge(rim+pose.carrier(),ammo,24);
            }
        }
    }
    void assemble(int energy,bool optic,bool light,Item ammo,bool readout=true) {
        const bool scoped=optic && kit.zoom();
        const int f=kit.frame;
        const auto start=r.data.size();
        size_t cursor=start;
        const auto mark=[&](int part) {
            if(sections)(*sections)[part]={cursor,r.data.size()};
            cursor=r.data.size();
        };
        const WeaponJoint gripMount=WeaponJoint::pose({0,0,mount.trigger});
        const WeaponJoint slide=WeaponJoint::pose({0,0,-mount.slide*pose.slide});
        const WeaponJoint pumpTravel=WeaponJoint::pose({0,0,-mount.slide*pose.pump});
        move(gripMount,[&]{handle();});
        if(small) {
            shell(0,-39,-31,f==Morrow?263:153,43,15,8,enamel,5);
            if(f==Morrow) {
                band(0,9,92,355,26,26,lead,12);
                band(0,9,311,338,34,35,brass,12,2);
                bore(0,9,355,27,nickel);
            } else {
                band(0,0,125,264,26,26,lead,10,2);
                kiteTip();
            }
            move(slide,[&]{
                if(f==Morrow)morrow();else kite();
                bolt();
                meter(readout?pose.display(kit,energy):-1);
                receiverInk();
                track(false);
            });
        } else {
            switch(f) {
                case Lumen: lumen(); break;
                case Vesper: vesper(); break;
                case Keel: keel(); break;
                case Shrike: shrike(); break;
                case Breaker:
                    breaker();
                    move(pumpTravel,[&]{pump();bolt();});
                    break;
                case Toll:
                    toll();
                    move(pose.hinge,[&]{twin();});
                    break;
            }
            meter(readout?pose.display(kit,energy):-1);
            receiverInk();
            track(false);
            move(f==Breaker?pumpTravel:pose.hinge,[&]{track(true);});
            if(!isShotgun(f)){
                feedWell();
                move(slide,[&]{bolt();});
            }
            // Fixed guide behind the travelling cocking ear.
            if(f!=Toll){
                const float z=mount.bolt;
                shell(-69,5,z-mount.slide-14,z+15,10,11,5,lead,3);
                side(-80,1,z-mount.slide-8,mount.slide+17,7,slate);
            }
        }
        if(small)move(slide,[&]{sockets();});
        else sockets();
        move(pose.hinge,[&]{sideTrack();});
        mark(fit::Body);
        if(hasCoil(f))coilCartridge();
        mark(coilSlot);
        if(isShotgun(f))move(pose.hinge,[&]{shells(energy,ammo);});
        else move(pose.pack,[&]{pack(pose.fresh || energy>0);});
        mark(Feed);
        // Keep each mount contiguous for the workbench and art exporter.
        move(small ? slide : WeaponJoint{},[&]{
            if(scoped) {shoe(false);optics();}
            else markings(mount.tip,pose.hinge);
        });
        mark(0);
        if(kit.has(Drum))
            onBoss({-83,-48,21},{-115,-4,68},.66f,true,[&]{core();});
        else if(kit.has(Reservoir))
            onBoss({-73,-44,34},{-105,-4,68},.7f,true,[&]{core();});
        else if(kit.has(Flux)) {
            onBoss({-67,4,61},{-85,-4,68},.83f,false,[&]{core();});
            coreSeat(27*.83f,8);
        } else if(kit.has(Flywheel)) {
            onBoss({-53,-27,86},{-85,-4,68},.88f,false,[&]{core();});
            coreSeat(41*.88f,12);
        }
        mark(1);
        move(pose.hinge,[&]{muzzle();});
        mark(2);
        const V3 chipFace{small?-72.f:-85.f,4,-33};
        const V3 seat=kit.has(Gyro)?V3{-30,0,-20}:kit.has(Echo)?V3{-59,11,-30}:V3{-43,13,-4};
        move(small?slide:WeaponJoint{},[&]{onBoss(seat,chipFace,.68f,false,[&]{chip();});});
        mark(3);
        // The Toll's side rail opens with the paired barrels.
        if(f==Toll)move(pose.hinge,[&]{rail(light);});
        else rail(light);
        mark(4);
        move(gripMount,[&]{grip();});
        mark(5);
        move(f==Breaker ? pumpTravel : pose.hinge,[&]{foregrip();});
        mark(6);
        move(WeaponJoint::pose({0,0,-mount.tail}),[&]{stock();});
        mark(7);
        move(pose.hinge,[&]{barrel();});
        mark(8);
        if(isMagazine(kit.parts[9]))
            move(pose.pack,[&]{move(heel(kit),[&]{magazine(kit.parts[9]);});});
        mark(9);
        for(size_t i=start;i<r.data.size();++i) {
            auto &v=r.data[i];
            if(v.paint.x==0 && v.paint.y==0 && v.paint.z==0)v.paint=v.p;
            v.p=v.p*.001f;
            v.paint=v.paint*.001f;
        }
    }

};
