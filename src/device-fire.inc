// Both ends of the camera use the same barrel joint as the rendered gun.
// A report is one ignition even when the shell produces eight strikes.
Gunfire Renderer::gunfire(const Game &g,int id,const View &v,V3 eye,float focal,float cant) {
    Gunfire out;
    if(v.menu)return out;
    const int budget=v.quality==View::Eco?3:int(out.flashes.size());
    std::array<float,6> priority{};
    for(int j=0;j<actors;++j) {
        const int i=(j+id)%actors;
        const bool local=i==id;
        // Scripted close-ups can key a view flare without emitting a
        // report. Never replay a live cue or spawn smoke on repeated draws.
        const bool keyed=local && handling[i].frame==None && v.flare>0;
        WeaponCue stage;
        if(keyed) {
            const auto &k=g.p[i].kit();
            stage.frame=k.frame;
            stage.age=.078f*(1-clamp(v.flare,0.f,1.f));
            stage.timbre=k.reportTone();
            stage.muzzle=k.parts[2];
            stage.vented=true;
        }
        auto &cue=keyed?stage:handling[i];
        if(cue.age>=.179f || !isFrame(cue.frame))continue;
        const auto &a=g.a[i];
        if(a.hp<=0 || a.faction==2 || a.fall.active() || g.held(i) ||
           g.switchboard.carried(i,g.time))continue;
        const Vec q{eye.x,eye.z};
        const float range=dist(q,a.pos);
        if(range>46 || (range>18 && cue.age>.105f))continue;
        MuzzleFlash h;
        h.style={cue.frame,cue.timbre,cue.muzzle};
        h.local=local;
        h.seed=cue.seed;
        h.age=cue.age;
        V3 base=eye;
        if(local) {
            const auto &p=g.p[id];
            if(!v.showDevice() || p.kit().frame!=cue.frame || p.grip()==Grip::Fists)continue;
            const DevicePose pose(p);
            const Shoulder aim(p,v,a.swing.pose(),pose);
            const auto world=unprojectDevice(v,focal,cant);
            h.at=eye+world.turn(aim.at(pose.hinge.at(barrelTip(p.kit(),p.energy()))*.001f));
            h.axis=V3::unit(world.turn(aim.frame.turn(pose.hinge.z)));
            h.side=V3::unit(world.turn(aim.frame.turn(pose.hinge.x)));
            h.aim=v.ads;
            h.scale=aim.scale*View::deviceFocal/focal;
        } else {
            const auto &f=flinches[i];
            const float response=f.elapsed<.31f?std::sin(f.elapsed*27.6f)*std::exp(-f.elapsed*10.f)*1.66f:0;
            const float scaleRange=a.faction?range:range*View::characterScale(focal);
            HumanPose pose(a,g.time*tick,scaleRange<10,0,f.kick*response,&rigs[i]);
            const bool laser=a.laser && !a.faction;
            const auto field=fieldPose(pose,cue,laser);
            const float scale=humanScale(cue.frame);
            const auto &joint=field.joint;
            auto tip=joint.at(field.action.hinge.at(barrelTip(field.kit,field.kit.charge))*(.001f*scale));
            const auto axes=viewAxes(pose.bodyYaw(a,&rigs[i]),0);
            h.at=V3{a.pos.x,a.floor(g.bits)+a.jump,a.pos.z}+axes.turn(pose.leanPoint(tip,pose.hand,pose.bodyLean));
            auto turn=[&](V3 dir){return V3::unit(axes.turn(pose.leanNormal(joint.turn(dir),pose.hand,pose.bodyLean)));};
            h.axis=turn(field.action.hinge.z);
            h.side=turn(field.action.hinge.x);
            const Vec at=a.view();
            base={at.x,a.eye(g.bits),at.z};
            h.scale=scale;
        }
        // Don't transfer an emitter through cover when the weapon clips a
        // door. For a witness, also reject light bleeding around a corner.
        const LaserHit obstruction=traceLaser(*this,g,i,base,h.at);
        if(obstruction.contact) {
            // Pressed against cover, keep the light just inside the room.
            // Never draw the bore, smoke or rays on the far side. Thin
            // decorations without an occlusion volume get no emitter.
            if(h.age>=.078f)continue;
            const V3 path=obstruction.end-base;
            const float depth=norm(path);
            if(depth<.045f)continue;
            h.at=obstruction.end-path*(std::min(.10f,depth*.55f)/depth);
            const auto behind=obstruction.end+path*(.035f/depth);
            if(!MuzzleCover(g.bits,h.at).contains(behind-h.at))continue;
            h.blocked=true;
        }
        const Vec pos{h.at.x,h.at.z};
        if(!h.blocked)marks.anchor(i,h.at);
        if(!local && Ray{q,pos,eye.y,h.at.y}.loss(g.bits)>0)continue;
        h.owner=uint16_t(i);
        if(h.blocked)cue.vented=true;
        h.fresh=!cue.vented;
        if(h.fresh) {
            // Exhaust stays behind on a turn, even after a second round
            // replaces the live action or the first reload cue arrives.
            marks.vent(h);
            cue.vented=true;
        }
        const float heat=1-DevicePose::ease(.002f,.078f,h.age);
        h.light=h.style.flash()*heat*(v.lightning?1.f:.28f);
        // Fresh discharges take priority over smoke from older shots.
        const float weight=(h.light+.033f*(1-h.age/.179f))/(1+.24f*range);
        int index=out.count;
        if(index==budget) {
            index=int(std::min_element(priority.begin(),priority.begin()+budget)-priority.begin());
            if(priority[index]>=weight)continue;
        } else ++out.count;
        priority[index]=local?4.f:weight;
        out.flashes[index]=h;
    }
    float best=0;
    for(int j=0;j<out.count;++j) {
        const auto &h=out.flashes[j];
        float score=h.light/(1+.24f*norm(h.at-eye));
        if(score>best){out.source=j;best=score;}
    }
    return out;
}
