// Included in armour.cpp. Trace in the plane of the living mouth. A ray
// entering the opening obliquely can still hit the far side of the rim.
// The animation and shot history both use floor-relative vertical positions.
Zone hollowHit(const Actor &actor,const Ray &ray,WorldState state,float base,float &nearest,int frame) {
    using H=HollowRagdoll;
    const H::Gait gait(actor,frame*tick);
    const auto start=gait.local({ray.a.x,ray.y-base,ray.a.z});
    const auto end=gait.local({ray.b.x,ray.h-base,ray.b.z});
    CapsuleTrace trace{start,end-start,nearest};
    // All tissue retains the same damage class as the old Hollow target.
    auto flesh=[&](V3 a,V3 b,float r){trace(Zone::Chest,a,b,r);};
    V3 prev=gait.socket(H::rim-1);
    for(int j=0;j<H::rim;j++) {
        const V3 node=gait.socket(j);
        flesh(prev,node,.132f);
        flesh(node,node+V3{0,0,.156f},.088f);
        const float theta=gait.angle(j);
        const V3 radial{std::cos(theta),std::sin(theta),0},across{-radial.y,radial.x,0};
        for(float sign:{-1.f,1.f}) {
            const V3 root=node+across*(.052f*sign)-radial*.104f+V3{0,0,.055f};
            flesh(root,root-radial*gait.toothLength(j,sign)+V3{0,0,.035f+.074f*gait.challenge},.033f);
        }
        prev=node;
    }
    for(float side:{-1.f,1.f}) {
        if(gait.kind==Venin) {
            const float pulse=gait.bladderPulse(side);
            const auto sac=gait.sac(side,pulse);
            const V3 rise{0,.105f*pulse,0};
            flesh(sac-rise,sac+rise,.232f*pulse);
        } else if(gait.kind==Halo) {
            V3 last{side*.501f,.127f,-.044f};
            for(int j=0;j<=8;j++) {
                const auto point=gait.vane(side,j/8.f);
                flesh(last,point,.043f);
                last=point;
            }
        } else if(gait.kind==Canker) {
            const V3 hinge{side*.415f,-.324f,.012f},bend{side*.34f,-.837f,.077f};
            flesh(hinge,bend,.112f);
            flesh(bend,gait.chin(),.114f);
        }
    }
    if(gait.kind==Canker)flesh({0,-.55f,.027f},gait.chin(),.177f);

    // Use the same six planted or folded legs at every distance. Fine
    // trailing hairs and the luminous discharge have no blocking volume.
    constexpr float radius[H::joints-1]={.076f,.052f,.039f,.03f};
    for(int j=0;j<H::legs;j++) {
        const auto limb=gait.plant(j,&state);
        for(int k=0;k<H::joints-1;k++)flesh(limb[k],limb[k+1],radius[k]);
    }
    return trace.best;
}
