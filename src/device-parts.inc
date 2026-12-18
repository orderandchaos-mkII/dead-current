    // Both ends of the instrument tube are open, including the centre of
    // the luminous rim. The reticle is projected on the shared optical axis.
    void rim(float radius, float thick, float z, float end, Color c, bool lit=false) {
        const int n=16;
        for(int i=0;i<n;++i) {
            auto radial=[](float a){return V3{std::cos(a),std::sin(a),0};};
            V3 a=radial((i+.5f)*2*pi/n), b=radial((i+1.5f)*2*pi/n);
            auto point=[](V3 v,float r,float d){return V3{0,128,d}+v*r;};
            float r=radius-thick;
            V3 normal=unit(a+b);
            strip(point(a,r,z),point(a,radius,z),point(b,radius,z),point(b,r,z),back,c,lit);
            strip(point(a,radius,z),point(b,radius,z),point(b,radius,end),point(a,radius,end),normal,c);
            strip(point(a,r,end),point(b,r,end),point(b,r,z),point(a,r,z),normal*(-1),lead);
            strip(point(a,r,end),point(a,radius,end),point(b,radius,end),point(b,r,end),{0,0,1},c);
        }
    }
    void optics() {
        if(kit.has(Pinpoint)) {
            shell(0,63,23,96,45,19,10,lead,4);
            rim(58,9,31,55,brass);
            rim(53,4,29,31,neon,true);
            for(float s:{-1.f,1.f}) {
                shell(s*49,96,39,83,10,23,7,indigo);
                panel(s*49-4,85,38,8,18,ice,1);
            }
        } else if(kit.has(Horizon)) {
            shell(0,60,0,214,42,17,9,indigo,4);
            rim(67,12,-54,248,lead);
            for(float z:{-54.f,4.f,194.f,232.f})rim(74,9,z,z+16,brass);
            rim(63,7,-55,-54,ice,true);
            section({0,181,92},{0,218,92},25,29,1,nickel,12,2);
            for(float s:{-1.f,1.f})
                section({s*54,128,92},{s*87,128,92},27,29,1,indigo,12,2);
            for(int i=0;i<12;i++) {
                const float a=i*pi/6;
                band(68*std::cos(a),128+68*std::sin(a),-35,-5,5,6,oil,6,1);
            }
        } else window(kit.has(Oracle));
    }
    void core() {
        if(kit.has(Reservoir)) reservoir();
        if(kit.has(Flux)) flux();
        if(kit.has(Drum)) {
            // Saddle tanks on a common winding spindle.
            for(float s:{-1.f,1.f}) {
                const float x=s*83;
                band(x,-48,-43,105,45,45,indigo,12,3);
                band(x,-48,-56,-43,36,46,brass,12,1);
                band(x,-48,-58,-56,29,29,oil,12,1);
                band(x,-48,-60,-58,21,21,neon,10,1,1);
                band(x,-48,-63,-60,14,14,lead,10,1);
                for(float z:{-27.f,55.f,94.f})band(x,-48,z,z+9,48,48,pewter,12,3);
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
            float x=small ? -65 : -89, y=small ? -6 : 9, z=small ? 74 : 141;
            shell(x+14,y,z,z+123,25,17,7,lead,4);
            band(x,y,z-6,z+132,16,16,brass,8,3);
            band(x,y,z-7,z-6,11,11,oil,8,1);
            band(x,y,z-8,z-7,6,6,pink,8,1,1);
            band(x,y,z+123,z+140,20,20,oil,10,3);
            band(x,y,z+140,z+141,12,12,pink,8,2,1);
            for(int i=0;i<4;++i)band(x,y,z+12+i*21,z+19+i*21,19,19,burgundy,8,3);
        }
    }
    void grip() {
        const bool wood=kit.has(Walnut);
        if(!wood && !kit.has(Spur))return;
        for(float s:{-1.f,1.f}) {
            V3 a{s*31,-55,26},b{s*34,-149,-8};
            section(a,b,14,16,2.6f,wood?walnut:indigo,8,3);
            if(wood) {
                for(int i=0;i<5;i++)
                    side(s*50,-128+i*12,-20+i*4,43,4,brass);
                for(float k:{.15f,.82f}) {
                    V3 centre=a+(b-a)*k;
                    section(centre,centre+V3{s*19,0,0},6,6,1,brass,7,2);
                }
            } else {
                section(b,b+V3{s*3,-23,-27},14,9,1.8f,lime,7,2);
                side(s*50,-134,-16,16,58,lime,0,23);
            }
        }
    }
    void foregrip() {
        const bool rake=kit.has(Rake);
        if(!rake && !kit.has(Post))return;
        const float z=mount.fore;
        shell(0,-70,z-48,z+49,39,18,9,steel,4);
        const V3 a{0,-77,z+(rake?31:0)}, b{0,rake?-158.f:-192.f,z-(rake?42:0)};
        section(a,b,32,30,1.13f,lead,8,2);
        for(int j=0;j<5;++j) {
            V3 p=a+(b-a)*(.17f*j+.15f);
            section(p,p+(b-a)*.07f,33,34,1.13f,rake?lagoon:nickel,8,3);
        }
        section(b,b+(b-a)*.13f,34,38,1.13f,rake?brass:indigo,8,2);
    }
    void stock() {
        const bool pad=kit.has(Cradle);
        if(!pad && !kit.has(Strut))return;
        for(float x:{-32.f,32.f}) {
            section({x,-39,-31},{x,-85,-189},10,12,1,pewter,7);
            if(!pad)section({x,-85,-189},{x,-181,-225},12,10,1,oil,7,2);
        }
        if(pad) {
            shell(0,-87,-234,-93,45,28,14,walnut,6);
            shell(0,-127,-251,-214,49,70,18,lead,8);
            for(int i=0;i<6;++i) panel(-33,-178+i*18,-252,66,6,slate);
            shell(0,-84,-194,-169,47,28,12,brass);
        } else {
            shell(0,-85,-202,-179,47,13,8,lead,3);
            shell(0,-181,-238,-213,46,13,9,lagoon,3);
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
            band(0,0,z-12,z+25,57,53,steel,12,3);
            band(0,0,z+25,z+147,34,33,pewter,12,2);
            for(float u:{26.f,43.f,115.f,128.f})band(0,0,z+u,z+u+8,39,39,brass,12,3);
            bore(0,0,z+156,35,lead);
        } else if(kit.has(Stub)) {
            // A ported sleeve vents at the shoulder of the shorter bore.
            band(0,0,z-78,z-2,63,59,indigo,12,3);
            band(0,0,z-61,z-45,65,65,coral,12,3);
            for(int i=0;i<10;i++) {
                const float a=i*pi/5;
                band(61*std::cos(a),61*std::sin(a),z-42,z-6,8,8,oil,6,3);
            }
        }
    }
    void muzzle() {
        const float z=mount.thread+(kit.has(Lance)?134:0);
        if(kit.has(Hush)||kit.has(Surge))
            wave(kit.has(Surge),z);
        if(kit.has(Veil)) {
            shell(0,0,z-4,z+189,56,55,20,indigo,8);
            for(int i=0;i<5;++i)shell(0,0,z+18+i*31,z+27+i*31,59,58,20,lead);
            band(0,0,z+188,z+197,47,44,pewter,12,2);
            bore(0,0,z+202,36,lead);
        }
        if(kit.has(Choke)) {
            band(0,0,z-5,z+79,64,43,brass,12,3);
            for(float h:{3.f,31.f,64.f})
                band(0,0,z+h,z+h+10,65-h/4,63-h/4,slate,12,3);
            bore(0,0,z+86,43,lead);
        }
    }
