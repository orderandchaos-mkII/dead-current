// Included in Study. The four lamps are real cages carried by the wing
// spars. Paint is in wing coordinates so it doesn't slide during a turn.
    void wingLamp(const Wing &w) {
        V3 c=w.eye(),x=w.axes.x*w.side,y=w.axes.y,n=w.axes.z;
        // The lids chase one another around the four windows. The grid
        // stays fixed while individual shutters move behind the bars.
        float lag=w.high?(w.side<0?0.f:.36f):(w.side<0?.68f:.565f);
        float cycle=loop((t-lag+.14f*std::sin(.76f*t))*.286f);
        float close=smooth(cycle*43)*(1-smooth((cycle-.032f)*27));
        float open=dead?0.f:1-.97f*close*(1-act);
        const float a=w.high?.265f:.233f,b=w.high?.253f:.206f;
        const int ndiv=detail?16:10;
        // A raised, black-edged eyespot with a second, dim rear window.
        auto rim=[&](float u,float k,float depth) {
            return c+x*(a*k*std::cos(u))+y*(b*k*std::sin(u))+n*depth;
        };
        for(int j=0;j<ndiv;++j) {
            float u=j*2*pi/ndiv,v=(j+1)*2*pi/ndiv;
            s.strip(rim(u,1.52f,-.106f),rim(v,1.52f,-.106f),rim(v,1.18f,.014f),
                    rim(u,1.18f,.014f),n,j%4?voidInk:oil);
            s.strip(rim(u,1.18f,.014f),rim(v,1.18f,.014f),rim(v,1.01f,.04f),
                    rim(u,1.01f,.04f),n,j%3?crimson:brass);
        }
        disk(s,c+n*.034f,x*a*1.075f,y*b*1.075f,n,voidInk,ndiv);
        disk(s,c-n*.154f,x*a*1.18f,y*b*1.18f,n*-1,voidInk,ndiv);
        Color glow=Color{1,.067f,.323f}+Color{0,.38f,.19f}*(wind+.45f*attack);
        if(open>.01f) {
            disk(s,c+n*.046f,x*a,y*b*open,n,glow,ndiv,1);
            disk(s,c+n*.05f,x*(a*.64f),y*(b*open*.82f),n,glow+Color{0,.23f,.13f},ndiv,1);
            disk(s,c-n*.158f,x*(a*.76f),y*(b*open*.84f),n*-1,glow*.61f,ndiv,1);
        }
        for(int j=-2;j<=2;++j) {
            float e=.371f*j;
            V3 p=c+x*(e*a);
            V3 h=y*(b*std::sqrt(1.06f-e*e));
            V3 off=n*(.058f+.044f*(1-e*e));
            V3 start=p-h+n*.055f,end=p+h+n*.055f;
            V3 mid=p+off;
            if(detail) {
                s.section(start,mid,.010f,.010f,.86f,voidInk,3);
                s.section(mid,end,.010f,.010f,.86f,oil,3);
                V3 latch=start+h*.425f+off*.088f;
                s.section(latch-y*.015f,latch+y*.02f,.017f,.018f,1,j%2?brass:crimson,3);
            } else {
                // Follow the bend of the cage in its own plane. Each
                // strip still clears the shutter when the wing folds.
                V3 wire=x*.012f;
                s.strip(start-wire,start+wire,mid+wire,mid-wire,n,voidInk);
                s.strip(mid-wire,mid+wire,end+wire,end-wire,n,oil);
            }
        }
    }
    void wing(const Wing &w) {
        const bool high=w.high;
        const Color scale{.289f,.161f,.342f}, goldDust{.923f,.68f,.452f};
        auto point=[&](float u,float v){return w.point(u,v);};
        auto normal=[&](float u){return w.ribs[int(u*Wing::count+.5f)].normal;};
        // The pose already supplies a piecewise linear spar. Split only
        // the decorated tip between ribs, for the narrow warning bands.
        constexpr int tipRibs=6,scales=30;
        const int lanes=Wing::count+(detail?tipRibs:0),bands=detail?6:4;
        auto along=[&](int j) {
            int extra=detail?std::max(0,j-(Wing::count-tipRibs)):0;
            return (j-.5f*extra)/Wing::count;
        };
        // Keep both outer rows on the same hem for either level of
        // detail. Only the inner membrane needs a coarser division.
        auto chord=[&](int row) {
            if(!detail && (row&1))return row==1?-2.f/3:2.f/3;
            return 2.f*row/bands-1;
        };
        auto wear=[&](int j){return .5f+.5f*std::sin(j*7.186f+w.side+(high?0:1.613f));};
        for(int j=0;j<lanes;++j) {
            float a=along(j),b=along(j+1),m=.5f*(a+b);
            const float chip=wear(int(m*scales));
            V3 n=normal(m);
            for(int k=0;k<bands;k++) {
                float h=chord(k),g=chord(k+1);
                float v=(g+h)*.5f;
                // Warm, broken warning bands cross the tips. A dark root,
                // a bruised violet intermediate band, then a dry torn hem.
                float mark=m+.116f*v-.077f*v*v-.025f*chip;
                if(!high)mark=m-.096f*v+.042f*v*v-.041f*chip;
                Color color=mark<.24f?oil:mark<.397f?coat*.77f:scale;
                if(std::abs(v)>.75f)color=oil;
                if(mark>.727f) {
                    float d=mark-.727f;
                    color=(d<.044f || (d>.119f && d<.174f) || d>.248f)?goldDust:voidInk;
                }
                if(v<-.555f && m<.71f)color=chip>.24f?vellum*.82f:brass;
                if(k==0 || k==bands-1)color=color*.77f;
                color=color*(.783f+.252f*chip+.032f*(k%3));
                V3 p=point(a,h),q=point(b,h),r0=point(b,g),e=point(a,g);
                const float face=high?1.f:-1.f;
                Vertex p0{p,color,n,60,{a,h,face}},p1{q,color,n,60,{b,h,face}},
                       p2{r0,color,n,60,{b,g,face}},p3{e,color,n,60,{a,g,face}};
                r.data.insert(r.data.end(),{p0,p1,p2,p2,p3,p0});
            }
        }
        for(int j=0;j<Wing::count;++j) {
            float a=float(j)/Wing::count,b=float(j+1)/Wing::count;
            V3 lead=point(a,1),tip=point(b,1);
            V3 n=normal(a),end=normal(b);
            s.strip(lead+n*.006f,tip+end*.006f,point(b,.947f)+end*.006f,point(a,.947f)+n*.006f,n,voidInk);
            if(detail)s.section(lead,tip,.019f,.016f,1,j%4?oil:brass,3);
        }
        // Keep the complete fringe at both distances. Each hanging scale
        // must reach the same tip as the wing beats through a LOD change.
        for(int j=0;j<scales;++j) {
            float a=float(j)/scales,b=float(j+1)/scales,m=.5f*(a+b);
            float chip=wear(j);
            V3 n=normal(m);
            float tail=high?.0f:.48f*smooth(1-std::abs(m-.67f)*14)
                                     +.36f*smooth(1-std::abs(m-.881f)*19);
            float drop=.047f+.316f*chip*chip+tail+.211f*smooth((m-.724f)*4);
            V3 pa=point(a,-1),pb=point(b,-1);
            V3 root=point(m,-1),tangent=VisitorPose::unit(pb-pa);
            V3 torn=root+tangent*(.047f*chip)-Y*drop+n*(drop*.44f*std::sin(t*6.871f-7.397f*m));
            if(!high && !dead)torn.y=std::max(.049f,torn.y);
            // When a scale crosses a rib, follow its corner exactly.
            float bend=(int(a*Wing::count)+1.f)/Wing::count;
            const Color hem=j%3?oil:scale*.64f;
            if(bend<b) {
                V3 joint=point(bend,-1);
                s.face(pa,joint,torn,n,hem);
                s.face(joint,pb,torn,n,hem);
            } else s.face(pa,pb,torn,n,hem);
            if(detail)s.face(pa,pa+(pb-pa)*.36f,torn+n*.002f,n,chip>.6f?brass:coat*.84f);
            if(high && m>.23f) {
                V3 lead=point(a,1),tip=point(b,1);
                V3 barb=lead+(lead-tip)*.64f+Y*(.02f+.071f*chip)+n*.053f;
                s.face(lead,tip,barb,n,j%4?oil:brass);
            }
        }
        // Branching radial veins sit on the curved membrane. Sharp tips
        // are deliberately offset from the regular material bands.
        constexpr int veins=7,steps=6;
        if(detail)for(int j=0;j<veins;j++) {
            float seed=j/float(veins-1);
            float rootV=seed*1.76f-.89f;
            V3 a{},b{};
            for(int k=0;k<=steps;k++) {
                float f=float(k)/steps;
                float u=.025f+(.412f+.541f*seed)*f;
                float v=rootV-(rootV+1)*f*f;
                float width=(1-.61f*f)*(j%3?.009f:.017f);
                V3 top=normal(u)*.008f;
                V3 p=point(u,v)+top;
                V3 q=p+Y*width;
                if(k)s.strip(a,p,q,b,normal(u),j==1?crimson:voidInk);
                a=p;b=q;
            }
        }
        wingLamp(w);
    }
    void mothFeeler(const MothJoints &j,float side) {
        const Axes &hood=j.hood;
        V3 start=hood.at(.073f*side,.167f,.015f);
        size_t first=r.data.size();
        const int stems=detail?16:8;
        V3 last=start;
        for(int i=1;i<=stems;++i) {
            float u=float(i)/stems;
            float theta=u*3.59f-.38f;
            float lag=std::sin(t*4.12f-4*u+side*.86f);
            V3 p=start+hood.x*(side*(.241f*u+.292f*(.929f-std::cos(theta))))
                      +hood.y*(.312f*(std::sin(theta)+.371f)+.254f*u+.104f*lag*u)
                      +hood.z*((.226f*u+.101f*lag-.258f*j.flight)*u-.472f*attack*u*u);
            s.section(last,p,.015f-.008f*u,.014f-.008f*u,1,voidInk,3);
            V3 bone=Sculpt::unit(p-last),across=Sculpt::cross(bone,hood.z)*side;
            V3 tip=p-bone*.033f+across*(.031f+.087f*std::sin(pi*u));
            s.face(last,p,tip,hood.z,i%3?oil:brass);
            last=p;
        }
        s.section(last,last-Y*.042f,.021f,.011f,1,brass,detail?4:3,3);
        spur(first,start);
    }
    void mothLamp(const MothJoints &j) {
        const auto &h=j.hood;
        part(Anatomy::Ermine,h,{.208f,.249f,.204f});
        disk(s,h.c+h.z*.092f,h.x*.121f,h.y*.179f,h.z,voidInk,detail?12:8);
        V3 seat=h.at(0,-.149f,.162f);
        auto ring=[&](float y0,float y1,float w0,float w1,Color col) {
            s.section(seat+h.y*y0,seat+h.y*y1,w0,w1,.872f,col,detail?8:6);
        };
        ring(-.042f,.004f,.075f,.096f,brass);
        ring(.004f,.032f,.084f,.084f,voidInk);
        ring(.032f,.048f,.096f,.084f,ochre);
        ring(.048f,.247f,.076f,.071f,{.087f,.21f,.221f});
        ring(.247f,.276f,.071f,.043f,patina);
        ring(.276f,.294f,.043f,.009f,brass);
        V3 glass=seat+h.z*.069f;
        for(int i=-1;i<=1;++i) {
            V3 p=glass+h.x*(.03f*i)-h.z*(.006f*std::abs(i));
            Color fil=dead?patina:wind>.89f?pink:mint;
            V3 w=h.x*.0055f,base=p+h.y*.052f,end=p+h.y*.211f;
            s.strip(base-w,base+w,end+w,end-w,h.z,fil,!dead);
            s.face(end-w,end+w,p+h.y*.234f+h.x*(.01f*i),h.z,fil,!dead);
        }
        s.section(glass+h.x*.055f+h.y*.147f-h.z*.022f,glass+h.x*.052f+h.y*.24f-h.z*.022f,
                  .006f,.009f,1,vellum,4,1);
        // The smaller bulb hangs vertically even as the surrounding
        // wrists roll. The four wings answer it at the end of the charge.
        float power=.083f+.006f*breath+.038f*act;
        V3 bulb=j.light;
        s.section(bulb-Y*.159f,bulb-Y*.071f,.031f,.048f,1,brass,detail?6:4,1);
        auto shell=[&](float a,float b,float r0,float r1,Color colour) {
            s.section(bulb+Y*(a*power),bulb+Y*(b*power),power*r0,power*r1,1,
                      dead?oil:colour,detail?7:5,0,!dead);
        };
        shell(-1.12f,-.49f,.41f,.868f,pink);
        shell(-.49f,.48f,.868f,.9f,orange);
        shell(.48f,.89f,.9f,.5f,wind>.68f?jaw:orange);
        shell(.89f,1,.50f,.019f,pink);
        V3 line=j.belly.at(0,-.083f,.119f);
        vessel<3>(s,bulb-Y*.127f,bulb-Y*.546f,line-Y*.53f+Z*.12f,line,.018f,.009f,crimson,detail?9:6);
    }
    void mothHand(const Chain &link,float side,bool lower,float lunge) {
        V3 palm=link.end;
        V3 dir=lower?Sculpt::unit(palm-link.bend+V3{-.24f*side,-.64f,.42f*lunge}):
                     Sculpt::unit({-.66f*side,.77f,.243f});
        V3 row=Sculpt::unit(Sculpt::cross(dir,{side,.079f,.04f}));
        V3 across=Sculpt::unit(Sculpt::cross(dir,row))*side;
        V3 knuckle=palm+dir*(lower?.142f:.069f);
        s.section(palm,knuckle,.024f,lower?.048f:.028f,.79f,brass,detail?4:3,3);
        for(int i=0;i<4;i++) {
            float gap=i-1.5f;
            V3 base=knuckle+row*(gap*(lower?.029f:.013f));
            V3 vec=dir+row*(gap*(lower?.35f:.17f));
            float size=lower?.258f+.119f*lunge-.043f*std::abs(gap):.112f;
            V3 joint=base+vec*(size*.57f)-across*(size*.18f);
            V3 hook=joint+vec*(size*.41f)+across*(size*.316f);
            s.section(base,joint,lower?.021f:.012f,.013f,1,brass,3);
            s.section(joint,hook,.014f,.002f,1,lower?vellum:jaw,3);
        }
    }
    void moth() {
        const auto j=mothJoints();
        const Axes &ch=j.thorax;
        // A narrow, exposed harness between the two much larger sails.
        part(Anatomy::Cocoon,j.belly,{.122f,.29f,.112f});
        s.section(ch.at(0,-.034f,0),ch.at(0,.431f,0),.079f,.144f,.781f,oil,detail?7:5,2);
        s.section(ch.at(0,.42f,0),j.hood.c,.10f,.061f,1,crimson,detail?6:4);
        Axes hem=j.belly;
        hem.c=hem.at(0,.136f,0);
        rags(hem,.157f,.141f,.831f,coat*.74f,detail?17:9,true);
        for(float side:{-1.f,1.f}) {
            V3 hip=j.belly.at(.092f*side,.063f,.088f);
            V3 neck=ch.at(.06f*side,.424f,.057f);
            vessel<4>(s,hip,ch.at(.16f*side,.099f,.114f),ch.at(.13f*side,.314f,.198f),
                      neck,.024f,.019f,side>0?brass:crimson,detail?5:3);
            ribbon(hip,.771f+side*.128f,4.16f*t+side,crimson,.014f);
            auto fore=panel(ch,side,true,j.beat);
            auto hind=panel(ch,side,false,j.beat);
            const size_t begin=r.data.size();
            wing(fore);
            const size_t divide=r.data.size();
            wing(hind);
            auto joint=[&](float u){return (fore.point(u,-.38f)+hind.point(u,.47f))*.5f;};
            limb(begin,2+(side>0),joint(0),joint(.462f),joint(.87f),.093f,.09f);
            if(dead)regions[used-1].split=divide;
            const auto leg=mothLeg(j,side);
            const size_t base=r.data.size();
            bone(leg.start,leg.bend,.583f);
            bone(leg.bend,leg.end,.428f);
            s.section(leg.bend-Y*.029f,leg.bend+Y*.028f,.046f,.048f,1,brass,detail?5:4,3);
            for(int i=-1;i<=1;++i) {
                V3 mid=leg.end+V3{.061f*i,-.018f,.115f-.04f*j.flight};
                V3 toe=mid+V3{.07f*i,-.041f-.144f*j.flight,.104f};
                s.section(leg.end,mid,.018f,.013f,1,brass,3);
                s.section(mid,toe,.014f,.002f,1,vellum,3);
            }
            limb(base,side>0,leg.start,leg.bend,leg.end,.049f,.058f);
            for(bool low:{false,true}) {
                const auto arm=mothArm(j,side,low);
                size_t start=r.data.size();
                bone(arm.start,arm.bend,low?.68f:.59f,true);
                bone(arm.bend,arm.end,low?.716f:.587f);
                V3 d=Sculpt::unit(arm.end-arm.bend);
                s.section(arm.bend,arm.bend+d*.081f,.049f,.043f,1,brass,detail?5:4);
                if(low) {
                    V3 thorn=arm.bend-d*.129f+ch.x*(.071f*side);
                    s.section(arm.bend,thorn,.03f,.001f,1,vellum,4);
                }
                mothHand(arm,side,low,j.lunge);
                if(low)limb(start,4+(side>0),arm.start,arm.bend,arm.end,.085f,.074f);
            }
            mothFeeler(j,side);
        }
        mothLamp(j);
        brace(j.hood.c,j.light,.123f);
    }
