// Dredge Road. All dimensions are in metres. Streets, rails, window bays,
// tram and wires share one moving pinhole camera. Only the view through the
// split is from another location, drawn through an actual aperture in the road.
void Camera::rainfall(float secs,float sideways,float opacity,float strength) {
    for(int j=0;j<int(1470*strength);j++){
        float d=.24f+1.48f*noise.r[21084+j];
        float life=frac(noise.r[18771+j]+secs*(.55f+.39f*d));
        float y=life*1350-157;
        float x=frac(noise.r[29008+j]-secs*.065f*d)*2170-124;
        float near=smooth(y,202,865);
        float dx=(960-x)*sideways*near;
        float dy=(732-y)*sideways*near;
        x+=dx*.49f;y+=dy*.49f;
        float len=d*34;
        stroke({x+len*.27f-dx*.115f,y-len-dy*.115f},{x,y},
               .56f+d*.55f,j%2?ice:rag,opacity*(.15f+.42f*noise.r[j]));
    }
}
void Camera::road(float s){
    float roll=smooth(s,0,6),burn=smooth(s,1.07f,2.75f),sun=smooth(s,1.45f,3.9f);
    float flash=s<1.1f?0.f:expf(-sq((s-1.14f)/.123f));
    float shake=flash+smooth(s,4.9f,5.9f)*.64f;
    V jitter{shake*9*(rand01(frameNo*11)-.5f),shake*15*(rand01(frameNo*57)-.5f)};
    float cx=4.97f-1.71f*roll, cy=7.44f-2.23f*roll,cz=3.37f*roll;
    V vp=V{1312-138*roll,144+129*roll}+jitter;
    float lens=1336+91*roll;
    auto point=[&](float x,float y,float z){
        // Two-point perspective with a small amount of shift, for square verticals.
        return vp+V{x-cx,cy-y}*(lens/max(.45f,z-cz));
    };
    auto scale=[&](float z){return lens/max(.45f,z-cz);};
    auto edge=[&](XYZ a,XYZ b,float sz,int col,float alpha=1.f){
        stroke(point(a.x,a.y,a.z),point(b.x,b.y,b.z),sz,col,alpha);
    };
    auto panel=[&](float x,float y,float z,float w,float h,float d,int col,float a=1.f){
        poly({point(x,y,z),point(x+w,y,z+d),point(x+w,y+h,z+d),point(x,y+h,z)},col,a);
    };
    auto floor=[&](float x,float z,float w,float d,float h,int col,float a=1.f){
        poly({point(x,h,z),point(x+w,h,z),point(x+w,h,z+d),point(x,h,z+d)},col,a);
    };
    auto cable=[&](XYZ a,XYZ b,float sag,float thick,int col){
        P p;
        for(int k=0;k<=19;k++){
            float t=k/19.f;
            p.push_back(point(lerp(a.x,b.x,t),lerp(a.y,b.y,t)-sag*4*t*(1-t),lerp(a.z,b.z,t)));
        }
        pathLine(p,thick,col);
    };
    paint(night);
    grad(0,0,0,360,{{0,night,1},{.4f,0x074155,1},{1,black,1}});
    for(int j=0;j<109;j++){
        float x=rand01(890+j)*1920,h=rand01(5*j)*158;
        rect(x,vp.y-h,67,h+10,0x07151e);
        if(j%8==0){
            rect(x+21,vp.y-h-177,6,179,black);
            disc({x+23,vp.y-h-176},3,rose);
        }
    }
    floor(-17,cz+.3f,34,161,0,black);
    // Wet ground. Irregular neon streaks and small splashes run along the road.
    for(int j=0;j<4200;j++){
        float z=cz+6+sq(noise.r[7000+j])*62;
        float x=noise.r[14000+j]*10-4;
        V a=point(x,.02f,z);
        if(a.x<-60||a.x>1980||a.y>1090)continue;
        float m=noise.r[2000+j],t=sin(3.1f*x+z*.09f);
        int col=t>.83f?rose:t<-.69f?cyan:0x6b7e9b;
        stroke(a,a+V{(m+.18f)*.28f*scale(z),0},1.4f,col,.083f+m*.24f);
        if(j%9==0){
            float v=frac(noise.r[j]+s*(1.61f+m));
            V u{v*scale(z)*.09f,0};
            stroke(a-u,a+u,1,rag,.71f*(1-v));
        }
    }
    for(int sign:{-1,1}){
        float x=sign*4.35f;
        floor(x,cz+2,1.55f*sign,104,.14f,0x14202b);
        panel(x,0,cz+2,0,.14f,104,teal,.53f);
        edge({x,.14f,cz+3},{x,.14f,92},2,ice,.71f);
        for(int j=0;j<77;j++){
            float z=7+j*1.48f;
            edge({x,.153f,z},{x+1.6f*sign,.153f,z},2,black);
        }
        for(float x:{sign*.78f}){
            floor(x,cz+2,.065f,127,.017f,0x737882);
            floor(x+.065f,cz+2,.035f,127,.017f,night);
            edge({x,.02f,cz+3},{x,.02f,96},2.7f,rag,.74f);
            edge({x+.11f,.02f,cz+3},{x+.11f,.02f,93},3,cyan,.24f);
        }
    }
    // Rows of brick dwellings. Individual sash lights and service pipes.
    for(int j=15;j>=-1;j--)for(int side:{-1,1}){
        float z=4.7f+6*j,x=side*5.89f;
        int seed=802+j*163+side*457;
        int stories=3+int(rand01(seed*7)>.57f);
        V a=point(x,0,z),b=point(x,0,z+6);
        if((a.x<0&&b.x<0)||(a.x>1920&&b.x>1920))continue;
        int masonry=j%2==0?0x141c2a:0x10141f;
        panel(x,.15f,z,0,stories*3.2f+.56f,6,masonry);
        for(int row=0;row<62;row++){
            float y=.21f*row;
            if(y>stories*3.2f+.5f)break;
            edge({x,y,z},{x,y,z+6},.94f,black,.76f);
            for(int col=0;col<8;col++){
                float at=z+col*.74f+row%2*.37f;
                edge({x,y,at},{x,y+.21f,at},.76f,black,.77f);
                if(rand01(seed*31+row*8+col)>.91f)
                    edge({x,y,at},{x,y,at+.56f},1.32f,ice,.27f);
            }
        }
        for(int i=0;i<stories;i++){
            float h=.23f+i*3.2f;
            panel(x,h+2.95f,z,0,.26f,6,black);
            edge({x,h+3.16f,z},{x,h+3.16f,z+6},1.79f,teal);
            for(int m=0;m<3;m++){
                float at=z+.53f+m*1.9f;
                int r=seed+17*i+53*m;
                bool door=i==0&&m==0;
                float y=door?.2f:h+.67f;
                float high=door?2.58f:1.69f;
                panel(x,y-.08f,at-.11f,0,high+.2f,1.34f,0x3f4853);
                panel(x,y,at,0,high,1.12f,black);
                if(door){
                    for(int m=0;m<2;m++)panel(x,y+.19f+1.08f*m,at+.11f,0,.98f,.89f,night);
                    edge({x,1.28f,at+.07f},{x,1.28f,at+.28f},3.1f,rag);
                    panel(x,y+2.11f,at+.11f,0,.34f,.89f,rose,.78f);
                    continue;
                }
                bool lit=rand01(r)>.71f;
                int tint=rand01(r*5)>.47f?rose:cyan;
                if(lit){
                    panel(x,y+.06f,at+.06f,0,high-.12f,1,tint);
                    panel(x,y+1.28f,at+.06f,0,.32f,1,rag,.58f);
                    for(int k=0;k<12;k++){
                        float u=rand01(k*53+r);
                        panel(x,y+.06f,at+.063f+k*.081f,0,1.57f,.032f,black,.41f*u);
                    }
                    V lamp=point(x,y+.9f,at+.61f);
                    halo(lamp,scale(at+1)*1.24f,tint,.2f);
                    if(rand01(r*5+13)>.91f&&i>0){
                        float u=at+.29f+.37f*rand01(7*r);
                        float ht=.92f+.19f*rand01(r+713);
                        V h=point(x,y+ht,u);
                        disc(h,.139f*scale(u),black);
                        P torso{point(x,y,u-.24f),point(x,y+ht-.29f,u-.23f),point(x,y+ht-.168f,u-.075f),
                            point(x,y+ht-.034f,u),point(x,y+ht-.17f,u+.065f),point(x,y+ht-.22f,u+.17f),point(x,y,u+.27f)};
                        poly(torso,black);
                    }
                }else{
                    panel(x,y+.07f,at+.08f,0,1.55f,.95f,0x081523);
                    edge({x,y+1.6f,at+.08f},{x,y+.1f,at+.08f},1.65f,cyan,.45f);
                }
                panel(x,y,at+.53f,0,high,.058f,black);
                for(int k=1;k<=2;k++)panel(x,y+k*.56f,at,0,.05f,1.13f,black);
                panel(x,y-.13f,at-.115f,0,.11f,1.39f,black);
                edge({x,y-.04f,at-.115f},{x,y-.04f,at+1.27f},2,rag,.84f);
            }
        }
        for(int m=0;m<2;m++){
            float at=z+5.72f+.18f*m;
            edge({x,0,at},{x,13,at},.113f*scale(at),black);
            edge({x,0,at+.022f},{x,13,at+.022f},1.29f,ice,.68f);
        }
        for(int k=0;k<2;k++)
            cable({x,6.54f+k*.1f,z},{x,6.6f+k*.08f,z+6},.63f+.22f*k,3,black);
    }
    // Lamps reflected in rain, shutters and tram power supports.
    for(int i=6;i>=0;i--){
        float z=12.4f+i*13;
        for(int side:{-1,1}){
            float x=4.6f*side,dx=-side*1.68f;
            float w=scale(z);
            edge({x,0,z},{x,7.55f,z},.13f*w,black);
            edge({x+.034f,.16f,z},{x+.034f,7.49f,z},2,ice,.78f);
            edge({x,.15f,z},{x,1.33f,z},.23f*w,black);
            edge({x,5.64f,z},{x+dx,6.34f,z},.044f*w,black);
            edge({x,6.37f,z},{x+dx,6.37f,z},.089f*w,black);
            for(int j=1;j<9;j++)edge({x-.075f,j*.81f,z},{x+.075f,j*.81f,z},.035f*w,teal);
            edge({x+dx,6.42f,z},{x+dx,5.88f,z},.067f*w,black);
            V q=point(x+dx,5.79f,z);
            int col=side<0?rose:cyan;
            disc(q,w*.161f,rag);
            poly({q+V{-.41f,-.01f}*w,q+V{-.1f,-.25f}*w,q+V{.1f,-.25f}*w,q+V{.41f,-.01f}*w},black);
            stroke(q-V{.39f*w,0},q+V{.39f*w,0},.027f*w,col);
            halo(q,1.18f*w,col,.62f);
            flint(q,w*.54f,rag,.91f,.28f);
            V ref=point(x+dx,0,z);
            for(int k=0;k<75;k++){
                float p=noise.r[k+95];
                V at=mix(ref,vp,.45f*(p-.8f));
                float len=w*noise.r[k+716]*.26f;
                stroke(at-V{len,0},at+V{len,0},1.4f,col,.71f*noise.r[k+11]);
            }
        }
    }
    // A late-seventies hatchback on the kerb. The same car is tossed into
    // the air two shots later. The roof catches the hot street lamp.
    {
        float z=17.5f,x=-4.26f,w=1.51f;
        const int metal=0x957a81;
        floor(x-.31f,z-.6f,w+.77f,4.3f,.006f,black,.77f);
        panel(x,.19f,z,w,.66f,0,metal);
        panel(x+w,.19f,z,0,.66f,3.48f,0x503644);
        floor(x,z,w,.87f,.85f,0xefe1d7);
        auto sheet=[&](XYZ a,XYZ b,XYZ d,XYZ e,int col){
            P q{point(a.x,a.y,a.z),point(b.x,b.y,b.z),point(d.x,d.y,d.z),point(e.x,e.y,e.z)};
            poly(q,col);pathLine(q,2,black,1,true);
        };
        sheet({x,.85f,z+.87f},{x+.15f,1.43f,z+1.45f},{x+w-.15f,1.43f,z+1.45f},{x+w,.85f,z+.87f},night);
        sheet({x+w,.85f,z+.87f},{x+w-.15f,1.43f,z+1.45f},{x+w-.15f,1.43f,z+2.99f},{x+w,.85f,z+3.48f},black);
        for(float a:{1.45f,2.26f,2.99f})
            edge({x+w,.86f,z+a},{x+w-.15f,1.43f,z+a},3,rag,.79f);
        floor(x+.15f,z+1.45f,w-.3f,1.54f,1.43f,rag);
        edge({x,.85f,z+.87f},{x+w,.85f,z+.87f},3,rose);
        edge({x+w,.85f,z},{x+w,.85f,z+3.48f},2,rag);
        edge({x+.35f,.87f,z+.9f},{x+.81f,1.4f,z+1.45f},4,ice,.66f);
        panel(x,.26f,z,w,.46f,0,black);
        panel(x-.072f,.24f,z-.022f,w+.144f,.077f,0,rag);
        for(int i=0;i<4;i++)panel(x+.31f,.41f+i*.062f,z,.9f,.019f,0,0x887187);
        for(float u:{x+.18f,x+w-.18f}){
            disc(point(u,.54f,z),.116f*scale(z),rag);
            disc(point(u,.54f,z),.071f*scale(z),0x675560);
        }
        for(float u:{z+.64f,z+2.84f}){
            V v=point(x+w,.295f,u);
            disc(v,.295f*scale(u),black);disc(v,.165f*scale(u),metal);disc(v,.12f*scale(u),night);
            disc(v,.079f*scale(u),rag);
        }
        panel(x+w,.58f,z+1.96f,0,.068f,.22f,rag);
    }
    V strike=point(0,0,16);
    if(s>.49f&&s<1.19f){
        float u=sat((s-.49f)/.61f);
        V at=mix({234,-91},strike,sq(u));
        tapered(at-V{422,320},at,29,rose);
        tapered(at-V{210,159},at,9,rag);
        halo(at,101,rose,.8f);disc(at,12,rag);disc(at,8,black);
    }
    if(s>1.05f){
        float travel=smooth(s,1.05f,2.38f);
        auto left=[&](float u,int sign){
            float z=16+travel*(lerp(35.2f,6.9f,u)-16);
            float bulk=(2.51f*sun+.113f*burn)*powf(max(0.f,sinf(pi*u)),.65f);
            float chop=(noise.field(u*34,s*.42f+sign*61)-.5f)*.44f;
            float zig=(noise.at(u*51,1)-.5f)*.21f;
            float x=(.07f+bulk+chop*sun)*sign+zig;
            return point(x,0,z);
        };
        P path;
        for(int sign:{-1,1})for(int k=0;k<=170;k++){
            path.push_back(left(sign<0?k/170.f:1-k/170.f,sign));
        }
        for(int k=0;k<71;k++){
            float p=noise.r[k+1101];
            int side=k%2?1:-1;
            V pos=left(p,side),v{(.08f+p)*side,-.83f+p};
            int col=k%4?rose:rag;
            float tip=burn*noise.r[k+7111]*214;
            V mid=pos+v*(tip*.46f);
            tapered(mid+v*tip+V{0,31*p},mid,1.64f,col,.95f);
            stroke(pos,mid,2.5f,col,.74f);
        }
        pathLine(path,54,rose,.16f,true);
        pathLine(path,21,rose,.49f,true);
        if(burn>.02f){
            Scoped cut(c);clip(path);
            cairo_translate(c,-21*roll,142+37*roll);
            // Looking straight down on to a summer skyline.
            paint(0xfff3dc);
            grad(0,212,0,809,{{0,cyan,1},{.24f,0x7beefb,1},{.47f,rag,1},{1,rag,1}});
            for(int j=0;j<92;j++){
                float x=530+rand01(271+j)*964;
                float y=360+63*noise.r[87+j]+33*sinf(j);
                disc({x,y},57*noise.r[93+j],rag,.87f);
            }
            for(int j=0;j<127;j++){
                float x=421+j*9;
                float h=noise.r[822+j]*59;
                rect(x,505-h,19,h+39,teal,.91f);
                if(j%17==1)rect(x,408,6,110,teal);
            }
            rect(461,529,1160,62,rag);
            for(int i=0;i<27;i++)rect(501+rand01(i)*500,538+i*1.92f,376,1,teal,.62f);
            for(int j=0;j<8;j++){
                float x=236+152*j-14*s;
                float y=667+29*sinf(j*.65f);
                rect(x,y,171,581,rag);
                rect(x,y,6,411,teal);
                rect(x,y-74,148,77,night);
                for(int k=0;k<21;k++)line(x,y-66+k*3,x+146,y-71+k*3,1,ice,.81f);
                rect(x+118,y-127,22,88,rag);rect(x+113,y-133,32,9,black);
                for(int k=0;k<3;k++)for(int m=0;m<4;m++){
                    float u=x+k*47+14,v=y+21+m*84;
                    rect(u,v,31,54,night);
                    rect(u+3,v+3,23,42,teal);
                    rect(u+13,v,3,54,rag);rect(u,v+23,30,3,rag);
                }
            }
            for(int j=0;j<1820;j++){
                int group=j%5;
                int tint=j%2==0?teal:(j%3==0?0x35a899:0x005971);
                V v{510+227.f*group+170*rand01(j+283),862-128*rand01(j)+29*sinf(group)};
                disc(v,18*rand01(j+1800),tint,.88f);
            }
            // Laundry visible before the tram obscures it. Each sheet is pinned
            // at its two top corners. Only the unsupported part catches the wind.
            auto washing=[](float x){return 737-59*sq((x-960)/340);};
            for(int k=0;k<30;k++){
                float x=451+33*k;
                line(x,washing(x),x+33,washing(x+33),3,black);
            }
            for(int j=0;j<10;j++){
                float x=458+95*j,y=washing(x);
                float wave=14*sinf(s*8+j);
                P sheet{{x,y},{x+82,washing(x+82)},{x+72+wave,y+109},{x+48+wave,y+90},{x+wave,y+103}};
                poly(sheet,j==5?rose:0xfffcf3);
                pathLine(sheet,1.6f,night,.88f,true);
                stroke({x+18,y},{x+17+wave,y+97},2,teal,.76f);
            }
        }
        pathLine(path,6+4*burn,rose,.97f,true);
        pathLine(path,2.8f,rag,.93f,true);
        for(int k=0;k<85;k++){
            int side=k%2?1:-1;
            float age=s-1.31f-noise.r[1612+k]*1.96f;
            if(age<=0||age>1.52f)continue;
            V p=left(noise.r[4900+k],side)+V{side*(38+74*noise.r[k])*age,-(245+141*noise.r[k])*age+335*age*age};
            float r=2+noise.r[k+2001]*16;
            V d=unit(age*6.41f+noise.r[k]*4)*r;
            V n{-d.y*.74f,d.x*.74f};
            poly({p+d,p+n,p-d,p-n*.4f},black);
            stroke(p+d,p+n,2,rose);
        }
    }
    halo(strike,382,rose,flash*.89f);
    flint(strike,flash*607,rag,.94f,.5f);
    paint(rag,flash*.21f);
    #include "carriage.inc"
    // Wires and foreground water hang in front of the tram.
    for(int j=0;j<6;j++){
        float z=8.7f+j*12.1f;
        for(float x:{-.67f,.67f})cable({x,5.7f,z},{x,5.7f,z+12.1f},.41f,1.94f,black);
        cable({-5.89f,6.35f,z},{5.89f,6.35f,z},.65f,1.92f,black);
        edge({-.92f,5.71f,z},{.92f,5.71f,z},4,black);
    }
    rainfall(s,.76f*sun,.83f,1.4f);
}
