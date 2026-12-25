// Opaque geometry and the glass in a closed gate stop a powered sight.
// Keep this pass in the world's depth-tested additive batch so the beam
// can never reveal a silhouette through a wall.
namespace {
float scalar(V3 a,V3 b) {return a.x*b.x+a.y*b.y+a.z*b.z;}
float norm(V3 a) {return std::sqrt(scalar(a,a));}
}

LaserHit traceLaser(const Renderer &r,const Game &g,int owner,V3 start,V3 end) {
    Ray ray{{start.x,start.z},{end.x,end.z},start.y,end.y};
    const auto hit=g.sweep(owner,ray,{},g.bits).trail;
    const V3 axis=V3::unit(end-start);
    LaserHit result{{hit.to.x,hit.h,hit.to.z},hit.kind==Fx::Surface ?
                    V3{hit.normal.x,hit.ny,hit.normal.z}:axis*-1,hit.kind!=Fx::Flight};
    if(r.cover.empty())return result;

    // The detailed opaque mesh includes signs, window ledges and small
    // fittings outside the walkable collision boxes. Visit only intersected
    // four-metre cells, stopping when the nearest triangle is known.
    Renderer::LootFocus probe{start,axis,norm(result.end-start)};
    constexpr int side=mapSize::half/2;
    constexpr float q=mapSize::units;
    struct Crossing {
        int cell,step;
        float next,interval;
        Crossing(float p,float d) {
            p+=mapSize::half;
            cell=int(std::floor(p*.25f));
            step=d>=0 ? 1 : -1;
            interval=std::abs(d)<1.e-6f ? 1.e8f : 4/std::abs(d);
            next=interval>1.e7f ? interval : (4*(cell+(step>0))-p)/d;
        }
    };
    Crossing x(start.x,axis.x),z(start.z,axis.z);
    const float bottom=q*std::min(start.y,result.end.y),topY=q*std::max(start.y,result.end.y);
    while(x.cell>=0 && x.cell<side && z.cell>=0 && z.cell<side) {
        const auto &cell=r.cover[x.cell+z.cell*side];
        for(unsigned i=cell.begin;i<cell.begin+cell.count;++i) {
            auto &p=r.coverData[i].p;
            if((p[1]<bottom && p[4]<bottom && p[7]<bottom) ||
               (p[1]>topY && p[4]>topY && p[7]>topY))continue;
            auto at=[&](int n){return V3{p[n]/q,p[n+1]/q,p[n+2]/q};};
            V3 a=at(0),b=at(3),c=at(6);
            if(probe.hit(a,b,c)) {
                V3 n=V3::unit(V3::cross(b-a,c-a));
                result={start+axis*probe.depth,scalar(n,axis)>0?n*-1:n,true};
            }
        }
        auto &edge=x.next<z.next ? x : z;
        if(edge.next>=probe.depth)break;
        edge.cell+=edge.step;
        edge.next+=edge.interval;
    }
    return result;
}

