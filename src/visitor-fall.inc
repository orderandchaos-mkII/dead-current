// Included after the common terrain contacts and impulse solver.
// Eight corner masses resist crushing and twisting. Two more contact
// spheres guard the face and belly. Locations are in model metres.
namespace {
struct RibCage { P center,half,head;float pad,skull; };
constexpr RibCage shape[]{
    {{0,1.36f,.04f},{.19f,.36f,.103f},{0,1.98f,.08f},.154f,.356f},
    {{-.123f,1.36f,.075f},{.231f,.32f,.206f},{0,1.96f,.55f},.197f,.425f},
    {{0,1.54f,0},{.228f,.26f,.573f},{0,1.99f,1.066f},.185f,.28f},
    {{0,1.835f,-.035f},{.486f,.518f,.397f},{0,2.568f,-.09f},.306f,.386f},
    {{0,2.231f,-.056f},{.389f,.435f,.303f},{-.777f,2.68f,-.109f},.251f,.406f},
    {{0,1.66f,-.006f},{.116f,.38f,.102f},{0,2.24f,.081f},.112f,.234f},
    {{0,1.35f,.023f},{.211f,.396f,.158f},{0,2.03f,.116f},.168f,.236f},
    {{0,1.36f,0},{.184f,.137f,.541f},{-.061f,2.37f,.813f},.148f,.376f},
    {{0,1.165f,0},{.508f,.404f,.666f},{0,1.6f,1.38f},.415f,.38f}
};
static_assert(std::size(shape)==visitorCount && VisitorFall::count!=Ragdoll::count &&
              VisitorFall::count!=HollowRagdoll::count);
}
VisitorFall::Point VisitorFall::center() const {
    P sum{};
    for(int i=0;i<8;++i)sum=sum+points[i];
    return sum*.125f;
}
VisitorFall::Frame VisitorFall::frame() const {
    P mid=center(),a{},b{},c{};
    for(int i=0;i<8;++i) {
        P d=points[i]-mid;
        a=a+d*(i&1?1.f:-1.f);
        b=b+d*(i&2?1.f:-1.f);
        c=c+d*(i&4?1.f:-1.f);
    }
    // Share a collision normal across the two shortest axes. No shear
    // or inverted triangles in the TV, the bell or the furnace casing.
    P x=unit(a,X),y=unit(b,Y),z=unit(c,Z);
    y=unit(y+cross(z,x),y);
    x=unit(x+cross(y,z),x);
    z=unit(cross(x,y),z);
    x=unit(cross(y,z),x);
    return {mid,x,y,z};
}
void VisitorFall::bind(const Rig &rig,Vec push,unsigned seed,WorldState state,FallImpulse hit) {
    if(!animal.named())return;
    const RibCage &box=shape[int(animal.visitor())];
    pivot=rig.carrier.y?rig.carrier:box.center;
    terrain=state;
    const Vec at=animal.pos,forward=front(animal.yaw),left=right(animal.yaw)*-1;
    const float floor=elevation(at,state);
    Frame base{{at.x,floor+animal.jump,at.z},{left.x,0,left.z},Y,{forward.x,0,forward.z}};
    base.center=base.place(pivot);
    for(int i=0;i<8;++i) {
        rest[i]={i&1?box.half.x:-box.half.x,i&2?box.half.y:-box.half.y,i&4?box.half.z:-box.half.z};
        radius[i]=box.pad;
    }
    rest[8]=(rig.support?rig.head:box.head)-pivot;radius[8]=box.skull;
    rest[9]=rig.support?rig.load-pivot:P{};
    radius[9]=rig.support?rig.support:std::min(.48f,box.pad*1.39f);
    for(int i=0;i<limbs;++i) {
        const Chain &c=rig.links[i];
        const int j=core+2*i;
        sockets[i]=c.socket-pivot;
        rest[j]=c.bend-pivot;rest[j+1]=c.tip-pivot;
        length[j]=std::sqrt(sq(rest[j]-sockets[i]));
        length[j+1]=std::sqrt(sq(rest[j+1]-rest[j]));
        radius[j]=c.knuckle;radius[j+1]=c.pad;
        if(length[j]<.001f) {
            // Two joints on the Bell, six on the Negative. Keep all
            // unused masses at the rib cage.
            rest[j]=rest[j+1]={};radius[j]=radius[j+1]=.01f;
        }
    }
    auto random=[&]{
        seed=seed*1664525u+1013904223u;
        return (seed>>8)*(2.f/16777216)-1;
    };
    if(push.len()<.02f)push=forward*(random()<0?1.f:-1.f);
    P force=unit(P{push.x,0,push.z},Z);
    // Choose the side of the collapsing support from the actual impact
    // and the carried stride. Four-legged torsos roll across the shortened
    // axle. A two-legged body pitches with the blow.
    P drift=momentum(animal);
    const Visitor k=animal.visitor();
    P tilt=force+drift*.34f+base.x*(.23f*random());
    tilt.y=0;
    if(k==Visitor::Hart || k==Visitor::Kiln || k==Visitor::Negative) {
        float side=dot(base.x,tilt);
        tilt=base.x*(side<0?-1.f:1.f)+base.z*(.17f*dot(base.z,tilt));
    }
    if(k==Visitor::Moth)tilt=base.z*(dot(tilt,base.z)<0?-1.f:1.f)+base.x*.08f;
    axis=unit(cross(Y,tilt),base.z);
    tipRate=(k==Visitor::Kiln || k==Visitor::Porter?1.01f:1.56f)+random()*.17f;
    P roll=base.x*random()*.253f+force*(hit.active()?.12f:.51f);
    for(int j=0;j<count;j++) {
        points[j]=spread(at,base.place(rest[j]),radius[j],state);
        auto v=drift+roll*clamp(.66f+rest[j].y,-.45f,1.6f);
        if(j>=core)v=v*.59f+base.x*(.46f*random())+base.z*(.4f*random());
        previous[j]=points[j]-v*h;
    }
    transfer(animal,hit,state,points,previous);
    sleeping=false;
}
void VisitorFall::advance(float dt,WorldState bits) {
    if(!std::isfinite(dt) || dt<=0)return;
    if(sleeping) {
        if(terrain.doors==bits.doors && terrain.rails==bits.rails)return;
        if(!doorClosedOn(points,terrain,bits,std::max(.48f,radius[9]))){terrain=bits;return;}
        age=90;still=0;sleeping=false;
    }
    sweep=closingDoor(points,terrain,bits,sweep,radius.data());
    terrain=bits;
    remainder+=std::min(6*h,dt);
    for(int i=0;i<6 && !sleeping && remainder>=h-.000001f;++i) {
        remainder=std::max(0.f,remainder-h);
        step();
    }
}
void VisitorFall::step() {
    Contacts scene(terrain,xz(center()),4.1f,sweep);
    Pose contact{};
    float kinetic=integrate(points,previous,age>88?.893f:.986f);
    // With the supporting leg folded, gravity acts about that side of
    // the rib cage. Resolve the angular bias before contact. Keep the
    // incoming kinetic budget so a wall cannot catapult a body upwards.
    if(age<67) {
        auto body=frame();
        float upright=body.y.y;
        if(upright>.09f) {
            float angular=std::min(3.35f,tipRate+.074f*age);
            float speed=angular*h*clamp(upright*3.f,0.f,1.f);
            // Integrate the difference from the angular speed already
            // carried by Verlet, not another full impulse every frame.
            float inertia=0,rate=0;
            for(int i=0;i<core;i++) {
                const P arm=cross(axis,points[i]-body.center);
                inertia+=sq(arm);
                rate+=dot(arm,points[i]-previous[i]);
            }
            float add=clamp(speed-rate/std::max(.001f,inertia),0.f,.042f);
            for(int i=0;i<core;i++)
                points[i]=points[i]+cross(axis,points[i]-body.center)*add;
        }
    }
    for(int pass=0;pass<6;pass++) {
        Frame body=frame();
        // Resolve offset contacts as a translation and a small, bounded
        // rotation about the ribs. A lowered head can prop up the neck
        // without lifting the back end of the animal.
        P delta{},turn{};
        for(int j=8;j<core;++j) {
            P arm=body.vector(rest[j]);
            P error=points[j]-(body.center+arm);
            delta=delta+error*.17f;
            turn=turn+cross(arm,error)*(.32f/(sq(arm)+.22f));
        }
        if(sq(turn)>.035f*.035f)turn=unit(turn)*.035f;
        for(int j=0;j<core;++j) {
            const P arm=body.vector(rest[j]);
            points[j]=points[j]*.13f+(body.center+arm+cross(turn,arm)+delta)*.87f;
        }
        for(int i=0;i<limbs;++i) {
            int j=core+2*i;
            if(length[j]<.001f){points[j]=points[j+1]=body.center;continue;}
            P socket=body.place(sockets[i]);
            P &knee=points[j],&foot=points[j+1];
            P thigh=knee-socket;
            P correction=thigh-unit(thigh,Y*-1.f)*length[j];
            knee=knee-correction*.92f;
            for(int k=0;k<8;++k)points[k]=points[k]+correction*.014f;
            P shin=foot-knee;
            correction=shin-unit(shin,Y*-1.f)*length[j+1];
            knee=knee+correction*.4f;foot=foot-correction*.6f;
            // Flex without folding back through the elbow, its opposite
            // limb or the solid casing. Never mirror a point across the spine.
            const float limit=.36f*(length[j]+length[j+1]);
            P reach=foot-socket;
            if(sq(reach)<limit*limit)foot=foot*.71f+(socket+unit(reach,body.y*-1)*limit)*.29f;
            for(int n=j;n<=j+1;++n) {
                float side=(i%2==0?-1.f:1.f);
                float gap=dot(points[n]-body.center,body.x)*side;
                if(gap<.042f)points[n]=points[n]+body.x*(side*(.042f-gap)*.37f);
                P d=points[n]-body.center;
                float safe=std::min(.48f,radius[0]*1.39f)+radius[n];
                if(animal.visitor()==Visitor::Kiln && i>=2) {
                    // The Ox's firebox projects nearly a metre ahead
                    // of the torso. Guide the palms around it as the
                    // lower shoulder takes the weight of a sideways fall.
                    const P chest=body.z*.88f-body.y*.17f;
                    float u=clamp(dot(d,chest)/sq(chest),0.f,1.f);
                    d=d-chest*u;
                    safe=.683f-.076f*u+radius[n];
                }
                if(sq(d)<safe*safe)points[n]=points[n]+(unit(d,body.x*side)*safe-d)*.46f;
            }
        }
        for(int j=0;j<count;++j)
            scene.project(points[j],previous[j],radius[j],contact[j]);
    }
    sleeping=atRest(points,previous,contact,kinetic,.0023f,still,age);
}
int VisitorFall::touched(const Strike &s,float &nearest) const {
    return touchedJoint(s,nearest,points,radius.data());
}
void VisitorFall::jolt(int i,Point velocity) {
    if(i>=0 && i<count)secondary(points,previous,i,velocity*.71f,sleeping,still,age);
}
