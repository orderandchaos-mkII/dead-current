// At full scale these two endpoints register on the firing aperture and the flare.
void Camera::beam(float s) {
    hold("twins");
    float on=smooth(s,1.44f,1.7f);
    if(on<=0)return;
    V nozzle{931,557},target{1520,398};
    Scoped scope(c);add();
    float power=(.72f+.23f*cosf(41*s))*on;
    halo(nozzle,140*on,cyan,power);
    flint(nozzle,160*on,ice,.88f,.36f);
    V tip=mix(nozzle,target,sat((s-1.62f)*2.2f));
    stroke(nozzle,tip,22,cyan,.21f*power);
    stroke(nozzle,tip,7,cyan,.87f*power);
    stroke(nozzle,tip,2.1f,rag,power);
    for(int i=0;i<36;i++){
        float q=frac(noise.r[305+i]+s*(.82f+noise.r[120+i]));
        V u=mix(nozzle,tip,q)+V{0,(noise.r[368+i]-.5f)*(3+18*q)};
        tapered(u+V{-75,20},u,3,cyan,(1-q)*.92f);
    }
    float f=smooth(s,2.f,3.95f);
    if(f>0) {
        halo(target,f*238,rose,.68f);flint(target,240*f,rag,1,.6f);
        for(int i=0;i<70;i++){
            V dir=unit(i*3.888f);
            float life=frac(s*1.61f+noise.r[5500+i]);
            V v=target+dir*(life*f*490);
            tapered(v,v+dir*(65*f),3,rag,power*(1-life));
        }
    }
}

// Particle tracks use curved paths, in depth, with one very low deflection outlier.
void Camera::collision(float s) {
    paint(black);
    V m{965,513};
    float u=s-1.32f, rush=smooth(u,-1.31f,0), a=smooth(u,0,2.58f);
    stars(s,1+sq(rush)*.32f);
    V hit{m.x+43*a,m.y-39*a};
    float r=(11+79*a)*smooth(u,-.1f,.2f);
    for(int i=0;i<2;i++){
        float sign=i?1:-1;
        V front=m+V{sign*820,-sign*217}*(1-rush);
        int colour=i?rose:cyan;
        float fade=smooth(u,.66f,-.01f);
        if(fade<=0)continue;
        halo(front,330,colour,.42f*fade);
        for(int j=0;j<172;j++){
            float z=.08f+noise.r[1200+i*172+j];
            float dist=frac(noise.r[3600+j]+s*z*1.8f);
            float displace=sign*dist*1600;
            V v=front+V{displace,-.265f*displace+(noise.r[j+11]-.5f)*(55+dist*710)*(1.1f-z*.53f)};
            tapered(v+V{sign*380,-sign*100},v,2+6*sq(z),j%3?colour:rag,fade*(1-dist)*z);
        }
        stroke(front,front+V{sign*910,-sign*241},10,colour,fade);
        stroke(front,front+V{sign*910,-sign*241},3,rag,fade);
        disc(front,24,rag,fade);
        flint(front,168,rag,fade,.52f);
    }
    if(u<0)return;
    float pulse=expf(-u*6);
    halo(m,740,rose,.31f+pulse*.55f);
    {
        Scoped state(c);
        // A family of secondary orbits. Integrate elapsed time along the arcs.
        for(int i=0;i<320;i++){
            int col=i%6==0?ice:i%3?rose:rag;
            float z=.3f+1.4f*noise.r[800+i];
            float spd=430+1920*noise.r[6012+i], start=2*pi*noise.r[9511+i];
            float q=(noise.r[489+i]-.5f)*5;
            float age=u-noise.r[127+i]*.21f;
            if(age<=0)continue;
            float life=min(1.f,age*.98f);
            auto trail=[&](float el){
                float turn=el*q;
                // The same tangent is shared by the low and high curvature limits.
                float dist=el*spd*z*(abs(turn)<.001f?1.f:sinf(turn)/turn);
                return m+unit(start+turn)*dist;
            };
            P p;
            for(int j=0;j<=24;j++)p.push_back(trail(age-life*(1-j/24.f)*.88f));
            V v=p.back();
            float opacity=.14f+.86f*noise.r[112+i];
            pathLine(p,1+.91f*z,col,opacity*sat(1.1f-age*.4f));
            disc(v,z*2.4f,rag,opacity);
        }
    }
    for(int i=0;i<180;i++){
        float q=frac(noise.r[10103+i]+s*.45f);
        float size=(r+490*(1-q))*(1+.18f*sinf(i));
        float w=noise.r[137+i]*6;
        float a=2*pi*(noise.r[1829+i]+.22f*q*q);
        tapered(hit+unit(a-.07f)*size,hit+unit(a)*(size-14-(1-q)*75),w,rag,sat(q-.12f)*.65f);
    }
    float out=smooth(u,0,.6f);
    disc(hit,r*1.06f,rag,out);
    disc(hit,r,0x010104);
    if(r>10)disc(hit,r+9,rose,.84f,3);
    paint(rag,.69f*pulse);
    flint(m,pulse*1670,rag,pulse);
}

