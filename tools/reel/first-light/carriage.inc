// Three-quarter view of an old single-decker. Its track climbs out of the other
// city, levels off onto our rails and passes the camera at about 24 mph.
if(s>3.79f){
    float z=33.2f-10.65f*(s-3.79f);
    auto base=[&](float at){return -sq(sat((at-14)/21))*5;};
    float k=scale(z);
    float h=base(z)+.018f*sinf(s*48);
    float angle=clamp((base(z+10)-h)/10,-.235f,0.f);
    auto mark=[&](float x,float y,float along){return point(x,h+y+angle*along,z+along);};
    auto box=[&](float x,float y,float along,float w,float r,float d,int col,float opacity=1.f){
        poly({mark(x,y,along),mark(x+w,y,along+d),mark(x+w,y+r,along+d),mark(x,y+r,along)},col,opacity);
    };
    auto onCar=[&](XYZ a,XYZ b,float size,int col,float opacity=1.f){
        stroke(mark(a.x,a.y,a.z),mark(b.x,b.y,b.z),size,col,opacity);
    };
    V lamp=mark(0,1.21f,0);
    float present=smooth(s,3.85f,4.31f);
    if(s<4.38f){
        halo(point(0,0,z),152,rag,smooth(s,3.79f,4.13f));
        flint(point(0,0,z),227*smooth(s,3.79f,4.24f),rag,smooth(s,4.37f,4.18f),.31f);
    }
    if(s>4.02f){
        Scoped carriage(c);
        // The carriage is occluded below the level of the rails, looking
        // through the top of the hole until it clears the lip of the street.
        float bottom=point(0,0,z).y;
        cairo_rectangle(c,-40,-20,2020,bottom+44);cairo_clip(c);
        if(s<4.32f)cairo_push_group(c);
        constexpr int enamel=0x00678e;
        // Underframe, trucks, side.
        box(1,0,0,0,.92f,10,black);
        for(float depth:{1.34f,2.27f,7.55f,8.48f}){
            V v=mark(1.02f,.38f,depth);
            disc(v,.38f*scale(z+depth),black);
            disc(v,.33f*scale(z+depth),teal,.96f,2);
            disc(v,.18f*scale(z+depth),0x252937);
        }
        box(1.18f,.42f,0,0,2.75f,10,rag);
        box(1.18f,.42f,0,0,1.25f,10,enamel);
        box(1.18f,.41f,0,0,.11f,10,black);
        box(1.18f,.52f,0,0,.034f,10,cyan);
        box(1.18f,1.51f,0,0,.038f,10,black);
        // Repeated side windows and regular door posts.
        for(int j=0;j<9;j++){
            float a=.16f+j*1.09f;
            box(1.18f,1.8f,a,0,1.25f,1.01f,black);
            box(1.18f,1.83f,a+.061f,0,1.13f,.9f,raspberry);
            box(1.18f,2.78f,a+.082f,0,.081f,.856f,rose);
            box(1.18f,2.77f,a+.121f,0,.025f,.727f,rag);
            if(j<2){
                box(1.18f,.56f,a,0,1.28f,.05f,black);
                box(1.18f,.56f,a+.94f,0,1.28f,.05f,black);
            }
            for(int i=0;i<3;i++){
                float where=a+.23f+i*.258f;
                float top=2.43f+.134f*rand01(i+j*41);
                V head=mark(1.18f,top,where);
                float size=.138f*scale(z+where);
                disc(head,size,black);
                disc(head+V{size*.63f,.06f*size},size*.46f,black);
                box(1.18f,1.8f,where-.14f,0,top-1.89f,.28f,black);
            }
            onCar({1.18f,1.82f,a+.067f},{1.18f,2.89f,a+.577f},2,rag,.71f);
        }
        // Roof gables and a centrally sprung trolley pole.
        poly({mark(-1.13f,3.17f,0),mark(-1.09f,3.32f,10),mark(1.08f,3.32f,10),mark(1.18f,3.16f,0)},0xb6bdbe);
        for(int j=0;j<16;j++)
            onCar({-1.11f,3.22f,.54f*j},{1.11f,3.22f,.54f*j},.011f*k,night,.57f);
        for(float at:{1.f,5.f,8.f}){
            box(-.48f,3.25f,at,.97f,.16f,0,night);
            box(.49f,3.25f,at,0,.16f,1.34f,black);
            for(int i=0;i<10;i++)box(-.44f+i*.092f,3.26f,at,.021f,.13f,0,rag,.79f);
        }
        V trolley=mark(0,3.36f,2.16f);
        V pole=point(.67f,lerp(2.07f,5.62f,smooth(s,4.11f,5.47f)),z+6);
        stroke(trolley,pole,k*.052f,black);stroke(trolley,pole,k*.018f,rag);
        if(s>5.43f){
            flint(pole,52*rand01(15*frameNo),ice);
            for(int i=0;i<25;i++){
                V q=pole+unit(i*3.62f)*(93*rand01(178*frameNo+i));
                tapered(q,pole,3,rag,noise.r[3*i]);
            }
        }
        // Front cladding, windscreen, driver, lamps and rain.
        P nose;
        for(V p:P{{-1.18f,.45f},{-1.18f,2.88f},{-1.08f,3.14f},{-.82f,3.27f},
                  {-.52f,3.32f},{.52f,3.32f},{.82f,3.27f},{1.08f,3.14f},{1.18f,2.88f},{1.18f,.45f}})
            nose.push_back(mark(p.x,p.y,0));
        poly(nose,rag);pathLine(nose,k*.027f,black,1,true);
        box(-1.18f,.44f,0,2.36f,1.26f,0,enamel);
        for(int j=0;j<83;j++){
            float x=-1.15f+rand01(j+845)*2.3f;
            box(x,.58f,0,.006f+noise.r[384+j]*.01f,.14f+.95f*noise.r[850+j],0,j%3?black:cyan,.47f);
        }
        for(float x:{-1.08f,.04f}){
            box(x,1.78f,0,1.04f,1.14f,0,black);
            box(x+.048f,1.825f,0,.94f,1.003f,0,raspberry);
            box(x+.041f,2.655f,0,.94f,.116f,0,rose);
            box(x+.11f,2.683f,0,.73f,.031f,0,rag);
            for(int j=0;j<3;j++){
                float mid=x+.24f+j*.275f;
                float top=2.31f+.15f*rand01(55+j+int(17*x));
                disc(mark(mid,top,0),.15f*k,black);
                box(mid-.15f,1.8f,0,.3f,top-1.89f,0,black);
            }
            onCar({x+.39f,1.76f,0},{x+.83f,2.51f,0},.026f*k,black);
            onCar({x+.46f,2.28f,0},{x+.96f,2.44f,0},.03f*k,black);
            onCar({x+.066f,1.92f,0},{x+.43f,2.81f,0},.013f*k,rag,.66f);
        }
        box(-.67f,2.969f,0,1.34f,.176f,0,black);
        text("KESTREL",mark(0,2.994f,0).x,mark(0,2.994f,0).y,.133f*k,rag,.5f,.014f*k,1);
        box(-1.23f,.34f,0,2.46f,.27f,0,black);
        box(-1.21f,.54f,0,2.42f,.026f,0,rag);
        for(float x:{-1.f,1.f}){
            disc(mark(x,.83f,0),k*.102f,black);
            disc(mark(x,.83f,0),k*.075f,rag);
        }
        disc(lamp,k*.262f,night);
        disc(lamp,k*.232f,rag);
        disc(lamp,k*.205f,rose);
        disc(lamp,k*.17f,0xffffef);
        halo(lamp,k*.94f,rose,.75f);
        flint(lamp,k*.94f,rag,.93f,.44f);
        if(s<4.32f){
            cairo_pop_group_to_source(c);
            cairo_paint_with_alpha(c,smooth(s,4.03f,4.32f));
        }
    }
    for(int j=0;j<125;j++){
        float a=frac(noise.r[j+32]+s*2.1f);
        float x=(j%2?1:-1)*(.95f+a*noise.r[93+j]);
        float h2=a*noise.r[j+991]*3.8f*(1-a);
        V b=point(x,h2,z+2*a);
        tapered(b,b+V{8*x,6},k*(.009f+a*.013f),j%5?rag:rose,present*(1-a));
    }
}
