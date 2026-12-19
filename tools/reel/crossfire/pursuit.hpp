// The switchback at Spindle Works. A single raid clock drives every lens.
    void manHunt() {
        load(spot(387,281),0,1350);
        guard(watch,spot(381,279.5f),me.pos,false);
        guard(second,spot(376.2f,282.7f),me.pos,false);
        guard(third,spot(374.5f,280.9f),me.pos,false);
        g.a[watch].look=2;
        g.a[second].look=18;
        g.a[third].look=34;
        int cover=-1,peek=-1,sweepStart=-1,militiaTarget=-1;
        constexpr int split=386;
        constexpr int cue=267;
        auto pack={watch,second,third};
        auto &bull=g.a[ox];
        // Block the running formation until the ambush. Keep the Ox battle-scarred
        // (never killed off-screen by militia) so the player owns the final kill.
        afterStep=[&]{
            if(n<split){for(int id:pack)g.a[id].hp=100;}
            if(n>=split && n<1120 && bull.hp>0 && bull.hp<135)bull.hp=135;
        };
        auto closestMilitia=[&]()->int{
            int best=-1;float bestD=1e9f;
            for(int id:pack){
                if(g.a[id].hp<=0)continue;
                float d=dist(me.pos,g.a[id].pos);
                if(d<bestD){bestD=d;best=id;}
            }
            return best;
        };
        play([&]{
            if(n<split) {
                for(int id:pack){
                    auto &a=g.a[id];auto &b=g.bots[id];
                    a.yaw=.041f*std::sin(n*.025f+id);
                    auto was=a.pos;
                    g.walkNpc(id,front(a.yaw)*(tick*(id==watch?5.73f:id==second?5.42f:5.52f)));
                    float d=dist(was,a.pos);a.speed=d/tick;
                    b.walk+=d;
                    if(b.walk>1.49f){b.walk=0;g.emit(Sound::Step,id,a.pos,.98f,14);}
                }
            }
            if(n==cue)kiln(spot(431.2f,270.4f),watch);
            if(n<split)for(int id:pack)g.a[id].hp=0;
            if(n==split) {
                for(int id:pack){
                    auto &a=g.a[id];
                    guard(id,a.pos,bull.pos,false);
                    g.bots[id].clashUntil=g.time+540;
                }
                g.provoke(ox,watch,g.a[watch].pos);
            }
            if(n==372){p.stam=p.maxStam();p.tired=0;}
            if(n<374){
                in.z=1;in.sprint=1;
                if(n>=352)aimActor(ox,1.39f,.064f);
                else aim(spot(439.5f,281.2f),1.42f,.046f);
            }else if(cover<0) {
                // Immediate full-speed 1x sprint right through the corrugated fence gap!
                float turn=az(me.pos,spot(428.02f,286.72f));
                in.yaw+=clamp(std::remainder(turn-in.yaw,2*pi),-.28f,.28f);
                in.z=1;in.sprint=1;
                if(me.pos.x>=10.0f && !me.jump)g.command(0,{Action::Jump});
                if(me.pos.x>=11.56f)cover=n;
            }else{
                // Always stay upright on her feet (ZERO prone, ZERO crouch-crawling).
                // Keep militia engaged with the Ox until Shot 4 swoops in, then let them turn on her!
                if(n<840){
                    for(int id:pack){
                        if(g.a[id].hp>0 && g.bots[id].target==0)g.bots[id].target=ox;
                    }
                }
                if(n<1004){
                    // Brisk upright flank around the corrugated fence (weapon up, pacing to round corner right into FP).
                    aim(spot(406,280.2f),1.28f,.08f);
                    in.ads=(n>=700);
                    float stopDist=(n<710)?21.5f:(n<850)?17.8f:15.2f;
                    in.z=dist(me.pos,spot(406,280.2f))>stopDist;
                    in.x=me.pos.x<12.2f?-1:0;
                }else if(closestMilitia()>=0 && n<1200){
                    // SHOT 5A (1x FP): Natural horizontal sweep onto closest militia — first 2-3 shots
                    // trail slightly off his shoulder as she pans onto him, then locks dead-center!
                    int tgt=closestMilitia();
                    if(militiaTarget!=tgt){militiaTarget=tgt;sweepStart=n;}
                    const int s=n-sweepStart;
                    if(s<20){
                        // Lead slightly off his flank at chest height (1.38m) and sweep horizontally across!
                        float sweep=1.f-ease(s,0,20);
                        aim(g.a[tgt].pos+Vec{1.15f*sweep,0},1.42f,.14f);
                        in.ads=1;
                        in.fire=(s>=4 && s<16);
                    }else{
                        aimActor(tgt,1.40f,.26f);
                        in.ads=1;
                        in.fire=(s>=22);
                    }
                    in.z=dist(me.pos,g.a[tgt].pos)>7.5f;
                }else{
                    // SHOT 5B + SHOT 6 (1x FP Kiln Ox Boss Duel -> 0.5x point-blank kill!).
                    if(peek<0){peek=n;g.provoke(ox,0,me.pos);}
                    const int d=n-peek;
                    aimActor(ox,1.26f,.116f);
                    in.z=d<56?1:d<180?-1:0;
                    in.x=d<24?-1:0;
                    in.fire=bull.hp>0 && ((d>12 && d<48)||(d>225 && d<284)||(d>382 && d<620));
                    in.ads=(d>=10 && d<=52)||(d>=218 && d<=290)||(d>=376 && d<=620);
                    if(d==64)g.command(0,{Action::Reload});
                }
            }
        },[&]{
            const float k=n*.5f;
            if(k<151){
                // Inbound Spindle Works aerial chase -> right-shoulder pass into FP -> Ox reveal
                float t=ramp(k,0,144);
                float back=20.7f*(1-t)*(1-.52f*t);
                float side=(4.08f*(1-t)+.47f*ease(t,.4f,.8f))*(1-ease(k,133,151));
                float y=1.62f+7.9f*(1-t)*(1-t);
                Vec cam=me.pos-front(0)*back+right(0)*side;
                Vec dest=me.pos+front(v.yaw)*(-3.7f+3.7f*ease(t,.04f,.82f)+9*ease(t,.6f,1));
                const float hand=ramp(k,127,139);
                frame(cam,y,dest,1.04f+.49f*ease(t,.46f,.96f),1.38f-.38f*ease(t,.05f,.88f),hand);
            }else if(k>=186 && k<258){
                // SHOT 1 (1x, 1344-1416): Wide aerial split — Lamplighter sprints full-speed right through fence!
                float a=ease(k,186,258);
                Vec c=spot(421.3f+1.24f*a,279.37f+3.6f*a);
                Vec eye=c+Vec{6.4f+1.15f*a,6.35f-5.22f*a};
                frame(eye,7.42f+1.92f*a,c,1.14f,1.42f-.23f*a);
            }else if(k>=258 && k<354){
                // SHOT 2 (1x, 1416-1512): Ground-level rain-puddle HERO SHOT looking West through the Ox
                // toward the militia firing back — keeps full East->West screen direction & both sides uncropped!
                float t=ramp(k,258,354);
                int liveM=g.a[second].hp>0?second:(g.a[third].hp>0?third:watch);
                Vec c=g.a[ox].pos*.74f+g.a[liveM].pos*.26f;
                Vec eye=spot(427.2f-3.8f*t,283.8f-.4f*t);
                frame(eye,.96f+.42f*t,c,1.18f,1.38f);
            }else if(k>=354 && k<426){
                // SHOT 3 (1x, 1512-1584): Elevated over-the-fence side-tracking shot — Lamplighter stays
                // framed upright in foreground right while Ox vs militia rages over the fence!
                float a=ease(k,354,426);
                Vec eye=me.pos+Vec{2.9f-.35f*a,-4.3f+.55f*a};
                Vec c=me.pos*.66f+g.a[ox].pos*.34f;
                frame(eye,3.25f-.20f*a,c,1.38f,1.28f);
            }else if(k>=426 && k<498){
                // SHOT 4 (1x, 1584-1656): Beat-cut punch-in right over her right shoulder -> clean 1x glide into FP!
                // Keeps right-shoulder clearance until hand switches to FP viewmodel so hood never clips lens.
                float t=ramp(k,426,496);
                float back=3.2f*(1-t)*(1-.35f*t);
                float side=(1.15f*(1-t)+.54f*ease(t,.25f,.85f))*(1-ease(k,484,498));
                float y=2.22f*(1-t)*(1-t)+1.62f*(1-(1-t)*(1-t));
                Vec eye=me.pos-front(v.yaw)*back+right(v.yaw)*side;
                Vec fpDest=me.pos+front(v.yaw)*10.f;
                Vec oxDest=g.a[ox].pos*.32f+fpDest*.68f;
                Vec dest=oxDest*(1-t)+fpDest*t;
                const float hand=ramp(k,478,490);
                frame(eye,y,dest,1.30f+.23f*t,1.32f-.32f*t,hand);
            }
            // k >= 498: Native 1x First Person (SHOT 5 cleanup & Ox duel) -> 0.5x FP slow-mo kill (SHOT 6)!
        });
    }