// Reconstructed telemetry. The lines are tracking solutions, independent of beam hits.
void Camera::tracking(float pos){
    paint(black);
    float k=sat(pos/4.52f);
    bool off=pos>=1.25f;
    const float l=200,r=1708,top=266,bottom=786;
    // A CRT inset in a cast instrument case.
    for(int i=0;i<3;i++){
        float x=78-16*i,y=52-15*i;
        rect(x,y,1920-2*x,3,blue);
        rect(x,1080-y,1920-2*x,3,blue);
        rect(x,y,3,1080-2*y,teal,.65f);rect(1920-x,y,3,1080-2*y,teal,.65f);
    }
    for(float x:{39.f,1881.f})for(float y:{25.f,1055.f}){
        disc({x,y},13,night);disc({x,y},10,teal);line(x-6,y+5,x+6,y-5,4,black);
    }
    {
        Scoped view(c);
        cairo_rectangle(c,98,66,1724,948);cairo_clip(c);
        paint(0x031421);
        glow(916,575,986,0x054758,.62f);
        for(int i=0;i<=32;i++){
            float x=l+(r-l)*i/32;
            line(x,top,x,bottom,1.7f,cyan,i%4?.14f:.35f);
            line(x,bottom,x,bottom+(i%4?9:16),3,cyan,.45f);
        }
        for(int j=0;j<13;j++)line(l,top+(bottom-top)*j/12,r,top+(bottom-top)*j/12,1.6f,cyan,j%3?.14f:.34f);
        for(int i=0;i<680;i++)rect(131+noise.r[i]*1655,87+noise.r[692+i]*909,1.5f,2.3f,ice,.27f);
        letter("P / 01     PROBE TRACKS",175,167,ice,39);
        letter("LAB    02",1740,167,teal,40,4,1);
        line(175,207,1745,207,3,cyan,.74f);
        float shut=l+(r-l)*1.25f/4.52f;
        if(off){
            line(shut,top-22,shut,bottom+11,3.7f,rose);
            rect(shut+10,top+12,258,54,raspberry);
            letter("BEAM OFF",shut+33,top+53,rag,39);
        }
        for(int j=0;j<2;j++){
            int col=j?cyan:ice;
            P pts;
            float origin=j?687:358;
            for(int i=0;i<=int(k*636);i++){
                float u=i/636.f;
                float drift=sq(sat((u-.25f)/.75f));
                pts.push_back({l+(r-l)*u,lerp(origin,522,drift)+(1-u)*(noise.r[3300+i+973*j]-.5f)*4});
            }
            V v=pts.back();
            if(k>.1f)letter(j?"B":"A",l-39,origin+11,ice,33);
            pathLine(pts,16,col,.12f);pathLine(pts,5.5f,col);
            halo(v,77,col,.52f);
            disc(v,9,rag);
            flint(v,27,ice);
        }
        if(k>.97f)disc({r,522},31,rose,1,4);
        letter("HITS / S",187,931,cyan,43,2);
        letter(off?"0000":to_string(1974+int(3140*rand01(frameNo/2))),484,935,off?rag:ice,65,7);
        float mass=powf(10,2+6*k*k);
        char msg[45];snprintf(msg,sizeof(msg),"%09d",int(mass));
        letter("REL. MASS",916,931,cyan,43,2);
        if(off)rect(1232,863,484,96,raspberry,.83f);
        letter(msg,1693,935,off?rag:ice,65,7,1);
        float v=fmodf(pos*234,1240);
        grad(0,v-110,0,v+110,{{0,ice,0},{.5f,cyan,.1f},{1,ice,0}});
        for(int y=65;y<1014;y+=5)rect(94,y,1750,1,black,.49f);
    }
}
