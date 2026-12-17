// Included in Study. The head, pulley and the body of the bell each
// have a different pivot. Keep the front of the bell free of loose cords.
    void clapperFace(const Axes &c,float swing) {
        part(Anatomy::Clapper,c,{.204f,.301f,.181f});
        // A cracked inverted face. The lip opens towards the support chain,
        // so both eyes remain visible at the bottom of the chinless mask.
        float cry=dead?0.f:.109f+.084f*breath+.67f*wind+.79f*attack+.23f*investigate;
        V3 mouth=c.at(0,.132f,.14f);
        const int rim=detail?14:8;
        disk(s,mouth,c.x*.082f,c.y*(.018f+.067f*cry),c.z,crimson*.61f,rim);
        disk(s,mouth+c.z*.003f,c.x*.068f,c.y*(.011f+.059f*cry),c.z,voidInk,rim);
        if(detail && cry>.28f)for(int i=-2;i<=2;i++) {
            V3 tooth=mouth+c.z*.007f+c.x*(i*.019f)+c.y*(.047f*cry+.006f);
            s.section(tooth,tooth-c.y*(cry*(.021f+.008f*(i%2))),.008f,.006f,1,vellum,4);
        }
        for(float side:{-1.f,1.f}) {
            V3 socket=c.at(side*.084f,-.074f,.132f);
            V3 front=Sculpt::unit(c.z+c.x*(side*.251f));
            V3 across=Sculpt::unit(c.x-c.z*(side*.251f));
            disk(s,socket,across*.064f,c.y*.048f,front,voidInk,rim);
            float open=dead?0.f:std::max(act,eyeOpen(t,side>0,2,5.71f));
            eye(s,socket+front*.012f,across,c.y+across*(side*.16f),front,.042f,.029f,
                {clamp(gaze-swing,-1.f,1.f),-.22f+.11f*breath},open,
                mint,oil,detail,!dead);
            V3 ear=c.at(side*.203f,.021f,.009f);
            s.section(ear,ear-c.y*.092f,.021f,.007f,1,brass,detail?4:3);
            if(!detail)continue;
            // Porcelain cracks travel around the sockets rather than
            // forming a straight, painted seam across the eye.
            V3 last=socket+across*(side*.041f)-c.y*.034f;
            for(int j=0;j<4;j++) {
                V3 next=c.at((.115f+.018f*(j%2)-.024f*j)*side,-.124f-.039f*j,
                             .143f-.0052f*j*j);
                s.section(last,next,.0041f,.0023f,1,oil,3);
                if(j==1)s.section(next,next-c.x*(side*.03f)+c.y*.015f,.003f,.001f,1,oil,3);
                last=next;
            }
        }
    }
    void bellInsignia(const Axes &b) {
        // A recessed, pointed pair of louvres, a welded top boss and
        // rivets. Wrap the brass trim onto the actual flared wall.
        auto on=[&](float x,float y,float height=0.f) {
            float rad=.404f-.206f*(y-.53f)+height;
            return b.at(x,y,std::sqrt(std::max(.001f,rad*rad-x*x)));
        };
        V3 crown=on(0,.779f,.022f);
        for(float sign:{-1.f,1.f}) {
            V3 root=on(sign*.15f,.337f,.019f),top=on(sign*.15f,.652f,.027f);
            V3 mid=on(0,.648f,.03f);
            s.strip(root,top,mid,on(0,.337f,.02f),b.z,voidInk);
            s.face(top,crown,mid,b.z,voidInk);
            s.section(root,top,.023f,.016f,1,brass,4);
            s.section(top,crown,.016f,.028f,1,vellum,4);
            s.section(root,on(0,.337f,.021f),.029f,.03f,1,brass,4);
            for(int i=1;i<=3;++i) {
                V3 p=on(sign*.053f,.338f+i*.077f,.048f);
                V3 w=b.x*.042f,h=b.y*.008f;
                s.strip(p-w-h,p+w-h,p+w+h,p-w+h,b.z,patina);
            }
        }
        s.section(crown,on(0,.324f,.05f),.017f,.025f,1,brass,4);
        for(int i=0;i<(detail?24:12);i++) {
            float a=i*2*pi/(detail?24:12);
            V3 dir=b.x*std::cos(a)+b.z*std::sin(a);
            V3 p=b.c+dir*.722f+b.y*.045f;
            s.section(p,p+dir*.036f,.025f,.021f,1,i%3?brass:oil,detail?4:3,2);
        }
        if(!detail)return;
        V3 last=b.at(.383f,.686f,.098f);
        for(int i=1;i<=7;++i) {
            float a=.294f+.148f*(i%2)+.058f*i;
            float rad=.384f+.326f*std::pow(i/7.f,1.9f);
            V3 next=b.at(std::cos(a)*rad,.648f-i*.091f,std::sin(a)*rad);
            s.section(last,next,.021f,.012f,1,voidInk,4);
            last=next;
        }
    }
    void belfry(const Axes &frame,const Axes &bell,float swing) {
        V3 pivot=frame.at(-.707f,-.112f,-.109f);
        s.section(pivot,frame.at(.624f,-.112f,-.109f),.116f,.114f,1,oil,detail?8:5,2);
        s.section(pivot,pivot-frame.x*.194f,.124f,.129f,1,brass,detail?8:5,3);
        // A single closed section through the pulley and the red winding
        // replaces three overlapping tubes. The six spokes turn with it.
        auto radial=[&](float a) {
            return frame.y*std::cos(a)+frame.z*std::sin(a);
        };
        const int segments=detail?18:12;
        V3 prev=radial(swing);
        for(int i=0;i<segments;i++) {
            V3 next=radial(2*pi*((i+1)%segments)/segments+swing);
            V3 n=V3::unit(prev+next);
            auto band=[&](float r0,float x0,float r1,float x1,V3 normal,Color colour) {
                V3 a=pivot+frame.x*x0,b=pivot+frame.x*x1;
                s.strip(a+prev*r0,a+next*r0,b+next*r1,b+prev*r1,normal,
                        colour*(.91f+.21f*normal.y-.09f*normal.x));
            };
            band(.396f,-.161f,.383f,-.104f,n,brass);
            band(.383f,-.104f,.383f,-.009f,n,crimson);
            band(.383f,-.009f,.396f,.049f,n,brass);
            band(.252f,-.119f,.252f,-.004f,n*-1,crimson);
            for(float sign:{-1.f,1.f}) {
                float edge=-.056f+sign*.105f;
                band(.396f,edge,.334f,edge,frame.x*sign,brass);
                band(.334f,edge,.252f,sign<0?-.119f:-.004f,
                     V3::unit(frame.x*sign-n*.5f),crimson);
            }
            if(i%(segments/6)==0) {
                V3 hub=pivot-frame.x*.129f;
                s.section(hub+prev*.106f,hub+prev*.36f,.036f,.032f,.83f,oil,detail?4:3);
            }
            prev=next;
        }
        V3 pull=pivot+frame.z*.334f-frame.x*.081f;
        auto coil=[&](V3 p){return drape.hang(pull,p,{-1,0,.26f});};
        V3 heel=coil({-1.087f+.087f*swing,.054f,.694f+.09f*breath});
        vessel<4>(s,pull,coil(pull+V3{-.228f,-.637f,.23f}),
                  coil({-1.17f+.39f*swing,.461f,.627f}),heel,.028f,.023f,crimson,detail?12:7);
        vessel<4>(s,heel,coil({-1.077f,.036f,1.12f}),coil({-.527f,.034f,.994f}),
                  coil({-.636f,.049f,.792f}),.024f,.020f,crimson,detail?10:6);
        // Waxed mourning cloth thrown over the yoke. The front is open
        // and drops farther at the back, revealing the porcelain face.
        for(float sign:{-1.f,1.f}) {
            V3 a=bell.at(.11f*sign,1.04f,-.084f),b=frame.at(.61f*sign,-.017f,-.261f);
            V3 c=bell.at(.594f*sign,.42f,-.078f);
            s.strip(a,b,c,bell.at(.51f*sign,.669f,.162f),bell.z,coat*.56f);
            s.section(a,c,.062f,.046f,1,oil,detail?5:4);
            if(!detail)continue;
            for(int i=0;i<4;i++) {
                V3 p=a+(c-a)*(.18f+.21f*i);
                s.section(p,p+(c-a)*.043f,.065f,.065f,1,brass,5);
            }
        }
    }
    void bell() {
        const auto [frame,shell,clapper,swing,cant]=bellJoints();
        V3 suspension=frame.c;
        // The pulley projects beyond the stock. Give it its own contact
        // sphere so that the casting can settle without burying the wheel.
        brace(frame.at(-.771f,-.112f,-.109f),shell.at(0,.116f,0),.744f);
        const size_t casting=r.data.size();
        part(Anatomy::Reliquary,shell,{.727f,.974f,.727f});
        for(size_t i=casting;i<r.data.size();i++) {
            auto &v=r.data[i];
            if(v.c.x<.22f && v.c.y<.083f)v.c=voidInk;
            else v.material=64;
        }
        bellInsignia(shell);
        belfry(frame,shell,swing);
        rags(Axes(frame.at(0,.051f,-.327f),0,.343f,cant*.432f),.768f,.585f,1.758f,coat*.613f,23,true);
        for (float sign:{-1.f,1.f}) {
            const auto [hip,knee,foot]=bellLeg(frame,sign);
            bone(suspension,hip,1.42f,true);
            size_t leg=r.data.size();
            bone(hip,knee,1.151f);
            bone(knee,foot,1.16f);
            V3 band=knee+(foot-knee)*.34f;
            s.section(band,band+(foot-knee)*.078f,.093f,.083f,1,crimson,detail?6:4,3);
            ribbon(band,.352f,3*t+sign,crimson,.042f);
            for (int digit=-1;digit<2;digit++) {
                auto v=foot+V3{digit*.157f,-.151f,.347f-.106f*std::abs(digit)};
                r.anatomy.limb(r.data,Anatomy::Claw,detail,foot,v,Y,1.168f,1.146f);
            }
            limb(leg,sign>0,hip,knee,foot,.162f);
        }
        V3 wire=clapper.at(0,.248f,-.009f);
        s.section(suspension,wire,.082f,.061f,1,voidInk,detail?6:4);
        s.section(wire,wire+clapper.y*.093f,.101f,.089f,1,brass,detail?6:4,3);
        clapperFace(clapper,swing);
        for (int i=0;i<15;i++) {
            float a=i*2*pi/15,b=(i+1)*2*pi/15;
            if(std::sin(a)>.81f)continue;
            V3 p=shell.at(.665f*std::cos(a),0,.665f*std::sin(a));
            V3 q=shell.at(.665f*std::cos(b),0,.665f*std::sin(b));
            V3 drop={swing*.38f+.072f*std::sin(t*3.33f+i),-.403f-.127f*std::sin(i*2.169f),
                     .132f*std::cos(3.91f*t+i*.653f)};
            if(std::sin(b)<.82f)vessel<3>(s,p,p+drop,q+drop,q,.011f,.008f,brass,detail?7:5);
            V3 end=p+drop*1.327f;
            const int facets=detail?5:4;
            s.section(p,end,.013f,.009f,1,oil,3);
            s.section(end+Y*.083f,end+Y*.032f,.024f,.042f,1,brass,facets,3);
            s.section(end-Y*.067f,end,.02f,.041f,1,pink,facets,1,1);
            s.section(end,end+Y*.037f,.041f,.022f,1,orange,facets,0,1);
        }
        // Share each cross-section with the next link. Short straight
        // cylinders would leave daylight through the top of the eyelet.
        const int links=detail?14:10;
        auto loopRing=[&](int j) {
            float a=(j%links)*2*pi/links;
            V3 d={std::cos(a),std::sin(a),0};
            V3 p=suspension+V3{.126f*d.x,.191f+.163f*d.y,-.104f};
            return array<V3,4>{p+d*.042f,p+Z*.042f,p-d*.042f,p-Z*.042f};
        };
        auto last=loopRing(0);
        for(int i=1;i<=links;++i) {
            auto next=loopRing(i);
            for(int j=0;j<4;++j) {
                int k=(j+1)%4;
                V3 n=V3::unit(V3::cross(next[j]-last[j],last[k]-last[j]));
                s.strip(last[j],next[j],next[k],last[k],n,brass*(.91f+.21f*n.y-.09f*n.x));
            }
            last=next;
        }
    }
