    // Both ends of the instrument tube are open, including the centre of
    // the luminous rim. The reticle is projected on the shared optical axis.
    void rim(float radius, float thick, float z, float end, Color c, bool lit=false,bool sleeve=false) {
        const int n=12;
        for(int i=0;i<n;++i) {
            auto radial=[](float a){return V3{std::cos(a),std::sin(a),0};};
            V3 a=radial((i+.5f)*2*pi/n), b=radial((i+1.5f)*2*pi/n);
            auto point=[](V3 v,float r,float d){return V3{0,128,d}+v*r;};
            float r=radius-thick;
            V3 normal=unit(a+b);
            strip(point(a,r,z),point(a,radius,z),point(b,radius,z),point(b,r,z),back,c,lit);
            strip(point(a,radius,z),point(b,radius,z),point(b,radius,end),point(a,radius,end),normal,c);
            if(!sleeve)strip(point(a,r,end),point(b,r,end),point(b,r,z),point(a,r,z),normal*(-1),lead);
            strip(point(a,r,end),point(a,radius,end),point(b,radius,end),point(b,r,end),{0,0,1},c);
        }
    }
    void optics() {
        const auto begin=r.data.size();
        if(kit.has(Pinpoint)) {
            rim(58,9,31,55,brass);
            rim(53,4,29,31,neon,true);
            for(float s:{-1.f,1.f}) {
                shell(s*49,96,39,83,10,23,7,indigo);
                panel(s*49-4,85,38,8,18,ice,1);
            }
        } else if(kit.has(Horizon)) {
            rim(67,12,-54,248,lead);
            for(float z:{-54.f,4.f,194.f,232.f})rim(74,7,z,z+16,brass,false,true);
            rim(63,7,-55,-54,ice,true);
            section({0,181,92},{0,218,92},25,29,1,nickel,12,2);
            for(float s:{-1.f,1.f})
                section({s*54,128,92},{s*87,128,92},27,29,1,indigo,12,2);
            for(int i=0;i<12;i++) {
                const float a=i*pi/6;
                band(68*std::cos(a),128+68*std::sin(a),-35,-5,5,6,oil,6,1);
            }
        } else window(kit.has(Oracle));
        // Fit the housings above the rail without shifting the reticle.
        for(size_t i=begin;i<r.data.size();++i){
            auto &v=r.data[i];
            v.p.x*=.56f;
            v.p.y=128+.56f*(v.p.y-128);
            v.n=unit({v.n.x,v.n.y,.56f*v.n.z});
        }
        // The reticle stays at one height. Each housing gets a saddle
        // carrying its actual lower contour down to the clamping shoe.
        if(kit.has(Pinpoint))shell(0,92,29,80,20,6,4,indigo,2);
        else if(kit.has(Horizon)) {
            for(float z:{32.f,76.f})shell(0,91,z,z+17,21,6,4,steel,2);
        } else shell(0,88,31,93,22,2,1,steel);

    }
    void core() {
        if(kit.has(Reservoir)) reservoir();
        if(kit.has(Flux)) flux();
        if(kit.has(Drum)) {
            // Saddle tanks on a common winding spindle.
            for(float s:{-1.f,1.f}) {
                const float x=s*83;
                band(x,-48,-43,105,45,45,indigo,10,2);
                band(x,-48,-56,-43,36,46,brass,10,1);
                band(x,-48,-58,-56,29,29,oil,10,1);
                band(x,-48,-60,-58,21,21,neon,10,1,1);
                band(x,-48,-63,-60,14,14,lead,10,1);
                for(float z:{-27.f,55.f,94.f})band(x,-48,z,z+9,48,48,pewter,10,3);
            }
        }
        if(kit.has(Flywheel)) {
            auto rotor=[&](float a,float b,float radius,Color c) {
                section({a,-27,86},{b,-27,86},radius,radius,1,c,12,2);
            };
            rotor(-53,-96,41,oil);
            rotor(-96,-101,36,brass);
            rotor(-101,-104,27,slate);
            for(int n=0;n<6;++n) {
                float a=n*pi/3;
                V3 p{-104,-27+18*std::sin(a),86+18*std::cos(a)};
                section(p,p+V3{-3,0,0},5,5,1,lime,6,2,1);
            }
        }
    }
    void chip() {
        if(kit.has(Echo))echo();
        if(kit.has(Gyro)) {
            band(-61,0,-56,23,34,33,lead,10,3);
            band(-61,0,-60,-56,27,29,brass,10,1);
            band(-61,0,-61,-60,23,23,indigo,10,1);
            panel(-82,-2,-62,42,3,ice,1);
            panel(-63,-11,-63,4,23,coral,1);
            for(int i=0;i<5;++i)panel(-74+6*i,6,-62,2,4,nickel);
        }
        if(kit.has(Cascade)) {
            shell(-67,13,-46,38,26,28,11,lead,6);
            for(int i=0;i<4;++i) {
                panel(-82+i*8,-5,-47,5,7+i*8,neon,1);
                side(-94,3,-23+i*13,7,19,brass);
            }
        }
    }
    void rail(bool light) {
        if(kit.has(Torch))lantern(light);
        if(kit.has(Laser)) {
            const auto [x,y,z]=laserMount(kit.frame);
            shell(x+14,y,z,z+123,25,17,7,lead,4);
            band(x,y,z-6,z+132,16,16,brass,8,3);
            band(x,y,z-7,z-6,11,11,oil,8,1);
            band(x,y,z-8,z-7,6,6,pink,8,1,1);
            band(x,y,z+123,z+140,20,20,oil,10,3);
            band(x,y,z+140,z+laserGlass,12,12,pink,8,2,1);
            for(int i=0;i<4;++i)band(x,y,z+12+i*21,z+19+i*21,19,19,burgundy,8,3);
        }
    }
    void grip() {
        const bool wood=kit.has(Walnut);
        if(!wood && !kit.has(Spur))return;
        // Reversible grip scales locate on the two moulded bosses.
        move(handleJoint(),[&]{
            for(float s:{-1.f,1.f}) {
                const Color c=wood?walnut:indigo;
                shell(34*s,-78,-23,23,4,54,3,c,2);
                for(int i=0;i<4;++i)
                    side(s*38.6f,-104+i*13,-17,32,5,wood?brass:lagoon,0,4);
                for(float y:{-113.f,-47.f})
                    section({s*38,y,0},{s*40,y,0},4,4,1,nickel,6,2);
                if(!wood)shell(34*s,-119,-33,-16,5,11,4,lime,2);
            }
        });
    }
    void foregrip() {
        const bool rake=kit.has(Rake);
        if(!rake && !kit.has(Post))return;
        shoe(true);
        const float z=mount.fore;
        shell(0,-113,z-34,z+39,30,9,6,steel,3);
        move(foreJoint(kit),[&]{
            const V3 a{0,-4,0},b{0,-128,0};
            section(a,b,27,25,1.14f,lead,8,2);
            for(int i=0;i<6;++i){
                V3 p{0,-19.f-18*i,0};
                section(p,p+V3{0,-8,0},28,28,1.14f,rake?lagoon:nickel,8,3);
            }
            section(b,b+V3{0,-13,0},29,32,1.12f,rake?brass:indigo,8,3);
        });
    }
    void stock() {
        const bool pad=kit.has(Cradle);
        if(!pad && !kit.has(Strut))return;
        // Keep a high bridge over the wrist and a rearward shoulder pad.
        for(float x:{-36.f,36.f}) {
            section({x,-40,-68},{x,-45,-218},9,10,1,pewter,7);
            section({x,-40,-72},{x,-43,-103},11,11,1,brass,7,3);
            if(!pad)section({x,-45,-218},{x,-170,-278},11,10,1,oil,7,2);
        }
        if(pad) {
            shell(0,-55,-279,-189,43,24,12,walnut,5);
            shell(0,-104,-303,-257,47,76,16,lead,7);
            for(int i=0;i<7;++i)panel(-33,-162+i*18,-304,66,6,slate);
            shell(0,-56,-241,-221,44,25,11,brass);
        } else {
            shell(0,-45,-233,-207,47,13,8,lead,3);
            shell(0,-170,-291,-267,46,13,9,lagoon,3);
        }
    }
    // In heel coordinates, down the negative Y axis. Each piece is an
    // additive layer, identical across its hosts in the icon catalogue.
    void magazine(Item part) {
        if(part==QuickMag) {
            // Red webbing loop secured by two brass press studs.
            constexpr Color web{.934f,.048f,.063f};
            shell(0,5,-41,41,40,14,9,lead,5);
            shell(0,-4,-37,37,42,8,5,web,3);
            for(float s:{-1.f,1.f}) {
                section({0,0,s*29},{0,-54,s*23},23,22,.32f,web,8,3);
                for(float d:{-1.f,1.f}) {
                    section({d*37,4,s*25},{d*44,4,s*25},6,6,1,brass,8,2);
                    side(d*23.4f,-41,s*25-3,6,19,bone,0,s*2);
                }
            }
            shell(0,-54,-30,30,22,9,6,web,3);
            for(float z:{-22.f,14.f})shell(0,-54,z,z+8,23,10,6,burgundy);
            panel(-12,-58,-31,24,6,edge);
        } else if(part==WellMag) {
            // Two offset stacks beneath the original feed, with a plated
            // stepped toe and bright capacity marks down both cheeks.
            shell(0,4,-46,46,45,14,9,indigo,5);
            shell(0,-35,-35,53,40,36,12,pewter,7);
            shell(0,-65,-32,60,44,14,9,indigo,5);
            shell(0,-81,-27,55,42,7,6,brass,3);
            for(float s:{-1.f,1.f}) {
                side(s*41,-50,-25,62,39,indigo,0,7);
                for(int j=0;j<3;++j)side(s*42,-47,-21+j*20,12,32,j?ice:brass,j>0,7);
                side(s*46,-1,-27,49,9,brass);
                side(s*45,-69,-21,19,8,bone);
            }
            panel(-24,-45,-36,48,24,oil);
            for(int i=0;i<3;i++)panel(-20,-42+i*7,-37,40,4,ice,1);
        } else if(part==SpineMag) {
            // A curved cassette turns forward beneath the winding spool.
            // Sweep a single chamfered profile to keep every rib joined
            // around the inside bend.
            shell(0,13,-40,40,39,17,10,brass,5);
            auto rib=[](float angle,float lip) {
                const auto joint=spine(angle);
                const float x=35+lip,z=33+lip;
                array<V3,8> ring{{{x-9,0,z},{9-x,0,z},{-x,0,z-9},{-x,0,9-z},
                                  {9-x,0,-z},{x-9,0,-z},{x,0,9-z},{x,0,z-9}}};
                for(auto &v:ring)v=joint.at(v);
                return ring;
            };
            auto a=rib(0,0);
            for(int j=1;j<=20;++j) {
                const int phase=j%4;
                auto b=rib(1.06f*j/20,phase==2 || phase==3 ? 5:0);
                for(int i=0;i<8;++i) {
                    int h=(i+1)%8;
                    const auto n=unit(cross(a[h]-a[i],b[i]-a[i]));
                    bool lit=phase==3 && (i==2 || i==6);
                    Color tint=phase==3?brass:phase==2?pewter:lead;
                    strip(a[i],a[h],b[h],b[i],n,lit?flame:tint,lit);
                }
                a=b;
            }
            move(pull(part),[&] {
                shell(0,6,-37,37,41,8,6,brass,3);
                for(float s:{-1.f,1.f})side(42*s,3,-24,48,6,oil);
            });
        } else if(part==HeelMag) {
            section({0,10,0},{0,-42,0},36,35,1.24f,indigo,8,3);
            section({0,-41,0},{0,-55,0},38,43,1.23f,brass,8,3);
            section({0,-54,0},{0,-62,0},43,40,1.23f,lead,8,3);
            for(float s:{-1.f,1.f}) {
                shell(s*32,-20,-24,24,8,24,6,burgundy,4);
                for(int i=0;i<3;i++)side(s*41,-37+i*13,-17,34,6,neon,1);
            }
            panel(-12,-35,-46,24,25,brass);
            panel(-7,-30,-47,14,15,lead);
        }
    }
    void barrel() {
        const float z=mount.thread;
        if(kit.has(Lance)) {
            coupler(z);
            band(0,0,z+5,z+25,57,53,steel,12,3);
            band(0,0,z+25,z+147,34,33,pewter,12,2);
            for(float u:{26.f,43.f,115.f,128.f})band(0,0,z+u,z+u+8,39,39,brass,12,3);
            bore(0,0,z+156,35,lead);
        } else if(kit.has(Stub)) {
            // The sleeve rides over the casing. Its internal step stops
            // against the shoulder, with an open channel all the way through.
            const V3 seat=stubSeat(kit.frame);
            auto rim=[&](float at,float w,float h,float bevel) {
                auto loop=profile(at,w,h,bevel);
                for(auto &p:loop)p=seat+V3{p.x,p.z,p.y};
                return loop;
            };
            auto last=rim(-21,75,62,27);
            auto next=[&](float at,float w,float h,float bevel,Color colour) {
                const auto edge=rim(at,w,h,bevel);
                loft(edge,last,colour);
                last=edge;
            };
            next(-21,78,65,27,nickel);
            next(-18,80,67,27,brass);
            next(-7,80,67,27,coral);
            next(-5,79,65,26,lead);
            next(13,79,61,24,indigo);
            next(17,77,57,22,steel);
            next(17,74.5f,51,22,brass);
            next(0,74.5f,51,22,slate);
            next(0,75,62,27,oil);
            next(-21,75,62,27,lead);
            for(float d:{-1.f,1.f}) {
                for(int i=0;i<4;i++)
                    side(d*79.4f,seat.y-27+i*15,seat.z-2,12,8,oil,0,-2);
                side(d*80.4f,seat.y+16,seat.z-17,9,7,edge);
            }
        }
    }
    // All emitters end on the same shoulder, including the extended
    // barrel. A visible ferrule seats the next module against that face.
    void coupler(float z) {
        band(0,0,z+.8f,z+7,39,44,brass,12,3);
    }
    void muzzle() {
        const float z=mount.thread+(kit.has(Lance)?extension:0);
        if(kit.parts[2]!=None)coupler(z);
        if(kit.has(Hush)||kit.has(Surge))
            wave(kit.has(Surge),z);
        if(kit.has(Veil)) {
            shell(0,0,z+5,z+189,56,55,20,indigo,8);
            for(int i=0;i<5;++i)shell(0,0,z+18+i*31,z+27+i*31,59,58,20,lead);
            band(0,0,z+188,z+197,47,44,pewter,12,2);
            bore(0,0,z+202,36,lead);
        }
        if(kit.has(Choke)) {
            band(0,0,z+5,z+79,64,43,brass,12,3);
            for(float h:{8.f,31.f,64.f})
                band(0,0,z+h,z+h+10,65-h/4,63-h/4,slate,12,3);
            bore(0,0,z+86,43,lead);
        }
    }
