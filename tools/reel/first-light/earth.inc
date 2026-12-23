// A textured globe. All openings are fixed to a latitude and longitude. The
// travelling light and slower particles are separate events on the same shot.
void Camera::earth(float s) {
    auto map=lib.plate("bluemarble-2048");
    const auto *rgb=(const uint32_t*)bytes(map);
    const int row=cairo_image_surface_get_stride(map.get())/4;
    const float push=smooth(s,3.24f,5.22f);
    float u=sat(s/5.f);
    float radius=(353+168*u)/(1.01f-.94f*sq(push));
    V centre{lerp(1168,958,u),lerp(559,524,u)};
    constexpr float north=.931f,east=-.042f;
    float lat=lerp(.37f+.064f*u,north,push);
    float lon=lerp(-.64f+.46f*u,east,push);
    const float ca=cosf(lat),sa=sinf(lat),cb=cosf(lon),sb=sinf(lon);
    auto model=[&](XYZ v){
        float z=v.z*ca+v.y*sa;
        return XYZ{v.x*cb+z*sb,v.y*ca-v.z*sa,z*cb-v.x*sb};
    };
    auto view=[&](XYZ v){return pitch(yaw(v,-lon),-lat);};
    XYZ sunlight=normal({-.94f,-.59f,-.17f});
    paint(0x04050b);
    stars(5+s,1+.02f*radius/400);
    float light=smooth(s,.53f,.91f);
    float wave=(s-.48f)*2420-375;
    float glare=expf(-sq((s-1.02f)/.224f));
    scan([&](float x,float y,int sky){
        float X=(x-centre.x)/radius,Y=(y-centre.y)/radius;
        float d2=X*X+Y*Y;
        float f=sat((wave-x-.115f*y)/290+.5f);
        float ray=abs(wave-x-.115f*y);
        float grit=noise.r[(int(x)&511)+512*(int(y)&511)];
        if(d2>1.32f)return sky;
        float rim=(sqrtf(d2)-1)*radius;
        float a=sat(.41f-.49f*X-.28f*Y);
        if(d2>1){
            float k=sat(1-rim/52);
            float o=sq(k)*a;
            if(rim<2+grit*3)return blend(cyan,rag,f);
            return blend(sky,f>.3f?rose:cyan,o);
        }
        float Z=sqrtf(max(.000001f,1-d2));
        XYZ p=model({X,Y,Z});
        float mapx=atan2f(p.x,p.z)/pi,my=asinf(clamp(p.y,-1.f,1.f))/pi;
        float tx=(1+mapx)*1024, ty=clamp(1024*(.5f+my),0.f,1022.99f);
        int i=int(tx)&2047,j=int(ty),r=(i+1)&2047;
        int px=blend(blend(rgb[j*row+i]&0xffffff,rgb[j*row+r]&0xffffff,frac(tx)),
                     blend(rgb[(j+1)*row+i]&0xffffff,rgb[(j+1)*row+r]&0xffffff,frac(tx)),frac(ty));
        int red=px>>16&255,g=px>>8&255,b=px&255;
        bool coast=b>red*1.18f && b>g*1.05f;
        float shade=sat(dot({X,Y,Z},sunlight)*.79f+.38f);
        float back=smooth(Z,.6f,.035f)*a;
        float bright=.4f*(1-Z)+shade*.85f;
        // Curl the cloud texture in spherical space to avoid a seam at the meridian.
        float q=p.x*12+p.z*7,m=p.y*23+p.z*2;
        float gust=noise.at(q,m*.4f);
        float clouds=noise.field(q*1.85f+4*gust+s*.07f,m*2.2f+7*gust-.5f*s);
        clouds+=.094f*(noise.at(5*q,5*m)-.5f);
        int col=coast?0x061224:0x0c4855;
        int tint=coast?0x0a597a:0x36dbe7;
        float relief=sat((red+g)/254.f);
        if(!coast&&red+g>293)tint=0xfbe9d7;
        float tone=bright*(.61f+.36f*relief)+grit*.155f;
        if(coast)col=blend(0x000712,tint,tone);
        else col=blend(0x092437,tint,tone);
        if((clouds>.611f||red+g+b>639)&&bright>.1f){
            float v=(clouds-.59f)*4+.25f*grit;
            col=blend(col,bright>.77f?rag:ice,v*.94f*bright);
        }
        if(f>0&&shade>.32f && (clouds>.55f||!coast))
            col=blend(col,rag,sat(shade-.32f)*f*.69f);
        if(f>0&&Z<.43f)col=blend(col,rose,back*.66f*f);
        if(Z<.36f)col=blend(col,cyan,back*sat(.84f-f*.41f));
        if(!coast && tone<.41f && relief>.23f && relief<.61f && grit>.981f)
            col=blend(col,rag,.54f);
        if(Z<.13f)col=blend(col,rag,.83f*a);
        if(ray<345)col=blend(col,rose,.5f*sq(1-ray/345));
        return col;
    });
    if(wave>0 &&wave<2550){
        Scoped state(c);add();
        grad(wave-240,0,wave+109,41,{{0,rose,0},{.56f,rose,.36f},{.68f,rag,.18f},{1,rose,0}});
        line(wave,0,wave-124,1080,4,rag,.38f);
    }
    V contact=centre+unit(3.67f)*radius;
    if(radius<1130){
        halo(contact,296,rose,glare*.91f);
        flint(contact,425*(.09f+glare),rag,1,.36f);
    }
    paint(rag,glare*.095f);
    // Markers are projected from world surface coordinates, so they stay in
    // register as the camera swings over the night side. The last one is Kestrel.
    V hero;
    for(int i=0;i<=713;i++){
        bool lead=i==713;
        float theta=2*pi*noise.r[1210+i];
        float h=2*noise.r[130+i]-1;
        XYZ q=view(lead?yaw(pitch({0,0,1},north),east):
            XYZ{sinf(theta)*sqrtf(1-h*h),h,cosf(theta)*sqrtf(1-h*h)});
        if(q.z<.01f)continue;
        V b=centre+V{q.x,q.y}*radius;
        if(lead)hero=b;
        float hit=lead?3.79f:1.92f+.45f*(cosf(theta)*.65f+.74f)+noise.r[2780+i]*1.24f;
        float dt=s-hit;
        if(dt<-.74f)continue;
        float sc=lead?1.33f:.19f+sq(noise.r[4114+i])*.83f;
        float thick=max(.8f,sc*radius*.0075f);
        V dir=V{1,.175f+noise.r[7210+i]*.21f};
        if(dt<.08f && s>1.08f){
            float v=max(0.f,-dt)*2430;
            V cur=b-dir*v;
            V tail=cur-dir*(noise.r[i+501]*294+40);
            tapered(tail,cur,thick*1.5f,rose,sat(.86f-dt*9)*sc);
            stroke(cur-dir*27,cur,thick*.57f,rag,.76f);
            if(thick>1.9f){
                disc(cur,thick*1.42f,rag);
                disc(cur,thick,black);
            }
        }
        if(dt<0)continue;
        if(b.x< -180||b.x>2100||b.y< -180||b.y>1260)continue;
        float flash=expf(-dt*8);
        float len=(5+13*noise.r[788+i])*sc*radius/375;
        float size=len*(.28f+.74f*smooth(dt,0,.14f))*(.69f+.31f*q.z);
        V d=unit(theta+3*h)*size,n=V{-d.y,d.x}*.225f;
        if(lead){
            size=radius*(.021f+.055f*smooth(dt,0,1));
            d=V{.48f,-1.f}*size;
            n=V{1,.48f}*(.22f*size);
        }
        V tip=b+d,base=b-d;
        P path{tip,b+d*.27f+n*.39f,b+n*1.06f,b-d*.31f+n*.68f,base,
               b-d*.31f-n*.9f,b-n*.81f,b+d*.32f-n*.68f};
        if(sc>.63f)halo(b,2.22f*size,rose,.25f+flash*.49f);
        poly(path,black);
        pathLine(path,max(1.45f,thick*.87f),rose,.99f,true);
        stroke(base,b-n,max(.8f,.48f*thick),rag,.93f);
        if(size>14)stroke(b+n*.3f,b+d*.48f,max(.7f,.33f*thick),cyan,.86f);
        if(flash>.035f)flint(b,size*(1.2f+flash*3),rag,flash,.62f);
    }
    if(s>3.6f){
        float life=smooth(s,3.68f,4.94f);
        halo(hero,radius*.126f,rose,.44f*life);
        flint(hero,92,rag,life*(1-.66f*life),.56f);
    }
    if(light>0 && s<3.74f){
        for(int j=0;j<62;j++){
            float life=s-1.25f-noise.r[7112+j]*1.82f;
            if(life<0||life>.8f)continue;
            V pos{-396+life*(3100+noise.r[501+j]*3900),-141+noise.r[2750+j]*965+life*715};
            float w=2+noise.r[97+j]*12;
            tapered(pos-V{617,119},pos,w,rose,.83f);
            disc(pos,w*.68f,rag);
            disc(pos,w*.53f,black);
        }
    }
}
