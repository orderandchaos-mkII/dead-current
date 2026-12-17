// Included in Study. The kiln, skull and fists are Blender shells. Between
// them, tapered anatomical sections follow the same joints as a server ray.
// The section frame keeps the tendon ridges on the outside of a bent arm.
    struct Cut { float u,width,depth,swell=0; };
    struct Shank {
        V3 a,span,axis,outer,front;
        Shank(V3 p,V3 q):a(p),span(q-p),axis(unit(span)),
            outer(unit(X-axis*axis.x)),front(V3::cross(axis,outer)) {}
        V3 at(float u,float x=0,float z=0)const {return a+span*u+outer*x+front*z;}
    };
    void meat(const Shank &f,std::initializer_list<Cut> cuts,Color col,bool hide=false) {
        size_t start=r.data.size();
        // Narrow tendons and split hooves have a distinct crease even at
        // four faces. Reserve the rounder section for the big forearms.
        const int sides=hide?(detail?6:4):(detail?8:5);
        const float cs=std::cos(2*pi/sides),sn=std::sin(2*pi/sides);
        const auto first=*cuts.begin(),last=*(cuts.end()-1);
        float x=1,z=0;
        for(int i=0;i<sides;i++) {
            float nx=x*cs-z*sn,nz=x*sn+z*cs;
            V3 prev{},edge{};
            const float groove=detail && (i==2 || i==6)?.91f:1;
            const float next=detail && (i==1 || i==5)?.91f:1;
            for(const auto &c:cuts) {
                V3 p=f.at(c.u,c.width*x*groove,c.depth*z*groove+c.swell);
                V3 q=f.at(c.u,c.width*nx*next,c.depth*nz*next+c.swell);
                if(c.u==first.u)s.face(q,p,f.at(c.u,0,c.swell),f.axis*-1,col*.65f,hide?0:14);
                else {
                    V3 n=unit(V3::cross(edge-prev,p-prev));
                    float shade=(.85f+.11f*n.y)*(groove<1?.604f:next<1?1.11f:1.f);
                    s.strip(prev,edge,q,p,n,col*shade,hide?0:14);
                }
                if(c.u==last.u)s.face(p,q,f.at(c.u,0,c.swell),f.axis,col*.686f,hide?0:14);
                prev=p;edge=q;
            }
            x=nx;z=nz;
        }
        if(detail)for(size_t k=start;k<r.data.size();k++) {
            auto &v=r.data[k];
            V3 p=v.p-f.a;
            v.paint={dot(p,f.outer),dot(p,f.axis),dot(p,f.front)};
            v.material=hide?67:68;
        }
    }
    // A broad verdigris cuff with dark rolled edges. Don't orient its
    // retaining plates to the camera, they belong to the moving bone.
    void oxBand(const Shank &f,float side,float u,float width,float rad) {
        constexpr Color patinated{.466f,.551f,.369f};
        int n=detail?8:6;
        const float l=u-width*.5f,h=u+width*.5f;
        // Share the forearm frame, including on a near-vertical reach.
        // The verdigris strip sits over the rolled blackened lip.
        V3 prev=f.outer;
        for(int i=1;i<=n;i++) {
            V3 edge=f.outer*std::cos(2*pi*i/n)+f.front*std::sin(2*pi*i/n);
            V3 normal=unit(prev+edge);
            auto panel=[&](float a,float b,float w,float lower,Color c) {
                auto first=r.data.size();
                s.strip(f.at(a)+prev*w,f.at(a)+edge*w,f.at(b)+edge*lower,f.at(b)+prev*lower,normal,c);
                if(detail)for(size_t k=first;k<r.data.size();k++) {
                    auto &v=r.data[k];
                    V3 p=v.p-f.a;
                    v.paint={dot(p,f.outer),dot(p,f.axis),dot(p,f.front)};
                    v.material=67;
                }
            };
            if(detail)panel(l-.032f,l,rad-.031f,rad+.023f,oil);
            panel(l,h,rad+.023f,rad+.009f,patinated*(i%3?.94f:1.129f));
            if(detail)panel(h,h+.032f,rad+.009f,rad-.047f,oil);
            prev=edge;
        }
        if(!detail)return;
        for(float a:{-.39f,.777f}) {
            V3 face=unit(f.outer*(side*std::cos(a))+f.front*std::sin(a));
            V3 p=f.at(u)+face*(rad+.016f),w=unit(V3::cross(f.axis,face))*.047f;
            V3 top=p-f.span*(width*.68f)+face*.024f,low=p+f.span*(width*.68f)+face*.006f;
            s.strip(top-w,top+w,low+w,low-w,face,oil*.55f+rust*.46f);
            V3 pin=p+face*.031f;
            s.strip(pin-w*.694f,pin+f.axis*.029f,pin+w*.694f,pin-f.axis*.029f,face,brass*.71f);
        }
    }
    void oxFore(const KilnJoints &j,float side) {
        auto [a,b,c,hand]=kilnArm(j,side);
        const auto &body=j.body;
        size_t start=r.data.size();
        const Shank upper(a,b),lower(b,c);
        const float flex=smooth(.72f-dot(upper.axis,lower.axis));
        // Fan of pectoral fibres. The humeral end slides with the
        // reach, the inner end stays buried in the furnace surround.
        V3 root=body.at(.282f*side,.388f,.679f);
        vessel<4>(s,root,body.at(.536f*side,.505f,.722f),a+V3{0,.061f,.208f},
               upper.at(.59f,0,.076f),.182f,.166f,crimson*.793f,detail?4:2,.251f);
        meat(upper,{{-.32f,.127f,.177f},{-.11f,.254f,.291f},{.19f,.312f,.319f,.028f},
                    {.427f,.302f,.31f+.041f*flex,.037f},{.75f,.256f,.248f},{1.064f,.227f,.229f}},
             crimson*.83f);
        meat(lower,{{-.155f,.157f,.184f},{.06f,.285f,.282f,-.013f},
                    {.282f,.277f,.268f+.033f*flex},{.561f,.226f,.234f},
                    {.789f,.191f,.197f},{1.124f,.17f,.144f}},crimson*.75f);
        // Sliding shoulder cap and exposed radial tendons. No full
        // circular sleeve of bone to hide the gap at the elbow.
        V3 blade=body.at(.399f*side,.664f,.388f);
        V3 crest=a+V3{.145f*side,.255f,-.046f};
        V3 tip=upper.at(.612f,.263f*side,.082f);
        vessel<4>(s,blade,blade+V3{.26f*side,.018f,0},crest+V3{.191f*side,.019f,0},tip,
               .139f,.034f,vellum*.92f,detail?4:2,.41f);
        if(detail) {
            for(float i:{-1.f,1.f}) {
                V3 p=body.at(.221f*side,.377f+.051f*i,.816f);
                vessel<3>(s,p,p+body.x*(.325f*side)+body.y*(.081f*i),
                       upper.at(.017f,.132f*i,.341f),upper.at(.716f,.107f*i,.189f),
                       .038f,.023f,crimson*(i>0?1.26f:.493f),7,.75f);
                V3 root=lower.at(.016f,.084f*i,.194f);
                vessel<3>(s,root,lower.at(.236f,.128f*i,.302f),lower.at(.444f,.088f*i,.264f),
                       lower.at(.632f,.087f*i,.163f),.046f,.016f,
                       i>0?crimson*1.053f:crimson*.41f,3,.48f);
                vessel<3>(s,blade,crest,upper.at(.147f,.323f*side,.148f*i),
                       upper.at(.393f+.117f*i,.29f*side,.108f*i),.115f,.012f,
                       i>0?vellum:ochre*.86f,3,.41f);
            }
        }
        oxBand(upper,side,.59f,.221f,.326f);
        oxBand(lower,side,.648f,.166f,.229f);
        size_t fist=r.data.size();
        part(Anatomy::Knuckle,hand,{.325f,.411f,.303f},crimson*.65f);
        // Uncurl from the little knuckle as contact breaks, then
        // spread the pads under load. The wrist insertion stays fixed.
        float free=smooth(hand.c.y/.259f);
        float load=kiln.impact+.456f*kiln.brace;
        for(size_t i=fist;i<r.data.size();i++) {
            auto &v=r.data[i];
            if(detail)v.material=67;
            float pad=smooth((.84f-v.paint.y)*1.77f);
            float toe=pad*smooth(v.paint.z*1.43f);
            float flex=free*toe*(.801f+.233f*side*v.paint.x);
            v.p=v.p+hand.z*(.107f*flex+.024f*load*toe)
                   +hand.x*(v.paint.x*pad*(load*.047f+free*.023f))
                   -hand.y*(.064f*flex+.083f*load*toe*v.paint.y);
        }
        // Opposable inner digit, tucked under the first row of knuckles.
        V3 thumb=hand.at(-.139f*side,.289f,.01f);
        vessel<4>(s,thumb,hand.at(-.267f*side,.276f,.084f),
               hand.at(-.291f*side,.11f,.193f),hand.at(-.18f*side,.081f,.169f),
               .084f,.058f,vellum*.61f,detail?4:2,.19f);
        // The last mass belongs in the palm. Centring it on the
        // wrist lets the fingers continue through the grate in a fall.
        limb(start,2+(side>0),a,b,hand.at(0,.164f,.075f),.319f,.291f);
    }
    void oxHind(const KilnJoints &j,float side) {
        auto [hip,knee,hock,ankle,hoof]=kilnLeg(j,side);
        size_t start=r.data.size();
        Shank thigh(hip,knee),shin(knee,hock),cannon(hock,ankle);
        meat(thigh,{{-.497f,.163f,.144f},{-.156f,.259f,.263f},
                    {.232f,.277f,.318f,-.03f},{.613f,.231f,.247f},{1.139f,.131f,.158f}},
             crimson*.689f);
        meat(shin,{{-.142f,.137f,.114f},{.196f,.179f,.174f},
                   {.773f,.102f,.101f},{1.136f,.081f,.075f}},crimson*.73f);
        meat(cannon,{{-.193f,.068f,.076f},{.256f,.093f,.1f},
                     {.719f,.065f,.064f},{1.164f,.103f,.118f}},crimson*.64f);
        V3 seat=j.pelvis.at(.321f*side,.046f,-.252f);
        vessel<4>(s,seat,thigh.at(.281f,side*.252f,-.229f),shin.at(.636f,side*.11f,-.163f),
               cannon.at(.613f,.052f*side,-.055f),.104f,.024f,crimson*.991f,detail?4:2,.163f);
        if(detail) {
            vessel<4>(s,j.pelvis.at(.24f*side,.329f,-.219f),
                   j.pelvis.at(.542f*side,.293f,-.271f),thigh.at(-.084f,.323f*side,.071f),
                   thigh.at(.491f,.243f*side,.118f),.118f,.027f,vellum*.79f,3);
            vessel<3>(s,cannon.at(.024f,.063f*side,.026f),cannon.at(.374f,.088f*side,.054f),
                   cannon.at(.944f,.081f*side,.046f),ankle,.04f,.014f,ochre*.71f,3);
        }
        s.section(cannon.at(.74f),cannon.at(1.061f),.088f,.146f,1.05f,vellum*.69f,detail?6:4,1);
        for(float k:{-1.f,1.f}) {
            V3 tip=hoof.at(.065f*k,.004f,.018f);
            V3 base=hoof.at(.065f*k,.168f,.018f);
            meat(Shank(base,tip),{{0,.056f,.105f,-.045f},{.591f,.062f,.137f,-.007f},{1,.061f,.156f,.027f}},
                 oil+vellum*.134f,true);
        }
        limb(start,side>0,hip,knee,hock,.203f,.185f);
    }
    void oxFirebox(const KilnJoints &j) {
        const auto &b=j.body;
        const V3 core=j.core();
        const float pressure=dead?0:kiln.pressure;
        float pump=.014f*breath+.042f*pressure;
        const int n=detail?16:10;
        const float power=.717f+.069f*breath+.231f*pressure+.3f*kiln.kick;
        const Color heat=Color{1,.235f,.052f}*power;
        const float fuel=dead?0:1-kiln.cool;
        auto point=[&](float x,float y,float z) {return core+b.x*x+b.y*y+b.z*z;};
        auto ember=[&](V3 p,V3 q,V3 v,V3 normal,Color col) {
            auto pigment=dead?crimson*.253f:col*fuel+(oil*.54f+steel*.214f)*(1-fuel);
            const size_t start=r.data.size();
            s.face(p,q,v,normal,pigment,dead?0:70);
            if(!dead)for(size_t i=start;i<start+3;i++) {
                auto &vert=r.data[i];
                V3 d=vert.p-core;
                vert.paint={dot(d,b.x),dot(d,b.y),fuel};
            }
        };
        // The firebox is a shallow dome bedded in a scorched socket.
        // A ragged lip and a few exposed teeth break up the bore.
        for(int i=0;i<n;i++) {
            float a=i*2*pi/n,d=(i+1)*2*pi/n;
            auto ring=[&](float angle,float w,float z) {
                w*=1+.038f*std::cos(angle*7)+.023f*std::sin(angle*3);
                return point(.534f*w*std::cos(angle),.481f*w*std::sin(angle),z);
            };
            V3 normal=unit(b.x*std::cos(a)+b.y*std::sin(a));
            V3 p=ring(a,1,.017f),q=ring(d,1,.017f);
            V3 e=ring(a,.903f,.075f),f=ring(d,.903f,.075f);
            s.strip(ring(a,1.168f,-.401f),ring(d,1.168f,-.401f),q,p,normal,crimson*(i%3?.613f:.387f),14);
            s.strip(p,q,f,e,unit(normal+b.z),i%3?oil:rust*.624f);
            ember(point(0,0,.143f+pump),e,f,b.z,heat*(i%3==0?.96f:.83f));
            if(detail) {
                V3 m=ring((a+d)*.5f,.859f-.084f*std::sin(i*3.73f),.143f);
                V3 fold=ring(a,.982f,.115f);
                s.face(e,m,f,unit(b.z-normal),oil);
                s.face(p,q,m,unit(b.z+normal),crimson*.36f);
                s.face(fold,p,m,unit(b.z-normal),rust*.65f);
            }
        }
        // Irregular clinker, hottest in the cracks and under its skin.
        // The mass heaves a little with every pump of the thorax.
        const int lumps=detail?25:10;
        for(int i=0;i<lumps;i++) {
            float a=2.397f*i+.049f*std::sin(441.f*i);
            float f=std::sqrt((i+.284f)/lumps);
            float x=.423f*std::cos(a)*f,y=.387f*std::sin(a)*f;
            float z=.139f+pump-.087f*f*f;
            float w=(detail?.131f:.172f)*(.842f+.229f*std::sin(i*13.41f));
            float flicker=wave(t*6.211f+2.175f*i+.487f*std::sin(t*3.8f+i));
            Color coal=i%7==2||i%7==0?Color{1,.038f,.329f}:i%3?Color{.816f,.086f,.023f}:gold;
            Color pigment=coal*(power+.186f*flicker);
            const int corners=detail?5:4;
            auto edge=[&](int k) {
                if(k==corners)k=0;
                float theta=2*pi*k/corners+.347f*std::sin(i*4.03f);
                float q=w*(1+.179f*std::cos(k*3.473f+i));
                return point(x+q*std::cos(theta),y+q*.775f*std::sin(theta),
                             z+.014f*std::sin(k*2.85f+i));
            };
            V3 cap=point(x+.036f*std::cos(i*4.11f),y+.02f*std::sin(i*2.476f),
                         z+.048f+.044f*std::sin(12.49f*i)+.024f*flicker);
            V3 prev=edge(0);
            for(int k=1;k<=corners;k++) {
                V3 next=edge(k);
                V3 normal=unit(V3::cross(prev-cap,next-cap));
                float shade=.613f+.311f*normal.y-.152f*normal.x;
                ember(cap,prev,next,normal,pigment*shade);
                prev=next;
            }
        }
        // Five bowed ribs sweep apart to bare the weak point. The odd
        // centre one goes to the animal's left, staggered behind the others.
        for(int i=-2;i<=2;i++) {
            float spread=kiln.open,side=i<0?-1.f:1.f;
            float lane=.187f*i;
            float h=.477f-.039f*i*i;
            const int steps=detail?6:4;
            V3 prev{},prevEdge{},prevLip{};
            for(int k=0;k<=steps;k++) {
                float u=float(k)/steps,a=u*pi;
                float bow=std::sin(a);
                float x=lane+.168f*(.5f-u)+.069f*(i*.47f-.406f)*bow+.019f*std::sin(2*a);
                float y=h*std::cos(a)-.018f*bow;
                float z=.027f+bow*(.274f+pump-.034f*i*i);
                x+=spread*(side*(.48f-.11f*std::abs(i)+.18f*bow)-x*.33f)*smooth(u*3.27f);
                y+=spread*u*(.462f+.052f*i);
                z+=spread*u*(.248f-.118f*i);
                V3 p=point(x,y,z);
                V3 width=b.x*(.052f-.02f*u+.01f*bow+.005f*std::sin(13*u+9*i));
                V3 dir=unit(b.z*bow+b.y*std::cos(a));
                V3 crown=p+dir*.047f;
                if(k) {
                    V3 out=unit(dir+b.x*(.153f*i));
                    s.strip(prev-prevEdge,prevLip,crown,p-width,unit(out-b.x),rust*.63f+oil*.47f);
                    s.strip(prevLip,prev+prevEdge,p+width,crown,unit(out+b.x),oil*.666f+brass*(k%3?.236f:.169f));
                    s.strip(prev+prevEdge,prev-prevEdge,p-width,p+width,out*-1,oil*.727f);
                } else s.face(p-width,p+width,crown,dir,oil);
                if(k==steps)s.face(p+width,p-width,crown,dir,oil);
                prev=p;prevEdge=width;prevLip=crown;
            }
        }
    }
    void oxHarness(const Axes &b) {
        // The narrow band sits on the ridge above the head. A pair of
        // square catches secures the two sides of the split carapace.
        for(float side:{-1.f,1.f}) {
            V3 prev{},back{},under{};
            for(int i=0;i<=6;i++) {
                float u=i/6.f;
                float x=.854f*u;
                float y=1.083f-.698f*u*(.511f+.489f*u);
                float z=.754f-.199f*u*u;
                V3 p=b.at(side*x,y,z),q=p-b.z*.138f;
                V3 n=unit(b.y+b.x*(side*1.17f*u));
                V3 low=p-n*.105f;
                if(i) {
                    auto start=r.data.size();
                    s.strip(prev,back,q,p,n,patina+brass*.294f);
                    s.strip(prev,p,low,under,unit(n+b.z),patina+brass*.133f);
                    if(!detail) {prev=p;back=q;under=low;continue;}
                    for(size_t k=start;k<r.data.size();k++) {
                        auto &v=r.data[k];
                        v.material=67;
                        v.paint=v.p-b.c;
                    }
                    if(i==2 || i==5) {
                        V3 mid=p*.56f+prev*.44f+b.z*.012f;
                        V3 wide=unit(p-prev)*.047f;
                        V3 top=mid+n*.034f,foot=mid-n*.153f;
                        s.strip(top-wide,top+wide,foot+wide,foot-wide,b.z,oil+rust*.32f);
                        s.strip(top-wide,top+wide,top+wide-b.z*.193f,top-wide-b.z*.193f,n,oil+rust*.516f);
                        V3 pin=mid-n*.038f+b.z*.011f;
                        s.strip(pin-wide*.49f,pin+n*.031f,pin+wide*.49f,pin-n*.031f,b.z,brass*.78f);
                    }
                }
                prev=p;back=q;under=low;
            }
        }
    }
    void oxTag(const KilnJoints &j) {
        const auto &b=j.body;
        const V3 pin=j.flue(1)+b.x*.119f-b.y*.042f;
        const float tilt=walk*std::sin(phase*2*pi-.814f);
        float swing=-.111f+.163f*breath-.284f*tilt-.646f*kiln.drive+.726f*kiln.impact+
                    .252f*std::sin(t*9.36f)*kiln.brake;
        V3 p=pin,across=b.x;
        for(int i=0;i<7;i++) {
            float u=i/6.f;
            V3 dir=unit(V3{.263f+.151f*tilt+.631f*(1-u)+.171f*std::sin(t*2.9f-u),i?-1.f:.143f,
                           swing+.181f*std::sin(t*3.34f-1.2f*u)});
            V3 q=p+dir*.067f;
            if(drape.pull)q=drape.hang(p,q,b.x);
            across=unit(V3::cross(dir,Z));
            if(detail) {
                V3 width=(i%2?unit(V3::cross(dir,across)):across)*.022f;
                V3 mid=(p+q)*.5f;
                for(float side:{-1.f,1.f}) {
                    V3 v=width*side;
                    Color c=side>0?oil:oil+brass*.224f;
                    V3 n=unit(V3::cross(dir,width));
                    V3 inside=mid+v*.399f;
                    s.face(p,mid+v,inside,n,c);
                    s.face(inside,mid+v,q,n,c);
                }
            } else r.beam(p,q,.012f,oil);
            p=q;
        }
        V3 end=p+unit({.142f+.21f*tilt,-1,swing+.054f*breath})*.217f;
        end=drape.hang(p,end,b.x);
        V3 w=unit(V3::cross(Z,end-p))*.053f;
        V3 n=unit(V3::cross(end-p,w));
        s.strip(p-w,p+w,end+w,end-w,n,dead?rust:Color{.846f,.065f,.301f},dead?0:1);
        if(detail) {
            V3 eye=p+(end-p)*.121f+n*.004f;
            disk(s,eye,w*.252f,(end-p)*.063f,n,oil,6);
            r.beam(end-w,end-w*.461f,.011f,oil);
            r.beam(p+w,p+w+(end-p)*.7f,.005f,oil);
        }
    }
    void ox() {
        const auto j=kilnJoints();
        const auto &b=j.body,&h=j.head;
        if(dead)rig.carrier=b.c;
        size_t bind=r.data.size();
        part(Anatomy::Kiln,b,{1,1,1},crimson*.628f);
        // Dual attachment through the lumbar region. Rigid upper plates
        // ride with the chest, the haunches lag behind the shoulders.
        for(size_t i=bind;i<r.data.size();i++) {
            auto &v=r.data[i];
            if(detail && v.material==0)v.material=67;
            // The exposed flank swells under the overlapping scales.
            float flank=smooth((.39f-v.paint.y)*2.37f)*smooth((.802f-std::abs(v.paint.z))*2.7f);
            v.p=v.p+(b.x*v.paint.x+b.y*(v.paint.y-.16f))*(flank*(.041f*breath+.067f*kiln.pressure));
            const float weight=smooth((-.243f-v.paint.z)*1.821f);
            if(!weight)continue;
            auto q=v.paint-j.back;
            v.p=v.p*(1-weight)+j.pelvis.at(q.x,q.y,q.z)*weight;
            auto n=j.pelvis.x*dot(b.x,v.n)+j.pelvis.y*dot(b.y,v.n)+j.pelvis.z*dot(b.z,v.n);
            v.n=unit(v.n*(1-weight)+n*weight);
        }
        // A small crest of exposed vertebrae down the narrowing sacrum.
        const auto &hip=j.pelvis;
        for(float sign:{-1.f,1.f}) {
            V3 rear=hip.at(.119f*sign,.144f,-.409f);
            vessel<4>(s,b.at(.521f*sign,.019f,-.174f),b.at(.492f*sign,.061f,-.574f),
                   hip.at(.506f*sign,.244f,-.21f),rear,.117f,.072f,crimson*.816f,detail?4:2);
            if(detail) {
                vessel<4>(s,b.at(.179f*sign,.484f,-.401f),hip.at(.362f*sign,.584f,-.031f),
                       hip.at(.17f*sign,.289f,-.452f),rear,.067f,.037f,vellum*.66f,4);
                for(int k=0;k<3;k++) {
                    float a=.514f*k;
                    V3 p=hip.at(sign*(.298f+.061f*std::sin(a)),.181f-.095f*k,-.311f);
                    vessel<3>(s,p,p-hip.z*.117f,hip.at(.116f*sign,.066f-.103f*k,-.506f),
                           hip.at(.074f*sign,-.083f-.101f*k,-.34f),.041f,.022f,
                           crimson*(k%2?.49f:1.04f),3);
                }
            }
        }
        oxFirebox(j);
        for(float side:{-1.f,1.f}) {
            oxHind(j,side);
            oxFore(j,side);
            // Nuchal ligament and paired masseters keep the skull
            // socketed even when the animal whips its head up to vent.
            V3 neck=b.at(.347f*side,.469f,.525f);
            V3 cheek=h.at(.103f*side,.026f,-.058f);
            vessel<4>(s,neck,b.at(.276f*side,.653f,.866f),h.at(.115f*side,.067f,-.273f),
                   cheek,.236f,.161f,crimson*.841f,detail?5:3,.104f);
            if(detail)for(int i:{0,3}) {
                V3 root=b.at(side*(.411f+.039f*i),.583f-.131f*i,.665f);
                V3 middle=b.at(side*(.317f+.064f*i),.565f-.156f*i,1.041f);
                V3 anchor=h.at(side*(.064f+.046f*i),.177f-.103f*i,-.051f);
                vessel<3>(s,root,middle,anchor-b.z*.168f+b.x*(side*.086f),anchor,
                       .077f,.029f,i%2?crimson*.48f:crimson*1.14f,3);
            }
        }
        bind=r.data.size();
        part(Anatomy::Ox,h,{.286f,.298f,.271f});
        if(detail)for(size_t i=bind;i<r.data.size();i++)r.data[i].material=67;
        // Fire under the damaged horn sheath. No pupils in the sockets.
        if(!dead)for(size_t i=bind;i<r.data.size();i++) {
            auto &v=r.data[i];
            float x=std::abs(v.paint.x);
            if(x<1.31f || v.paint.y>-.048f)continue;
            float charred=(1-kiln.cool)*smooth((.033f-v.paint.y)*1.69f);
            v.c=v.c*(1-charred)+Color{.917f,.216f,.061f}*(charred*(.81f+.276f*kiln.pressure));
        }
        if(detail)for(int i=-1;i<=1;i++) {
            V3 top=j.flue(i);
            if(!dead && !cooled)disk(s,top-b.y*.039f,b.x*.079f,b.z*.079f,b.y,
                           Color{1,.174f,.04f}*(.187f+.454f*kiln.pressure+.052f*breath),7,1);
        }
        oxHarness(b);
        oxTag(j);
        brace(h.c,j.flue(0)-b.y*.231f,.304f);
    }