namespace {
constexpr float beamReach=46;
constexpr Color diode{1,.038f,.097f};
void laserSpot(Renderer &r,V3 p,V3 normal,float radius,Color tint) {
    const auto tangent=V3::unit(V3::cross(std::abs(normal.y)<.92f ? V3{0,1,0}:V3{1,0,0},normal));
    const auto up=V3::cross(tangent,normal);
    auto corner=[&](float u,float v) {
        r.data.push_back({p+(tangent*u+up*v)*radius,tint,{u,v,0},7});
    };
    corner(-1,-1);corner(1,-1);corner(1,1);
    corner(1,1);corner(-1,1);corner(-1,-1);
}

void laserLight(Renderer &r,V3 eye,float focal,V3 start,const LaserHit &hit) {
    const V3 axis=V3::unit(hit.end-start);
    const float span=norm(hit.end-start);
    if(span<.038f)return;
    const V3 across=V3::unit(V3::cross(axis,start-eye));
    // Two soft strips in the existing haze material. Apparent width falls
    // towards one pixel as the shaft recedes, with a faint scattering skirt.
    struct Edge {V3 p; float size,light;};
    auto at=[&](float t) {
        const V3 p=start+axis*t;
        const float d=norm(p-eye);
        return Edge{p,.00135f+.0034f*d/focal,(1-DevicePose::ease(31,beamReach,t))*
                    DevicePose::ease(.075f,.49f,d)*(1.f-.54f*std::min(1.f,t/25))};
    };
    auto a=at(0);
    for(float t:{.84f,2.6f,6.f,13.f,23.f,31.f,39.f,beamReach}) {
        const auto b=at(std::min(t,span));
        for(float width:{1.f,3.61f}) {
            auto end=[&](const Edge &e,float sign) {
                const float light=(width>1?.146f:1.23f)*e.light;
                r.data.push_back({e.p+across*(e.size*width*sign),diode*light,{sign,.12f,0},7});
            };
            end(a,-1);end(b,-1);end(b,1);
            end(a,-1);end(b,1);end(a,1);
        }
        if(t>=span)break;
        a=b;
    }
    if(hit.contact && scalar(eye-hit.end,hit.normal)>0) {
        const float d=norm(eye-hit.end);
        const float light=(1-DevicePose::ease(31,beamReach,span))*DevicePose::ease(.18f,.58f,d);
        const float radius=std::min(.086f,.016f+.0064f*d/focal);
        const V3 p=hit.end+hit.normal*.006f;
        laserSpot(r,p,hit.normal,radius*3.66f,diode*(light*.69f));
        laserSpot(r,p,hit.normal,radius,Color{1,.268f,.205f}*(light*2.9f));
    }
}

WeaponJoint viewAxes(float yaw,float pitch) {
    const auto s=std::sin(yaw),c=std::cos(yaw),a=std::sin(pitch),b=std::cos(pitch);
    return {{c,0,s},{-a*s,b,a*c},{s*b,a,-c*b}};
}
// The hands render at a fixed focal length without camera roll. Undo
// that projection for anything leaving the weapon in world space.
WeaponJoint unprojectDevice(const View &v,float focal,float cant) {
    const float ratio=View::deviceFocal/focal,c=std::cos(cant),s=std::sin(cant);
    const auto axes=viewAxes(v.yaw,v.pitch);
    return {axes.turn({c*ratio,-s*ratio,0}),axes.turn({s*ratio,c*ratio,0}),axes.z};
}
} // namespace

// The lamp and the laser share one shoe and glass plane. In an offline
// replay the camera knows which one the actor actually has installed.
bool Renderer::railLight(const Game &g,int i,Vec viewer,RailLight &out) const {
    if(i<0 || i>=clients)return false;
    const auto &a=g.a[i];
    const auto &cue=handling[i];
    const float distance=dist(viewer,a.pos);
    if(!cue.railTorch || !isFrame(cue.frame) || a.laser || !(a.look&8) || a.hp<=0 ||
       a.faction || distance>=24 || a.fall.active() || a.swing.frame ||
       a.swing.grip!=(isSidearm(cue.frame)?Grip::Short:Grip::Long) ||
       g.held(i) || g.switchboard.carried(i,g.time) || g.outage(a.pos))return false;
    const auto &f=flinches[i];
    const float kick=f.elapsed<.31f?std::sin(f.elapsed*27.6f)*std::exp(-f.elapsed*10.f)*1.66f:0;
    HumanPose pose(a,g.time*tick,distance<10,0,f.kick*kick,&rigs[i]);
    const auto field=fieldPose(pose,cue,false);
    const auto rail=mountedLaser(cue.frame,field.action,field.joint,humanScale(cue.frame));
    const auto axes=viewAxes(pose.bodyYaw(a,&rigs[i]),0);
    const V3 base{a.pos.x,a.floor(g.bits)+a.jump,a.pos.z};
    const V3 lens=base+axes.turn(pose.leanPoint(rail.lens,pose.hand,pose.bodyLean));
    const auto at=a.view();
    if(traceLaser(*this,g,i,{at.x,a.eye(g.bits),at.z},lens).contact)return false;
    out={lens,V3::unit(axes.turn(pose.leanNormal(rail.forward,pose.hand,pose.bodyLean))),i};
    return true;
}

