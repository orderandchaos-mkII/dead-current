// Included inside armour.cpp. Collision and aiming share the same animated
// landmarks as the visible models. Local +X is left. Only the current ray
// segment is considered, including its ballistic drop and historical tick.
struct VisitorContact {
    using Axes=VisitorPose::Axes;
    using Z=Zone;
    const Actor &actor;
    Vec left,ahead;
    VisitorPose pose;
    Z aim=Z::Auto,hit=Z::Auto;
    V3 from{},to{},mark{};
    float nearest=1;
    bool chosen=false;

    VisitorContact(const Actor &a,int frame):actor(a),left(right(a.yaw)*-1),ahead(front(a.yaw)),
        pose(profile(a.visitor()).folio,frame*tick) {
        pose.sample(a);
    }
    V3 local(Vec p,float y)const {
        p=p-actor.pos;
        return {p.x*left.x+p.z*left.z,y-actor.jump,p.x*ahead.x+p.z*ahead.z};
    }
    static Z arm(float s){return s>0?Z::LeftArm:Z::RightArm;}
    static Z leg(float s){return s>0?Z::LeftLeg:Z::RightLeg;}
    static float dot(V3 a,V3 b){return VisitorPose::dot(a,b);}
    // The half-extents are in metres along the joint's own basis.
    void volume(Z zone,const Axes &basis,V3 mid,V3 half) {
        if(aim!=Z::Auto) {
            if(!chosen && (aim==zone || zone==Z::Chest)) {
                mark=mid;
                chosen=aim==zone;
            }
            return;
        }
        auto project=[&](V3 p) {
            p=p-mid;
            return V3{dot(p,basis.x),dot(p,basis.y),dot(p,basis.z)};
        };
        V3 a=project(from),b=project(to);
        float lo,hi;
        if(Ray{{a.x,a.z},{b.x,b.z},a.y,b.y}.intersect(
            {{0,0},half.x*2,half.z*2,half.y*2,-half.y},lo,hi) && lo<nearest) {
            nearest=lo;
            hit=zone;
        }
    }
    void part(Z zone,const Axes &basis,V3 offset,V3 half) {
        Axes rotated=basis;
        if(pose.twist!=0) {
            rotated.x=pose.turnLoad(basis.x);
            rotated.y=pose.turnLoad(basis.y);
            rotated.z=pose.turnLoad(basis.z);
        }
        volume(zone,rotated,pose.posture(basis.at(offset.x,offset.y,offset.z)),half);
    }
    void bone(Z zone,V3 a,V3 b,float radius) {
        a=pose.posture(a);b=pose.posture(b);
        if(aim!=Z::Auto && zone!=aim)return;
        V3 d=b-a;
        float length=std::sqrt(dot(d,d));
        if(length<.0001f)return;
        Axes axes(V3{});
        axes.y=d*(1/length);
        if(std::abs(axes.y.y)<.94f)
            axes.x=VisitorPose::unit({axes.y.z,0,-axes.y.x});
        else axes.x=VisitorPose::unit({axes.y.y,-axes.y.x,0});
        auto x=axes.x,y=axes.y;
        axes.z={x.y*y.z-x.z*y.y,x.z*y.x-x.x*y.z,x.x*y.y-x.y*y.x};
        volume(zone,axes,(a+b)*.5f,{radius,length*.5f+radius*.41f,radius});
    }
    void chain(Z zone,VisitorPose::Chain link,float radius) {
        bone(zone,link.start,link.bend,radius);
        bone(zone,link.bend,link.end,radius*.83f);
    }
    void walk(float side,VisitorPose::Leg link,float radius=.102f) {
        chain(leg(side),{link.start,link.bend,link.ankle},radius);
        bone(leg(side),link.ankle,link.foot+V3{0,.064f,.12f},radius);
    }
    void test() {
        using V=Visitor;
        const auto &p=pose;
        switch(actor.visitor()) {
        case V::Operator: {
            auto j=p.operatorJoints();
            part(Z::Head,j.tv,{},{.294f,.224f,.268f});
            part(Z::Chest,j.body,{0,.448f,0},{.296f,.31f,.211f});
            part(Z::Abdomen,j.hip,{0,.046f,.038f},{.301f,.191f,.258f});
            for(float s:{-1.f,1.f}) {
                chain(arm(s),p.operatorArm(j.body,s),.118f);
                walk(s,p.operatorLeg(j.hip,s),.128f);
            }
            break;
        }
        case V::Listener: {
            auto j=p.listenerJoints();
            part(Z::Head,j.neck,{0,0,.166f},{.29f,.28f,.18f});
            part(Z::Chest,j.spine,{0,.38f,0},{.392f,.384f,.292f});
            chain(Z::RightArm,p.listenerReach(j.spine),.11f);
            chain(Z::LeftArm,{j.spine.at(.338f,.602f,0),j.spine.at(.45f,.19f,.311f),
                            j.spine.at(.114f,.363f,.39f)},.117f);
            for(float s:{-1.f,1.f}) {
                bone(Z::Head,j.neck.c,j.neck.at(s*.367f,.214f+.132f*s,-.161f),.109f);
                walk(s,p.walkingLeg(j.hips,s,.207f,.776f,false,.174f,1));
            }
            break;
        }
        case V::Hart: {
            auto j=p.hartJoints();
            // The brow and the long, tapered muzzle are separate. A single
            // deep box used to stop rounds in front of the bent skull.
            part(Z::Head,j.face,{0,.161f,.008f},{.211f,.222f,.172f});
            part(Z::Head,j.face,{0,-.239f,.094f},{.107f,.197f,.101f});
            part(Z::Chest,j.body,{0,-.058f,.002f},{.371f,.304f,.64f});
            bone(Z::Chest,j.body.at(0,.051f,.515f),j.face.c,.143f);
            for(float s:{-1.f,1.f})for(float fore:{-1.f,1.f}) {
                auto l=p.hartLeg(j.body,s,fore);
                Z z=fore>0?arm(s):leg(s);
                chain(z,{l.socket,l.knee,l.fetlock},.103f);
                bone(z,l.fetlock,l.hoof,.074f);
            }
            break;
        }
        case V::Porter: {
            auto j=p.porterJoints();
            part(Z::Head,j.hood,{0,.031f,.508f},{.151f,.415f,.103f});
            part(Z::Chest,j.hood,{0,0,-.107f},{.445f,.641f,.468f});
            part(Z::Chest,j.load,{-.305f,1.496f,.088f},{.412f,.17f,.161f});
            for(int i=0;i<4;i++) {
                auto item=p.parcel(j.load,i);
                part(i?Z::Chest:Z::Abdomen,item.mount,{},item.half()*item.size);
            }
            for(float s:{-1.f,1.f}) {
                chain(arm(s),p.porterArm(j.load,s),.108f);
                walk(s,p.walkingLeg(j.load,s,.181f,.694f,true,.093f,-1));
            }
            break;
        }
        case V::Bell: {
            auto j=p.bellJoints();
            part(Z::Head,j.clapper,{0,-.022f,0},{.192f,.268f,.182f});
            part(Z::Chest,j.shell,{0,.526f,0},{.476f,.347f,.471f});
            // Keep the mouth of the bronze hollow. A low shot through
            // the opening can reach the face, a grazing shot hits metal.
            for(int i=0;i<12;i++) {
                float theta=i*pi/6;
                Axes rim=j.shell;
                rim.z=j.shell.x*std::sin(theta)+j.shell.z*std::cos(theta);
                rim.x=j.shell.x*std::cos(theta)-j.shell.z*std::sin(theta);
                rim.c=j.shell.c+rim.z*.641f+j.shell.y*.062f;
                part(Z::Chest,rim,{},{.182f,.099f,.099f});
            }
            for(float s:{-1.f,1.f})chain(leg(s),p.bellLeg(j.frame,s),.126f);
            break;
        }
        case V::Moth: {
            auto j=p.mothJoints();
            part(Z::Head,j.hood,{0,0,.062f},{.185f,.219f,.167f});
            part(Z::Chest,j.thorax,{0,.225f,0},{.164f,.257f,.145f});
            part(Z::Abdomen,j.belly,{},{.138f,.266f,.112f});
            volume(Z::Chest,j.thorax,p.posture(j.light),{.104f,.135f,.104f});
            for(float s:{-1.f,1.f}) {
                chain(leg(s),p.mothLeg(j,s),.053f);
                chain(arm(s),p.mothArm(j,s,true),.057f);
                chain(arm(s),p.mothArm(j,s,false),.041f);
                if(aim!=Z::Auto)continue;
                for(bool high:{true,false}) {
                    auto w=p.panel(j.thorax,s,high,j.beat);
                    volume(arm(s),w.axes,p.posture(w.eye()),{.255f,.254f,.152f});
                    // One box per pair of ribs, aligned to the local spar.
                    // Gaps outside the torn trailing edge stay clear.
                    for(int n=1;n<VisitorPose::Wing::count;n+=2) {
                        auto &r=w.ribs[n];
                        Axes axis(r.centre);
                        axis.y=VisitorPose::unit(r.chord);
                        axis.z=r.normal;
                        auto y=axis.y,z=axis.z;
                        axis.x={y.y*z.z-y.z*z.y,y.z*z.x-y.x*z.z,y.x*z.y-y.y*z.x};
                        volume(arm(s),axis,p.posture(r.centre+r.normal*(.52f*r.camber)),
                             {.166f,std::sqrt(dot(r.chord,r.chord)),.086f});
                    }
                }
            }
            break;
        }
        case V::Collector: {
            auto j=p.collectorJoints();
            part(Z::Head,j.head,{0,.023f,0},{.193f,.279f,.19f});
            part(Z::Chest,j.trunk,{0,.435f,0},{.341f,.39f,.241f});
            part(Z::Abdomen,j.trunk,{0,.062f,.124f},{.295f,.165f,.272f});
            for(float s:{-1.f,1.f}) {
                walk(s,p.walkingLeg(j.trunk,s,.178f,.869f,true,.141f,1));
                chain(arm(s),p.collectorArm(j.trunk,s),.122f);
            }
            break;
        }
        case V::Negative: {
            auto j=p.negativeJoints();
            part(Z::Head,j.lens,{},{.308f,.31f,.282f});
            part(Z::Chest,j.body,{},{.322f,.266f,.561f});
            for(int i=0;i<5;i++)bone(Z::Chest,j.neck(.2f*i),j.neck(.2f*(i+1)),.089f);
            for(float s:{-1.f,1.f}) {
                for(bool front:{false,true}) {
                    auto l=p.negativeLeg(j,s,front);
                    bone(leg(s),l.hip,l.mid,.086f);
                    chain(leg(s),{l.mid,l.hock,l.ankle},.074f);
                    bone(leg(s),l.ankle,l.foot,.067f);
                }
                auto h=p.sickle(j,s);
                chain(arm(s),{h.shoulder,h.elbow,h.wrist},.082f);
                for(int i=0;i<4;i++)bone(arm(s),h.at(i*.25f),h.at((i+1)*.25f),.059f);
            }
            break;
        }
        case V::Kiln: {
            auto j=p.kilnJoints();
            // A shallow ellipse under the jaw. Clip the corners of the
            // weak zone so a grazing round only strikes the outer casing.
            if(aim!=Z::Auto || dot(to-from,j.body.z)<0) {
                auto localCore=[&](V3 v) {
                    v=v-j.core();
                    return V3{dot(v,j.body.x)/.445f,dot(v,j.body.y)/.391f,dot(v,j.body.z)/.157f};
                };
                if(aim!=Z::Auto)volume(Z::Chest,j.body,j.core(),{});
                else {
                    V3 a=localCore(from),d=localCore(to)-a;
                    float len=dot(d,d),b=dot(a,d),c=dot(a,a)-1;
                    float disc=b*b-c*len;
                    if(disc>=0 && len>.0000001f) {
                        float enter=(-b-std::sqrt(disc))/len;
                        if(enter<nearest && (enter>=0 || c<0)) {
                            nearest=std::max(0.f,enter);
                            hit=Z::Chest;
                        }
                    }
                }
            }
            part(Z::Abdomen,j.body,{0,.094f,.14f},{.695f,.658f,.656f});
            part(Z::Abdomen,j.pelvis,{0,.12f,0},{.437f,.412f,.45f});
            part(Z::Abdomen,j.body,{0,.751f,.131f},{.451f,.211f,.478f});
            for(int i=-1;i<=1;i++)
                bone(Z::Abdomen,j.body.at(.49f*i,i?.703f:.884f,-.052f),j.flue(i),.13f);
            part(Z::Head,j.head,{0,.007f,.042f},{.188f,.205f,.205f});
            bone(Z::Head,j.head.at(0,-.079f,.128f),j.head.at(0,-.234f,.221f),.087f);
            bone(Z::Abdomen,j.body.at(0,.392f,.633f),j.head.c,.209f);
            for(float s:{-1.f,1.f}) {
                bone(Z::Head,j.head.at(.18f*s,.098f,0),j.head.at(.419f*s,.023f,.097f),.077f);
                bone(Z::Head,j.head.at(.414f*s,.039f,.087f),j.head.at(.457f*s,-.145f,.211f),.052f);
                auto l=p.kilnArm(j,s);
                chain(arm(s),{l.shoulder,l.elbow,l.wrist},.279f);
                part(arm(s),l.hand,{0,.153f,.056f},{.243f,.154f,.232f});
                auto r=p.kilnLeg(j,s);
                chain(leg(s),{r.hip,r.knee,r.hock},.169f);
                bone(leg(s),r.hock,r.ankle,.084f);
                part(leg(s),r.hoof,{0,.086f,.018f},{.117f,.091f,.14f});
            }
            break;
        }
        case V::None:break;
        }
    }
};
