// Included in EncounterFx. The body and the scar start on the same host
// tick. Only the mark in the floor shader survives the contraction.
    void luggageDebris(bool additive) {
        const auto &b=g.bags;
        const float age=(g.time-b.began)*tick;
        const float seal=b.seal(g.time);
        if(age<.035f || seal>=1)return;
        const auto &bag=world(g.bits).sites[b.site];
        const Vec origin=b.center(bag);
        const float d=dist(origin,eye);
        if(d>37)return;
        bool near=d<14 && view.quality;
        const auto &surface=r.breachSurface(origin,g.bits,b.site);
        const Vec c=surface.centre;
        const auto center=surface.at(c,.013f);
        auto lay=[&](V3 p,float y) {
            return surface.at(surface.trim(flat(p),.018f),y);
        };
        // The fracture exposes the lighter core of the local material.
        const Floor material=ground(c,g.bits);
        const Color core=material==Earth ? Color{.347f,.261f,.18f} :
                         material==Timber ? Color{.381f,.246f,.171f} :
                         material==Metal ? Color{.285f,.297f,.43f} : Color{.361f,.333f,.362f};
        const int seed=b.site*139;
        constexpr Color glow{.61f,1,.231f},silver{.334f,.409f,.543f};
        const float swell=rise((age-.143f)*4.69f);
        const float shut=1-seal;
        const float spread=(.081f+.96f*swell)*shut;
        const float rim=swell*(1-rise((age-.27f)*1.46f));
        const float q=std::max(0.f,age-.264f);
        auto mark=[&](V3 n,float length,float lift) {
            Vec p{c.x+n.x*length,c.z+n.z*length};
            return surface.at(surface.trim(p,.042f),.013f+lift);
        };
        if(additive) {
            // The debris reverses first. A hairline of light travels along
            // the torn edge, contracts with it and goes out at the pinch.
            if(seal>0) {
                float flash=4*seal*shut;
                light(center+up*.12f,.93f*shut+.16f,glow*(.24f*flash));
                for(int i=0;i<(near?34:12);i++) {
                    float radius=spread*(.87f+.52f*hash(i+seed)*shut);
                    float phase=i*2.39996f+seal*1.27f;
                    V3 dir=radial(phase);
                    V3 tip=mark(dir,radius,.041f+(.04f+.39f*hash(i+97))*flash);
                    cinder(tip,(dir*.127f+up*.048f)*flash,.016f,i%3?glow:pearl,.67f*flash);
                }
            }
            {
                float alpha=rise(q*8)*(1-rise((q-.29f)*.87f));
                if(alpha<.004f)return;
                for(int i=0;i<(near?19:9);i++) {
                    V3 axis=radial(2.39996f*i+.16f*q);
                    float velocity=.65f+hash(seed+i)*.6f;
                    float size=(.29f+.329f*hash(i+17))*(.74f+.9f*q);
                    V3 p=center+axis*(.61f+std::sqrt(q)*velocity)+up*(.103f+q*q*velocity*.39f);
                    if(dist(c,flat(p))>surface.limit(flat(axis),size*.27f))continue;
                    sprite(p,acrossView()*size,upView()*size*.83f,Color{.538f,.383f,.292f},
                           alpha*.348f,63,{age,hash(i)*3,0});
                }
                debris(center+up*.15f,q,1.46f,1.51f,pearl,seed,near?26:9);
            }
            return;
        }
        Sculpt s{r};
        const int sides=near?35:20;
        if(spread<.012f)return;
        auto edge=[&](int i) {
            float theta=2*pi*(i%sides)/sides;
            float length=spread*(.798f+.174f*hash(seed+i%sides));
            V3 axis=radial(theta);
            // Compress the split unevenly, like opposing lips closing.
            axis.z*=1-.69f*seal;
            Vec v=flat(axis)*length;
            auto off=surface.trim(c+v,.098f)-c;
            return surface.at(c+off,.018f);
        };
        V3 a=edge(0);
        for(int i=0;i<sides;i++) {
            V3 z=edge(i+1);
            float theta=2*pi*(i+.5f)/sides;
            V3 dir=radial(theta),across=radial(theta+pi/2);
            // A view-dependent shaft below the lip. Its depth is optical,
            // leaving the same traversable floor in the simulation.
            auto throat=[&](V3 p) {
                return Vertex{p,silver,{(p.x-center.x)/spread,(p.z-center.z)/spread,seal},66};
            };
            surface.facet(r,throat(center),throat(a),throat(z));
            {
                float h=spread*(.065f+.133f*hash(i+79)+.244f*rim*hash(i+62));
                const float width=(.082f+.271f*hash(seed+i+14))*spread;
                V3 top=a+up*h,next=z+up*(h*(.481f+.538f*hash(i+73)));
                V3 far=a+dir*width+up*.006f+across*(width*.149f);
                V3 end=z+dir*width*(.57f+.638f*hash(i+187))+up*.007f;
                far=lay(far,.013f);end=lay(end,.013f);
                Color chunk=core*(.62f+.484f*hash(i+38));
                s.strip(a,z,next,top,dir*-1,chunk*.415f);
                s.strip(top,next,end,far,V3::unit(up+dir*(h/width)),chunk);
                s.face(top,far,a,across*-1,chunk*.62f);
                s.face(next,z,end,across,chunk*.811f);
                if(near && seal<.92f) {
                    V3 crack=far+dir*(.166f+.35f*hash(i+75))*spread;
                    crack=lay(crack,.015f);
                    if(i%3!=1) {
                        V3 kink=far*.413f+crack*.587f+across*((hash(i+37)-.5f)*.178f*shut);
                        kink=lay(kink,.015f);
                        const Color ink{.058f,.036f,.071f};
                        s.strip(far-across*.018f,far+across*.018f,kink+across*.01f,kink-across*.01f,up,ink);
                        s.face(kink-across*.01f,kink+across*.01f,crack,up,ink);
                    }
                    s.section(top,next,.011f,.008f,1,chunk*1.2f,4);
                    if(i%7==1 && seal<.84f) {
                        V3 iron=top+dir*(.04f*shut);
                        V3 bend=iron-dir*(.149f*spread)+up*(.084f*shut);
                        if(dist(c,flat(bend))+.14f<=surface.limit(flat(bend)-c)) {
                            s.section(iron,bend,.013f,.012f,1,{.288f,.132f,.088f},5);
                            s.section(bend,bend+(across*.114f-up*.07f)*shut,.012f,.009f,1,{.237f,.126f,.108f},5,2);
                        }
                    }
                }
            }
            a=z;
        }
        if(q<=0)return;
        // Analytic trajectories. One damped bounce followed by a staggered
        // return to the slit. No loose triangles left in a travel lane.
        for(int i=0;i<(near?52:17);i++) {
            V3 dir=radial(i*2.39996f+seed);
            float t=q-.117f*hash(i+15);
            if(t<=0)continue;
            float speed=2.84f+hash(i+3)*3.24f,travel=speed*(2/9.81f);
            float f=std::min(t,travel*1.29f);
            float u=f<travel?f:f-travel;
            float y=std::max(0.f,u*((f<travel?speed:speed*.29f)-4.905f*u));
            float span=.57f+std::min(f,travel)*(.656f+hash(i+72)*1.47f)+std::max(0.f,f-travel)*.56f;
            float pull=rise((seal-.17f*hash(i+57))*1.24f);
            span*=1-pull;
            y=y*(1-pull)+(.14f+.37f*hash(i+19))*pull*(1-pull)*4;
            if(pull>=.996f)continue;
            float radius=(.033f+.124f*hash(i+41)*hash(i+57))*(1-pull);
            float allowed=surface.limit(flat(dir),radius+.02f);
            if(allowed<.18f)continue;
            // Stones that strike a wall bounce back towards the opening.
            span=std::min(span,allowed)-std::max(0.f,span-allowed)*.18f;
            V3 p=mark(dir,std::max(.1f,span),y-.008f);
            V3 w=dir*radius,v=radial(i*2.39996f+seed+pi/2)*radius*.64f;
            V3 point=p+up*radius+v*std::sin(f*19+i)*.6f;
            Color stone=core*(.69f+.43f*hash(i+86));
            s.face(p-w,p+v,point,dir*-1,stone);
            s.face(p+w,p-v,point,dir,stone*.67f);
            s.face(p+v,p+w,point,up,stone*1.16f);
            s.face(p-v,p-w,point,up,stone*.879f);
        }
    }
