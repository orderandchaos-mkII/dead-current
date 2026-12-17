// Included in Study. The corolla is a living iris with three tiers.
// The spinal cord joins its rear cup. It never ends on the front disk.
    void corona(const Axes &lens) {
        const float cycle=loop(.231f*t+.064f*std::sin(1.21f*t));
        const float blink=smooth(cycle*48)*(1-smooth((cycle-.031f)*21));
        float opening=dead?0.f:1.f-blink*(1-wind);
        const Color hot{1,.046f,.342f},violet{.444f,.104f,.61f};
        part(Anatomy::Iris,lens,{.293f,.297f,.304f});
        // A convex glass eye, an articulated slit and two dim catchlights.
        V3 pupil=lens.at(0,0,.157f);
        disk(s,pupil,lens.x*.255f,lens.y*.25f,lens.z,voidInk,detail?20:12);
        if(opening>.031f) {
            V3 iris=pupil+lens.z*.021f+lens.x*((.043f*gaze+.031f*breath)*(1-act));
            V3 height=lens.y*(.212f*opening),width=lens.x*(.026f+.076f*wind+.034f*attack);
            const int rim=detail?16:10;
            disk(s,iris,width*1.69f,height*1.03f,lens.z,crimson,rim);
            disk(s,iris+lens.z*.005f,width,height,lens.z,hot,rim,1);
            disk(s,iris+lens.z*.009f,width*.243f,height*.94f,lens.z,jaw,detail?12:8,1);
            if(detail) {
                for(int i=0;i<22;i++) {
                    float a=2*pi*i/22+.07f*breath;
                    V3 v=lens.x*std::cos(a)+lens.y*std::sin(a);
                    V3 b=iris+lens.z*.013f;
                    V3 delta=(lens.x*std::sin(a)-lens.y*std::cos(a))*.009f;
                    s.face(b+v*.208f-delta,b+v*.203f+delta,b+v*(.118f+.018f*std::sin(i*3.11f)),
                           lens.z,i%5?crimson*.593f:violet);
                }
            }
            disk(s,lens.at(-.119f,.112f,.212f),lens.x*.022f,lens.y*.031f,lens.z,white,detail?9:4,1);
        }
        // The opening propagates around the head. Petals bend along
        // their midribs, then roll at the edges and droop at their tips.
        for(int row=0;row<2;row++) {
            const int count=row?9:11;
            // Integrate the same eight bends at both distances. Skipping
            // every other surface row must not change the path of the tip.
            constexpr int bands=8;
            const int stride=detail?1:2;
            for(int i=0;i<count;i++) {
                const size_t start=r.data.size();
                float delay=float(i)/count;
                float u=t*2.59f-.84f*i+.762f*row;
                float flourish=smooth((wind-.27f*delay)*1.39f);
                float close=dead?.57f:smooth((strike-.21f*delay)*4.47f)*(1-smooth((strike-.63f)*2.71f));
                float a=delay*2*pi+.47f*row+.11f*breath+(row?.46f:-.38f)*flourish+.71f*close;
                V3 dir=lens.x*std::sin(a)+lens.y*std::cos(a);
                V3 right=lens.x*std::cos(a)-lens.y*std::sin(a);
                float longOne=std::cos(i*2.43f+row*.59f);
                float span=(row?.573f:.707f)+.087f*longOne+.149f*flourish;
                float azimuth=.136f*std::sin(u)-.41f*flourish+.956f*close+(row?.17f:-.297f);
                V3 core=lens.c+dir*(row?.227f:.195f)+lens.z*(row?.051f:-.088f);
                const Color edge=row?Color{.997f,.443f,.231f}:Color{.913f,.244f,.339f};
                const Color throat=row?Color{.727f,.049f,.222f}:violet*.671f;
                array<V3,3> last{};
                V3 axis=core,vein{},veinWidth{};
                for(int j=0;j<=bands;j++) {
                    float h=j/float(bands),env=std::sin(pi*h);
                    float angle=azimuth+.73f*h*std::sin(4.26f*h+u*.33f)-.42f*h*h+.22f*env;
                    V3 tangent=dir*std::cos(angle)+lens.z*std::sin(angle);
                    V3 outward=lens.z*std::cos(angle)-dir*std::sin(angle);
                    if(j)axis=axis+tangent*(span/bands)+right*((row?1:-1)*(.31f*env+.23f*h)*span/bands);
                    if(j%stride)continue;
                    float width=(row?.19f:.135f)*(.088f+env*(.92f+.28f*std::sin(4.23f*h))+.12f*(1-h));
                    float curl=.133f*h*h*std::sin(u*1.52f-4.16f*h)+.062f*env;
                    V3 centre=axis-Y*(.09f*h*h*h*(1-longOne));
                    V3 roll=outward*(curl-.031f+.016f*std::cos(h*33.f+i));
                    V3 spread=right*width+outward*(.023f*std::sin(u+14.5f*h));
                    array<V3,3> rib{centre+roll-spread,centre,centre+roll+spread};
                    V3 root=centre+outward*.007f,w=right*(.009f-.005f*h);
                    if(j) {
                        auto vertex=[&](V3 p,int col,float longitudinal) {
                            float edgeMix=h*.79f+.14f*(col!=1);
                            Color c=throat*(1-edgeMix)+edge*edgeMix;
                            if(row && i%3==1)c=c*.43f+vellum*.57f;
                            if(!row && i%3==0)c=c*.46f+patina*.54f;
                            return Vertex{p,c,outward,65,{float(col-1),longitudinal,i+row*11.f}};
                        };
                        for(int n=0;n<2;n++) {
                            float u0=h-float(stride)/bands;
                            auto p=vertex(last[n],n,u0),q=vertex(last[n+1],n+1,u0),
                                 m=vertex(rib[n+1],n+1,h),b=vertex(rib[n],n,h);
                            r.data.insert(r.data.end(),{p,q,m,m,b,p});
                        }
                        // A raised painted vein follows the fold. Keep its
                        // glowing root visible even on a distant wind-up.
                        const bool hotVein=flourish>.74f && j<=3;
                        if(detail || hotVein)
                            s.strip(vein-veinWidth,vein+veinWidth,root+w,root-w,outward,row?vellum:ochre,hotVein);
                    }
                    vein=root;veinWidth=w;
                    last=rib;
                }
                // Hooked sepals pierce the gaps between the broad petals.
                if(!row) {
                    Axes blade(core+dir*.081f);
                    blade.x=right;
                    blade.y=dir*std::cos(azimuth-.42f)+lens.z*std::sin(azimuth-.42f);
                    blade.z=Sculpt::cross(blade.x,blade.y);
                    part(Anatomy::Blade,blade,{.451f,.731f+.112f*longOne,.35f});
                } else {
                    // Filaments rise in front of the bloom. Each uncurls
                    // after the petal beside it and carries a hot anther.
                    V3 tip=core+dir*(.292f+.211f*flourish+.046f*std::sin(u)+.135f*std::max(0.f,std::cos(a)))
                            +right*(.181f*std::sin(u-.62f)) +lens.z*(.231f+.117f*close+.052f*std::sin(u));
                    vessel<3>(s,core,core+dir*.109f+lens.z*.029f,tip-dir*.16f+lens.z*.18f,
                              tip,.013f,.010f,brass,detail?6:4);
                    s.section(tip-dir*.016f,tip+dir*.052f,.024f,.014f,.834f,
                              dead?oil:flourish>.53f?mint:i%3==0?orange:Color{.803f,.965f,.183f},
                              detail?5:4,3,!dead);
                }
                spur(start,core);
            }
        }
    }
    size_t razor(const Sickle &h,float side) {
        bone(h.shoulder,h.elbow,.958f,true);bone(h.elbow,h.wrist,.91f);
        const size_t knife=r.data.size();
        s.section(h.wrist,h.at(.11f),.087f,.063f,1,crimson,detail?6:4,3);
        // A pale, chipped cutting edge around a dark chitin spine.
        V3 a=h.wrist,b=a,c=a;
        const int segments=detail?16:8;
        for(int i=1;i<=segments;++i) {
            float u=float(i)/segments;
            V3 core=h.at(u),tangent=Sculpt::unit(core-h.at(u-.026f));
            V3 across=Sculpt::unit(Sculpt::cross(X*side,tangent))*side;
            V3 flank=Sculpt::unit(Sculpt::cross(tangent,across));
            float width=.092f*(1-u)+.066f*std::sin(pi*u);
            V3 edge=core+across*width;
            V3 ridge=core+flank*(width*.25f);
            V3 back=core-across*(width*.56f);
            // Both ends taper to a single point.
            if(i==1) {
                s.face(a,edge,ridge,flank,jaw);
                s.face(b,ridge,back,flank,crimson*.66f);
                s.face(back,edge,a,flank*-1,brass);
            } else if(i==segments) {
                s.face(core,b,a,flank,jaw);
                s.face(core,c,b,flank,crimson*.66f);
                s.face(a,c,core,flank*-1,brass);
            } else {
                s.strip(a,edge,ridge,b,flank,jaw);
                s.strip(b,ridge,back,c,flank,crimson*.66f);
                s.strip(a,c,back,edge,flank*-1,brass);
            }
            if(i>1 && i%2 && u<.88f)
                s.section(back,back-tangent*.121f-across*.118f,.039f,.003f,.55f,vellum,detail?4:3,1);
            a=edge;b=ridge;c=back;
        }
        return knife;
    }
    void negative() {
        const auto j=negativeJoints();
        auto &body=j.body;
        V3 hips=j.hips(),chest=j.chest();
        vessel<5>(s,hips,body.at(-.04f,.38f,-.193f),body.at(.035f,.27f,.31f),chest,
                  .134f,.108f,crimson,detail?8:5);
        rags(Axes(hips+Y*.167f,0,.38f),.288f,.316f,.75f,oil*.79f,15,true);
        for(float sign:{-1.f,1.f}) {
            for(int n=0;n<7;n++) {
                float z=(n-3)*.141f;
                vessel<4>(s,body.at(0,.193f,z),body.at(.383f*sign,.218f,z-.092f),
                          body.at(.439f*sign,-.26f,z),body.at(.067f*sign,-.29f,z+.09f),
                          .047f,.020f,jaw*.816f,detail?6:4);
            }
            for(bool fore:{false,true}) {
                const auto [hip,mid,hock,ankle,foot]=negativeLeg(j,sign,fore);
                size_t leg=r.data.size();
                bone(hip,mid,1.043f,true);bone(mid,hock,.886f);bone(hock,ankle,.824f);
                s.section(ankle,ankle+V3{sign*.083f,.117f,-.196f},.047f,.003f,.72f,jaw,detail?4:3,1);
                for(int i=-1;i<=1;++i) {
                    V3 toe=foot+V3{i*.126f,.021f,.254f-.055f*std::abs(i)};
                    vessel<3>(s,ankle,ankle-Y*.19f,foot+Y*.112f,toe,.045f,.007f,vellum,detail?5:3);
                }
                limb(leg,(fore?4:0)+(sign>0),hip,hock,ankle,.134f);
            }
            size_t arm=r.data.size();
            auto blade=sickle(j,sign);
            auto split=razor(blade,sign);
            limb(arm,2+(sign>0),blade.shoulder,blade.elbow,blade.wrist,.092f);
            if(dead)regions[used-1].split=split;
        }
        V3 prev=chest;
        for(int i=1;i<=14;i++) {
            float u=i/14.f;
            V3 knot=j.neck(u);
            s.section(prev,knot,.078f,.066f,1,crimson,detail?5:4);
            V3 lug=prev*.74f+knot*.26f;
            s.section(lug,knot,.113f,.071f,1,vellum,detail?5:4,1);
            if(i<12)s.section(lug,lug+V3{0,.081f,-.158f},.051f,.005f,.87f,jaw,detail?4:3);
            prev=knot;
        }
        part(Anatomy::Cocoon,Axes(j.lens.at(0,0,-.23f),0,1.33f),{.148f,.218f,.14f});
        corona(j.lens);
        brace(j.lens.c,chest,.236f);
        // Exposed, perforated film unspooling from the croup.
        V3 p=hips;
        constexpr int frames=20;
        for(int i=0;i<frames;i++) {
            float u=float(i+1)/frames;
            V3 q=hips+V3{.28f*u+.263f*std::sin(10*u+1.1f*t)*u,-1.23f*u,-1.239f*u};
            q=drape.hang(hips,q,Z*-1);
            q.y=std::max(.042f,q.y);
            s.strip(p-X*.053f,p+X*.053f,q+X*.053f,q-X*.053f,Z,i%2?crimson:pink*.54f);
            if(detail) {
                V3 line=p+Z*.005f,end=q+Z*.005f,w=X*.017f;
                s.strip(line-w,line+w,end+w,end-w,Z,oil);
            }
            p=q;
        }
    }
