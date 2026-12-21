// Second unit. All movements below are normal local-server controls.
    void faceOff(){
        load(spot(444.6f,280.43f),-.18f,2109,0,Torch);
        kiln(spot(463.85f,281.42f),0);
        play([&]{
            const auto &oxen=g.a[ox];
            if(oxen.hp>0)aimActor(ox,1.22f+.29f*std::sin(n*.044f),.162f);
            else aim(spot(471,277),1.1f,.027f);
            in.z=n<43 ? 1 : (n>=145 && n<230) || (n>291 && n<378) ? -1:0;
            in.x=(n>115 && n<174) || (n>313 && n<344) ? 1 : (n>204 && n<241) ? -1:0;
            in.ads=(n>32 && n<91) || (n>209 && n<310) || (n>=462 && n<588);
            in.fire=oxen.hp>0 && ((n>=65 && n<82)||(n>=133 && n<161)||(n>=244 && n<282)||(n>421 && n<583));
            if(n==311)g.command(0,{Action::Reload});
        },[&]{
            auto q=g.a[ox].pos;
            if(take=="furnace")frame(spot(449.2f+u*3.4f,284),.9f,q,1.47f,1.34f);
            if(take=="vent")frame(spot(445+3*u,277.62f),1.33f,q,1.14f,1.15f);
            if(take=="duel")frame(spot(439+3*u,278+u*11),1.15f+(1-u)*3.6f,(q+me.pos)*.5f,1.05f,1.09f);
            if(take=="ram")frame(spot(451+4*u,281+11*u),.85f,(q+me.pos)*.5f,1.13f,1.34f);
            if(take=="rail")frame(spot(450-8*u,288),1.22f,(q+me.pos)*.5f,1.09f,1.05f);
        });
    }
    void flare(){
        load(spot(197.5f,158.34f),-.025f,2753);
        hollowAt(spot(222.2f,159.01f),take=="venin"?Venin:take=="rush"?Rasp:Halo);
        play([&]{
            auto &a=g.a[beast];
            if(a.hp>0)aimActor(beast,1.24f+.14f*std::sin(n*.09f),.116f);
            else aim(spot(247,160),.74f,.03f);
            in.z=n<112 || n>255;
            in.x=n>84 && n<139 ? 1:n>177 && n<220 ? -1:0;
            in.sprint=n<57;
            in.ads=n>127 && n<267;
            in.fire=a.hp>0 && ((n>91 && n<180) || (n>199 && n<263));
        },[&]{
            if(take=="sky")frame(spot(214+u*3,155.1f),.45f,g.a[beast].pos,1.12f,1.63f);
        });
    }
    void exitRun(){
        load(spot(831.82f,95.3f),-pi/2,3456);
        auto end=world(g.bits).exits[2];
        play([&]{
            Vec q=spot(831.81f,75.33f);
            const bool turn=me.pos.x< -275+77.25f;
            float distance=dist(me.pos,end);
            if(distance>1.02f && !p.portal.ticks){
                aim(turn?end:q,turn?1.35f:1.71f,.27f,.09f);
                in.z=!turn || in.yaw>-.75f;
                in.sprint=distance>2.5f;
            }else{
                aim(spot(831.8f,75.56f),1.54f,.087f,.078f);
                if(n>401)in.ads=n<476;
            }
        },[&]{
            if(take=="ferry")frame(spot(833.32f,74.65f),1.21f,me.pos,1.28f,1.25f);
        });
    }
    void closing(){
        load(spot(210,157),0.f,387);
        play([&]{in.z=1;},[&]{
            const float t=.86f*u+.14f*ease(u);
            if(take=="reflex")
                frame(spot(202-10*t,161-t*3),.26f+.6f*t,spot(225,160),4.14f+1.5f*t,1.27f);
            else if(take=="moon")
                frame(spot(197-9*t,160-1.48f*t),8.68f+2.4f*t,spot(242,175-3*t),21.4f+t*4.22f,1.46f);
            else frame(spot(197-9*t,159.8f-1.66f*t),2.f+2.9f*t,spot(234,167),9.3f+t*4.94f,1.24f);
        },false);
    }
    void works(){
        load(spot(438,282.4f),0,1520);
        play([&]{in.z=1;in.sprint=1;},[&]{
            float t=.54f*u+.46f*ease(u);
            if(take=="mill")
                frame(spot(470-32*t,307-18.6f*t),7.4f+7.3f*std::sin(t*pi),spot(433+13*t,277),3.f+4.3f*(1-t),1.17f);
            if(take=="steel")
                frame(spot(478-33*t,281.52f),2.56f+13.7f*(1-t)*(1-t),spot(441-t*21,281.12f),1.26f,1.15f);
        });
    }
