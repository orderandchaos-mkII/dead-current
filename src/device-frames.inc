// Alignment in drawing space. The iron post is independent of the
// muzzle because the last section of barrel can have a thread protector.
struct FrameMount {
    float tip, thread, muzzle, fore, trigger, slide;
};
constexpr FrameMount mounts[frameCount]={
    {418,474,502,304,0,53}, {398,471,490,304,0,45}, {221,265,309,0,0,38},
    {661,702,738,356,0,104}, {326,367,394,269,102,44}, {298,329,355,0,0,65},
    {595,628,651,388,0,108}, {382,405,431,302,0,0}
};
// The standard cell belongs to the frame. Each accessory clips over its
// heel. The same socket locates the pulling hand, including the tilted
// heel on a pistol and the turn at the end of a ribbon cassette.
WeaponJoint heel(const Kit &kit) {
    Item frame=kit.frame;
    if(isSidearm(frame))return kit.parts[9]==QuickMag ? WeaponJoint::pose({0,-193,-34})
                                                      : WeaponJoint::pose({0,-180,-34},0,.415f);
    if(frame==Lumen)return WeaponJoint::pose({0,-204,163});
    if(frame==Keel)return WeaponJoint::pose({0,-167,183});
    return WeaponJoint::pose({0,-186,frame==Shrike?-1.f:176.f});
}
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
    const FrameMount &mount=mounts[frameIndex(kit.frame)];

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
    void bore(float x,float y,float z,float radius,Color rim) {
        band(x,y,z-6,z,radius,radius,rim,12,2);
        band(x,y,z,z+.8f,radius*.73f,radius*.73f,oil,12,2);
    }
    void keel() {
        // Long fluted barrel and a sprung ivory upper comb. Copper cooling
        // vanes run along the sides, leaving a dark gap under the spine.
        shell(0,-8,-67,273,67,54,14,indigo,7);
        shell(0,43,-55,194,62,16,11,bone,5);
        shell(0,-38,243,444,48,29,10,indigo,6);
        band(0,0,249,699,34,27,brass,12);
        for(int i=0;i<7;++i) {
            float z=263+i*23;
            band(0,0,z,z+6,43,43,nickel,12,3);
            band(0,0,z+7,z+19,36,36,ice,12,0,1);
        }
        for(float x:{-1.f,1.f}) {
            shell(x*45,0,196,436,14,36,9,indigo,4);
            for(int j=0;j<5;++j)
                side(x*60,-23,257+j*31,17,45,brass,0,11);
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
        // A brass spool behind the trigger gives this bullpup its short,
        // deep profile. The vents are in the lime ceramic cheeks.
        shell(0,-4,-66,207,66,59,22,lead,8);
        shell(0,37,-57,232,72,24,15,lime,7);
        shell(0,-31,-51,78,70,36,17,lime,6);
        shell(0,-31,179,326,59,37,16,oil,7);
        band(0,0,187,348,44,41,brass,12,2);
        for(float s:{-1.f,1.f}) {
            shell(s*46,12,193,337,23,44,14,lime,9);
            side(s*73,29,-39,79,13,oil);
            for(int i=0;i<4;++i) {
                side(s*70,-15,216+i*24,15,51,lead,0,-14);
                side(s*71,-7,218+i*24,7,35,flame,1,-10);
            }
            side(s*71,-46,-33,82,9,lead);
            side(s*71,-32,-33,64,4,brass);
        }
        for(int i=0;i<6;++i)crown(-47,62,70+20*i,94,8,oil,15);
        band(0,0,327,351,56,58,oil,12,3);
        band(0,0,351,366,53,52,brass,12,2);
        band(0,0,366,394,42,43,lead,12);
        bore(0,0,394,44,lime);
        wear(72.5f,16,-11,181);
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
    void breaker() {
        shell(0,-2,-66,259,63,59,18,lead,6);
        shell(0,37,-56,262,66,23,14,steel,5);
        band(0,9,242,645,33,31,slate,14,2);
        band(0,-48,242,581,24,24,lead,10,2);
        band(0,-48,566,591,27,28,warning,10,2);
        for(float s:{-1.f,1.f}) {
            side(s*67,26,-31,72,8,warning);
            side(s*64,-38,132,91,15,nickel);
            for(int i=0;i<4;++i)side(s*68,27,173+i*13,7,19,oil,0,7);
            shell(s*28,-53,115,239,9,12,5,nickel,3);
        }
        r.box(0,-63,180,45,8,112,oil);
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
            band(x,6,159,413,37,34,lead,12,3);
            band(x,6,159,236,38,38,burgundy,12,3);
            band(x,6,158,166,39,39,brass,12,1);
            band(x,6,157,158,30,30,oil,12,1);
            band(x,6,235,257,39,38,brass,12,3);
            band(x,6,402,426,36,35,brass,12,3);
            bore(x,6,431,35,nickel);
        }
        shell(0,-43,237,373,57,22,14,walnut,7);
        shell(0,-44,336,351,59,24,15,brass);
        r.box(0,12,291,17,35,252,slate);
        r.box(0,46,374,29,8,31,brass);
    }
    void bolt() {
        // The cocking ear and witness marks move in the same open slot.
        float x=kit.frame==Keel ? -70 : kit.frame==Breaker ? -66 : -72;
        float z=kit.frame==Shrike ? 174 : kit.frame==Keel ? 181 : 159;
        shell(x,14,z-59,z+18,8,11,5,pewter,3);
        section({x,13,z},{x-28,22,z},11,11,1.1f,brass,7);
        shell(x-31,22,z-19,z+17,10,15,7,enamel,3);
        panel(x-36,15,z-20,10,13,glow,1);
    }
    void pack(bool charged) {
        const auto light=charged ? glow : slate;
        if(small) {
            auto at=[](float t){return V3{0,-24-.84f*t,35-.37f*t};};
            section(at(37),at(162),25,28,1.36f,pewter,8,1);
            section(at(155),at(176),34,35,1.27f,oil,8,2);
            section(at(171),at(186),39,37,1.27f,enamel,8,2);
            for(float s:{-1.f,1.f})
                for(int j=0;j<5;j++) {
                    const V3 c=at(59+j*18);
                    section(c+V3{s*23,0,0},c+V3{s*28,0,0},6,6,1,light,6,2,charged);
                }
            section(at(32),at(58),23,23,1.4f,brass,8,1);
        } else if(kit.frame==Vesper||kit.frame==Shrike) {
            const float z=kit.frame==Shrike ? -1 : 176;
            shell(0,-83,z-32,z+33,32,45,13,brass,4);
            for(float s:{-1.f,1.f}) {
                auto disc=[&](float a,float b,float rad,Color c,bool lit=false) {
                    section({s*a,-127,z},{s*b,-127,z},rad,rad,1,c,14,2,lit);
                };
                disc(0,42,59,oil);
                disc(40,46,56,brass);
                disc(46,48,46,light,charged);
                disc(48,51,36,lead);
                disc(51,54,15,enamel);
                for(int i=0;i<3;i++) {
                    V3 a{s*50,-127+24*std::cos(i*2*pi/3),z+24*std::sin(i*2*pi/3)};
                    section(a,a+V3{s*3,0,0},7,7,1,light,6,2,charged);
                }
            }
        } else {
            const bool heavy=kit.frame==Keel;
            float z=heavy ? 183 : 163, y=heavy ? -161 : -198;
            shell(0,(-38+y)/2,z-38,z+39,37,(-38-y)/2,8,slate,5);
            shell(0,y+7,z-44,z+44,42,13,7,enamel,4);
            shell(0,-49,z-31,z+32,35,14,6,brass,4);
            for(float s:{-1.f,1.f}) {
                side(s*38,y+28,z-27,53,-103-y,oil);
                for(int i=0;i<(heavy?3:5);++i)
                    side(s*39,y+32+i*17,z-22,43,9,light,charged);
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
                V3 rim{i?37.f:-37.f,6,155};
                if(i<energy)cartridge(rim,kit.ammo(),24);
                else if(pose.loading && pose.time<.24f)
                    cartridge(rim-V3{0,0,pose.spent*38},kit.ammo(),24);
                if(pose.time>=.313f && i>=energy && i<energy+pose.count)
                    cartridge(rim+pose.carrier(),ammo,24);
            }
        }
    }
    void assemble(int energy,bool optic,bool light,Item ammo) {
        const bool scoped=optic && kit.zoom();
        const int f=kit.frame;
        const auto start=r.data.size();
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
            } else band(0,0,125,264,26,26,lead,10,2);
            move(slide,[&]{
                if(f==Morrow)morrow();else kite();
                meter(pose.display(energy));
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
                    shells(energy,ammo);
                    break;
                case Toll:
                    toll();
                    move(pose.hinge,[&]{twin();shells(energy,ammo);});
                    break;
            }
            meter(pose.display(energy));
            if(!isShotgun(f))move(slide,[&]{bolt();});
        }
        if(!isShotgun(f))
            move(pose.pack,[&]{pack(pose.fresh || energy>0);});
        // The icon exporter and workbench compare each added component
        // against the stock triangle stream. Keep the sockets in order.
        move(small ? slide : WeaponJoint{},[&]{
            if(scoped) optics();
            else markings(mount.tip,pose.hinge);
        });
        core();
        move(pose.hinge,[&]{muzzle();});
        chip();
        // The Toll's side rail opens with the paired barrels.
        if(f==Toll)move(pose.hinge,[&]{rail(light);});
        else rail(light);
        move(gripMount,[&]{grip();});
        move(f==Breaker ? pumpTravel : pose.hinge,[&]{foregrip();});
        stock();
        move(pose.hinge,[&]{barrel();});
        if(isMagazine(kit.parts[9]))
            move(pose.pack,[&]{move(heel(kit),[&]{magazine(kit.parts[9]);});});
        for(size_t i=start;i<r.data.size();++i) {
            auto &v=r.data[i];
            if(v.paint.x==0 && v.paint.y==0 && v.paint.z==0)v.paint=v.p;
            v.p=v.p*.001f;
            v.paint=v.paint*.001f;
        }
    }

};
