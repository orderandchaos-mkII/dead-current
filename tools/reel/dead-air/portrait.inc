// A second camera aperture, edit and text layout for handheld viewing.
void Screen::portrait(int f){
    bool bench=e.lens=="parts";
    auto s=a.source(e,!bench);
    timing(s,e);
    if(bench){
        paint(ink);
        glow(520,922,850,0x194e66,.92f);
        glow(264,1218,730,0x682353,.54f);
        for(int q=0;q<16;q++)line(q*86-11*t,0,q*86-132-11*t,1920,2,mint,.082f);
        for(int q=0;q<24;q++)line(0,q*86+t*12,1080,q*86+t*12,2,mint,.088f);
        circ(540,906,429,mint,.25f,2);
        for(int q=0;q<96;q++){
            float ang=(q+t*8)*pi/48,u=cos(ang),v=sin(ang);
            float r=q%4==0?454:439;
            line(540+429*u,906+429*v,540+r*u,906+r*v,2.5f,mint,.51f);
        }
        float w=1752-182*t;
        Scoped state(c);
        cairo_translate(c,540,892);cairo_rotate(c,-.17+.16*t);
        image(s,-.5f*w,-w*9/32,w);
    }else if(f>=360){
        // Put the disc over the two-deck title and keep the link above feed controls.
        paint(ink);
        image(s,0,-216,1080);
        grad(0,404,0,1770,{{0,ink,0},{.44f,ink,.61f},{.84f,ink,.93f},{1,ink,1}});
    }else image(s,0,0,1080);
    grad(0,0,0,1920,{{0,ink,.36f},{.22f,ink,0},{.68f,ink,0},{1,ink,.64f}});
    if(f<75){
        grad(0,1114,0,1756,{{0,ink,0},{.5f,ink,.74f},{1,ink,.81f}});
        block("DEAD CURRENT",522,201,82,paper,.5f,791,true);
        text("FIRST-PERSON EXTRACTION HORROR",520,1413,42,paper,.5f,3.5f,1,1,866);
        signal(f,204,1489,626,47,mint,62);
    }
    if(f>=90&&f<171){
        // Keep the two time cards on the same axis across the cut to the door.
        grad(0,0,0,822,{{0,ink,.97f},{.42f,ink,.75f},{1,ink,0}});
        Scoped state(c);cairo_translate(c,517,355);cairo_rotate(c,-.056);
        block("20 MINUTES",-215*(1-out((f-89)/7.f)),-93,124,paper,.5f,846);
        if(f>=113)block("TWO WAYS OUT",190*(1-out((f-113)/7.f)),58,117,mint,.5f,915);
    }
    if(f>=357&&f<360)paint(ink,smooth(f,356,359));
    if(f>=360){
        int j=f-360;
        float k=out(j/6.f),p=out((j-6)/7.f);
        {
            Scoped state(c);
            cairo_translate(c,515,640);
            float z=1+.081f*(1-k)+.00031f*j;
            cairo_scale(c,z,z);cairo_rotate(c,-.046f);
            block("DEAD",0,0,167,paper,.5f,662,true);
            block("CURRENT",0,191,161,paper,.5f,856,true);
        }
        text("FIRST-PERSON EXTRACTION HORROR",521,1111,38,mint,.5f,3,1,k,913);
        if(p>0){
            Scoped state(c);
            cairo_translate(c,519,1273+65*(1-p));
            cairo_push_group(c);
            poly({{-370,-56},{397,-56},{370,56},{-397,56}},pink);
            block("PLAY THE SOLO DEMO",0,-27,53,ink,.5f,686,false,false);
            size_t split=link.find('/');
            text(link.substr(0,split),0,146,48,paper,.5f,0,1,1,868);
            text(link.substr(split),0,203,48,paper,.5f,0,1,1,868);
            cairo_pop_group_to_source(c);cairo_paint_with_alpha(c,p);
        }
        if(f>443)paint(ink,smooth(f,443,449));
    }
    if(f==1||f==36||f==90||f==276||f==360)tear(.46f);
    check(cairo_status(c)==CAIRO_STATUS_SUCCESS,cairo_status_to_string(cairo_status(c)));
}