// Depth-tested light scattered in the rain. Fade out toward the first
// contact, leaving illumination of the receiving surface to the shader.
void Renderer::lampHaze(const Game &g,V3 eye,const RailLight &lamp) {
    const V3 start=lamp.lens,axis=lamp.axis;
    const float distance=norm(eye-start);
    if(distance<.16f)return;
    const V3 view=V3::unit(eye-start);
    const float face=std::max(0.f,scalar(view,axis));
    const Color tint{1,.903f,.704f};
    if(face>.01f) {
        const auto front=start+axis*.009f;
        laserSpot(*this,front,view,.083f,tint*(.36f+1.26f*face));
        laserSpot(*this,front,view,.25f,tint*(.41f*face*face));
    }
    const auto hit=traceLaser(*this,g,lamp.owner,start,start+axis*13.f);
    const float reach=norm(hit.end-start);
    if(reach<.08f)return;
    const V3 side=V3::unit(V3::cross(axis,view));
    float t=0;
    for(float end:{.15f,.52f,1.12f,2.34f,4.38f,7.43f,10.5f,13.f}) {
        const float next=std::min(end,reach);
        auto edge=[&](float u,float sign) {
            const V3 p=start+axis*u;
            const float fade=DevicePose::ease(.12f,.58f,norm(p-eye))*
                (1-DevicePose::ease(reach*.65f,reach,u));
            const float scatter=(.23f+.15f*face)*fade/(1+.87f*u+.05f*u*u);
            data.push_back({p+side*(sign*(.025f+.299f*u)),tint*scatter,{sign,.14f,0},7});
        };
        edge(t,-1);edge(next,-1);edge(next,1);
        edge(t,-1);edge(next,1);edge(t,1);
        if(end>=reach)break;
        t=next;
    }
}

void Renderer::drawLasers(const Game &g,int id,const View &v,V3 eye,float focal,float cant) {
    for(int i=0;i<clients;i++) {
        const auto &a=g.a[i];
        const bool local=i==id;
        if(a.hp<=0 || !(local?g.p[i].laserOn():a.laser) ||
           a.fall.active() || g.haunt.holds(i) || g.choir.holds(i) ||
           g.switchboard.carried(i,g.time))continue;
        V3 base=eye,start,line;
        if(local) {
            const auto &p=g.p[i];
            const DevicePose action(p);
            const Shoulder aim(p,v,a.swing.pose(),action);
            const auto rail=mountedLaser(p.kit().frame,action,aim.frame,aim.scale);
            const auto world=unprojectDevice(v,focal,cant);
            start=eye+world.turn(rail.lens);
            line=V3::unit(world.turn(rail.forward));
        } else {
            const float distance=dist({eye.x,eye.z},a.pos);
            if(distance>74 || a.swing.grip==Grip::Fists || a.faction)continue;
            const auto cue=handling[i].carriedBy(a);
            const auto &f=flinches[i];
            const float recoil=f.elapsed<.31f ?
                std::sin(f.elapsed*27.6f)*std::exp(-f.elapsed*10.f)*1.66f : 0;
            HumanPose pose(a,g.time*tick,distance*View::characterScale(focal)<10,0,f.kick*recoil,&rigs[i]);
            const auto field=fieldPose(pose,cue,true);
            const auto rail=mountedLaser(cue.frame,field.action,field.joint,humanScale(cue.frame));
            const auto lens=pose.leanPoint(rail.lens, pose.hand, pose.bodyLean);
            const auto dir=pose.leanNormal(rail.forward, pose.hand, pose.bodyLean);
            const auto at=a.view();
            base={at.x,a.eye(g.bits),at.z};
            const auto axes=viewAxes(pose.bodyYaw(a,&rigs[i]),0);
            start=V3{a.pos.x,a.floor(g.bits)+a.jump,a.pos.z}+axes.turn(lens);
            line=V3::unit(axes.turn(dir));
        }
        // Do not cast through a partition when the emitter clips it.
        if(traceLaser(*this,g,i,base,start).contact)continue;
        const auto hit=traceLaser(*this,g,i,start,start+line*beamReach);
        laserLight(*this,eye,focal,start,hit);
        if(!local && norm(eye-start)>.44f) {
            const auto toward=V3::unit(eye-start);
            const float face=clamp(scalar(toward,line),0.f,1.f);
            laserSpot(*this,start+line*.012f,toward,.089f,diode*(.37f+1.61f*face));
        }
    }
}
