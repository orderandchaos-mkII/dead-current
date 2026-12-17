// Included in EncounterFx. The smoke and pressure front use separate
// existing passes. Both sample the joints on the current raid tick.
    static constexpr Color fire{1,.202f,.045f}, steam{.668f,.819f,.816f};
    void kilnLamp(const Actor &a,V3 &pos,float &intensity,int &hue)const {
        VisitorPose pose(profile(Visitor::Kiln).folio,seconds());
        pose.sample(a);
        auto joints=pose.kilnJoints();
        pos=mounted(a,pose,joints.core()+joints.body.z*.314f);
        const auto &m=pose.kiln;
        hue=3;
        // Reflected fire on the wet floor swells with each breath.
        // Use the same thermal envelope as the coals when relighting.
        float flicker=.017f*std::sin(18.66f*pose.t)+.011f*std::sin(29.32f*pose.t);
        float embers=.274f+.052f*pose.breath+flicker;
        intensity=(1-m.cool)*(embers+.271f*m.pressure+.169f*m.open+.284f*m.kick);
        if(intensity>0 && !visitorPath(a.pos,flat(pos),g.bits))intensity=0;
    }
    void kilnSmoke() {
        const float t=seconds();
        const V3 rightEye=acrossView(),upEye=upView();
        for(int index=firstVisitor;index<firstScav;index++) {
            const auto &a=g.a[index];
            if(a.hp<=0 || a.visitor()!=Visitor::Kiln || dist(a.pos,eye)>34)continue;
            const bool near=fine(a.pos);
            const V3 forward=at(front(a.yaw),0),side=at(right(a.yaw),0);
            VisitorPose pose(profile(Visitor::Kiln).folio,t);
            pose.sample(a);
            auto j=pose.kilnJoints();
            auto &m=pose.kiln;
            float vent=pose.cooled?m.cool:0,pressure=m.pressure;
            float trail=std::min(a.speed*.334f,2.264f)+.316f*m.brake;
            float cutoff=elevation(a.pos,g.bits)+mothCeiling(a.pos,g.bits);
            // Individual breaths at the three bores, pulled backwards
            // by forward speed. Each puff expands as it loses density.
            int count=near?7:3;
            for(int pipe=-1;pipe<=1;pipe++) {
                V3 top=mounted(a,pose,j.flue(pipe));
                float cough=.57f+.43f*std::sin(t*5.7f+pipe*2.34f);
                float billow=.384f+.33f*cough+.607f*pressure+.353f*vent;
                for(int i=0;i<count;i++) {
                    float h=cycle(t*1.147f+pipe*.331f+float(i)/count);
                    float size=.116f+h*(.129f+.13f*pressure+.29f*vent+.089f*cough);
                    float drift=.103f*std::sin(8*h+pipe*4.38f-t*3.05f);
                    V3 p=top+up*(.033f+billow*h)-forward*(trail*h)
                        +V3{.238f,0,-.156f}*(h*h)+side*(h*drift);
                    float fade=rise((cutoff-p.y)/size);
                    if(fade<.02f)continue;
                    float strength=(.386f+.222f*pressure+.318f*vent)*fade*(1-h*h);
                    Color ink=Color{.046f,.028f,.067f}*(1-vent)+steam*vent;
                    sprite(p,rightEye*size,upEye*(size*1.293f),ink,strength,69,
                           {pipe*12.517f+h*1.79f,-t*1.71f,0});
                }
            }
            // Quenched coals hiss outward and rise against the ribs.
            // Never draw a damaging cone or a blue blast in water.
            V3 centre=mounted(a,pose,j.core());
            if(vent>0)for(float sign:{-1.f,1.f})for(int i=0;i<(near?8:4);i++) {
                float u=cycle(t*1.137f+i*.379f+.11f*sign);
                float width=.14f+.41f*u,off=.331f+u*(.476f+.253f*m.brake);
                V3 p=centre+forward*(.279f+.408f*u)+side*(sign*off)+up*(u*u*1.016f-.043f);
                sprite(p,rightEye*width,upEye*(width*1.25f),steam,vent*.482f*(1-u*u),69,
                       {4.128f*sign+u*.6f,-t*3.8f,0});
            }
            // Ground shock rolls out from under the forehands. The air
            // and steam disperse without obscuring the next wind-up.
            if(m.hitAge>=0 && m.hitAge<.462f) {
                float life=m.hitAge/.462f;
                float shock=rise(life*1.49f);
                for(int i=0;i<(near?20:9);i++) {
                    float off=hash(216+i);
                    Vec dir=front(2.4f*i+.31f);
                    Vec place=a.pos+dir*(.833f+shock*(.728f+off*1.466f));
                    if(!visitorPath(a.pos,place,g.bits))continue;
                    float size=.196f+.458f*life;
                    V3 c=floor(place,.056f+.343f*life*off);
                    sprite(c,rightEye*size,upEye*(size*.749f),pose.cooled?steam:Color{.291f,.171f,.148f},
                           .501f*(1-life),69,{i*5.13f,2*life,0});
                }
            }
        }
    }
    void furnace(const Actor &a) {
        const float t=seconds();
        VisitorPose pose(profile(Visitor::Kiln).folio,t);
        pose.sample(a);
        auto j=pose.kilnJoints();
        const auto &m=pose.kiln;
        V3 core=mounted(a,pose,j.core()+j.body.z*.213f);
        const V3 forward=at(front(a.yaw),0),side=at(right(a.yaw),0);
        const bool near=fine(a.pos);
        const float gain=view.lightning?1:.52f;
        const float fuel=1-m.cool;
        // Crackling spits of clinker fall off the grate. A gentle glow
        // follows the hot breast, not the centre of the collision shape.
        if(fuel>0) {
            light(core,.682f+.17f*m.open,fire*(gain*fuel*(.112f+.044f*pose.breath+.187f*m.pressure)));
            if(near || m.pressure>0)for(int i=0;i<(near?14:5);i++) {
                float u=cycle(1.319f*t+hash(12+i));
                float x=hash(i+81)-.5f;
                V3 p=core+side*(x*(.658f+.624f*u))+forward*(.092f+.298f*u)
                      -up*(.244f+u*u*.759f-.169f*x*x);
                float ground=elevation(flat(p),g.bits)+.035f;
                if(p.y<ground)continue;
                cinder(p,up*(.021f+.063f*u),.012f,i%4?fire:pearl,(1-u)*fuel*(.47f+.453f*m.pressure));
            }
        }
        // Eject burning scale from the three flues on compression.
        if(m.pressure>.01f)for(int k=-1;k<=1;k++) {
            V3 lip=mounted(a,pose,j.flue(k));
            float pulse=.57f+.41f*std::sin(13*t-2.74f*k);
            float blast=m.pressure*pulse;
            sprite(lip+up*.106f,acrossView()*.142f,upView()*.357f,fire,gain*blast*.791f,63,{.4f*k,-6*t,0});
            for(int i=0;i<(near?8:3);i++) {
                float u=cycle(t*1.914f+i*.763f+.284f*k);
                float jitter=hash(237*i+31*k)-.5f;
                V3 v=up*(.491f+.442f*hash(i+164))+side*(jitter*.783f)-forward*(.239f+.137f*a.speed);
                V3 p=lip+v*u-up*(.443f*u*u);
                cinder(p,(v-up*(.886f*u))*.055f,.015f,i%3?fire:pearl,m.pressure*(1-u));
            }
        }
        if(m.hitAge>=0 && m.hitAge<.353f) {
            const float u=m.hitAge/.353f;
            const float force=(1-u)*(1-u);
            const Color hue=pose.cooled?steam:gold*.618f+fire*.28f;
            crest(a.pos,threat::kilnImpact*(.48f+.52f*rise(u*1.727f)),hue,.431f*force,.127f*force);
            for(int i=0;i<(near?37:14);i++) {
                float theta=i*2.398f;
                Vec dir=front(theta);
                const float f=hash(i+293);
                float reach=.762f+u*(.449f+1.694f*f);
                Vec p=a.pos+dir*reach;
                if(!visitorPath(a.pos,p,g.bits))continue;
                V3 c=floor(p,.044f+u*(1-u)*(1.28f+.84f*f));
                cinder(c,at(dir,.513f-u)*.107f,.026f,hue,force*.791f);
            }
        }
        if(a.action()!=Gesture::Land || pose.cooled)return;
        // The pressure front reaches the full, host-tested sector on
        // ventAt. Fading sparks trail the front, never a second hit.
        const float age=m.clock*profile(Visitor::Kiln).recovery-threat::ventAt;
        if(age<=-8 || age>=25)return;
        const float arc=std::acos(threat::ventCos);
        const float wave=rise((age+8)/8);
        const float burst=wave*(1-rise((age-1)/19));
        const float reach=1.337f+(threat::ventReach-1.337f)*wave;
        crest(a.pos,reach,fire,burst*.703f,.194f*burst,a.yaw,arc);
        const int jets=near?17:9;
        for(int i=0;i<jets;i++) {
            float offset=2*i/float(jets-1)-1;
            Vec d=front(a.yaw+arc*offset);
            Vec p=a.pos+d*(1.279f+(reach-1.279f)*(.694f+.296f*hash(i*13+5)));
            if(!visitorPath(a.pos,p,g.bits))continue;
            float u=cycle(t*4.91f+i*.831f);
            V3 end=floor(p,.164f+.516f*hash(i*17));
            V3 source=core+side*(offset*.317f)+up*(.197f*std::sin(i*2.57f));
            V3 plume=source+(end-source)*(.252f+.692f*u)+up*(u*(1-u)*.937f);
            float size=.345f+.527f*u;
            float intensity=burst*gain;
            if(near) {
                V3 middle=source+(end-source)*(.34f+.178f*hash(i+21))+up*.097f;
                float swirl=.13f+.271f*hash(381+i);
                slash(source,middle,.073f,.226f,fire,.233f*intensity,t*2+i,1.457f);
                slash(middle,end,.199f,.378f,fire,.177f*intensity,t*2+i+.43f,1.741f);
                V3 tail=source+(end-source)*(.511f+.3f*hash(i+52));
                sprite(tail,acrossView()*.488f,upView()*(.389f+swirl),gold,
                       .356f*intensity,63,{i*4.174f,-t*6.75f,0});
            }
            sprite(plume,acrossView()*size,upView()*size,fire,
                   .798f*intensity,63,{i*2.17f,-t*7.2f,0});
            cinder(end,up*(.086f+.33f*u)+at(d,.04f)*.14f,.026f,pearl,.836f*intensity);
            if(near) {
                float s=cycle(3.76f*t+hash(i+11));
                V3 p=source+(end-source)*s+up*(s*(1-s)*2.993f);
                cinder(p,(end-source)*.041f,.021f,i%2?gold:pink,burst);
            }
        }
    }
