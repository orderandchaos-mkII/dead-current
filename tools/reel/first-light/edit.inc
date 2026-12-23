// The artwork is held on its original registration, like a photographed cel.
// Light, rain, print, the scope and all optical effects are separate passes.
void Camera::label(string over,string title,float age,int px,int py){
    if(age<0)return;
    float rise=out(age/.31f),second=out((age-.074f)/.254f);
    float x=px,y=py;
    Scoped scope(c);
    grad(x+339,y+134,x+339,y-401,{{0,black,.73f*rise},{.44f,black,.39f*rise},{1,black,0}});
    grad(0,1080,0,640,{{0,black,rise*.94f},{1,black,0}});
    float w=min(791.f,1810-x);
    float wt=clamp((over.size()*22.f)+54.f,136.f,w);
    rect(x,y-82,rise*wt,53,black,.93f);
    rect(x,y-82,7,rise*53,rose);
    if(rise>.56f)text(over,x+23,y-44,33,ice,0,2,1,rise,wt-36);
    if(second<.01f)return;
    cairo_rectangle(c,x-17,y-26,(w+64)*second,139);cairo_clip(c);
    block(title,x+6,y-6+11*(1-second),86,rag,0,w);
}

void Camera::endcard(float s) {
    paint(black);
    stars(9+s,1.f+.06f*s);
    // A narrow ring, registered to the same radius as the lamp in Eli's eye.
    V mid{963,509};
    float alive=smooth(s,.04f,.69f);
    float r=278+31*alive+21*s;
    for(int j=0;j<1158;j++){
        float v=noise.r[721+j],a=6.283f*v-.22f*s;
        float w=noise.r[5710+j],dw=noise.r[3405+j];
        V start=mid+unit(a)*(r+47*sq(w));
        V tip=mid+unit(a-.31f*dw)*(r+273*sq(w));
        tapered(tip,start,1.f+dw*4.f,j%13?rose:cyan,alive*(.27f+.65f*dw));
    }
    disc(mid,r,0x020205);disc(mid,r,rose,1,8);
    disc(mid,r-2.5f,rag,.94f,2);
    halo(mid+unit(3.4f)*r,174,rose,alive*.89f);
    {
        Scoped scope(c);
        float k=out((s-.1f)/.44f);
        cairo_translate(c,959,539);cairo_rotate(c,-.048f);
        float d=1+.078f*(1-k);
        cairo_scale(c,d,d);
        if(s>.08f){
            block("DEAD",-21-147*(1-k),-225,193,rag,.5f,714,true);
            block("CURRENT",1+147*(1-k),-9,203,rag,.5f,1320,true);
        }
    }
    if(s>.44f){
        rect(678,887,564,65,black);
        letter("F I R S T   L I G H T",960,933,ice,36,2,.5f);
    }
    paint(black,smooth(s,3.27f,3.94f));
}

void Camera::expose(const string &key,float s,bool titles){
    auto lamp=[&](float x,float y,float radius,float power){
        Scoped scope(c);
        add();halo({x,y},radius,rose,power*.46f);
        flint({x,y},radius*power*.53f,rag,power*.77f,.32f);
    };
    auto caption=[&](string line,float x,float y,float w,float start,bool hot=false){
        float show=out((s-start)/.18f);
        if(show<=0)return;
        Scoped scope(c);
        cairo_translate(c,x+28*(1-show),y);
        cairo_rotate(c,-.017f);
        cairo_rectangle(c,-12,-8,(w+38)*show,116);cairo_clip(c);
        poly({{6,5},{w+9,5},{w-1,98},{-7,98}},black);
        poly({{-1,0},{w,0},{w-14,86},{-14,86}},hot?rose:rag);
        text(line,25,61,49,hot?rag:black,0,0,0,1,w-63);
    };
    auto strip=[&](string msg,float alpha,float length){
        rect(113,902,length,80,black,.96f*alpha);
        rect(113,902,9,80,cyan,alpha);
        text(msg,151,959,48,rag,0,0,0,alpha,length-78);
    };
    if(key=="lab"){
        hold("lab");
        float power=.4f+.33f*sinf(4*s);
        lamp(106,205,221,power);lamp(1172,551,100,power);
        // Hill of reflected light retreats through the glass of the oscilloscope.
        {
            Scoped scope(c);
            clip({{1542,125},{1915,-4},{1950,641},{1528,751}});
            float y=frac(.63f*s)*980;
            grad(0,y-36,0,y+7,{{0,cyan,0},{1,ice,.18f}});
            grad(0,y+8,0,y+60,{{0,cyan,.11f},{1,cyan,0}});
        }
        if(titles)label("16 NOV 1980   /   KESTREL PARTICLE LAB","PERIHELION",s-.35f);
        paint(black,1-smooth(s,0,.63f));
    }else if(key=="beam"){
        beam(s);
        if(titles){
            grad(0,1080,0,793,{{0,black,.93f},{1,black,0}});
            strip("One probe fired ions into a solar flare.",smooth(s,.05f,.23f),986);
        }
    }else if(key=="collision"){
        collision(s);
        if(titles&&s>1.38f)strip("The collisions made superheavy particles.",out((s-1.38f)/.17f),1075);
    }else if(key=="tracking"){
        tracking(s);
    }else if(key=="infall"){
        hold("infall");
        lamp(385,289,165,.68f+.17f*cosf(11*s));
        // Loose matter follows both streams towards the point of contact.
        for(int i=0;i<164;i++){
            float q=frac(noise.r[i]+s*(.24f+.31f*noise.r[173+i]));
            V p=i%2?V{1548,66}:V{1475,892};
            V v=cubic(p,i%2?V{1342,282}:V{536,1058},i%2?V{763,91}:V{519,362},{390,287},q);
            v.y+=(noise.r[361+i]-.5f)*147*(1-q);
            tapered(v+V{13.f,(-13.f+26.f*(i%2))},v,4,i%2?ice:rag,.79f);
        }
        if(titles){
            strip("They pulled in matter from other worlds.",smooth(s,.15f,.35f),1044);
        }
    }else if(key=="sun"||key=="jet"){
        sun(s,key=="jet");
        if(key=="jet"&&titles)strip("The black hole spat the particles back out.",smooth(s,.03f,.23f)*smooth(s,3.59f,3.33f),1111);
    }else if(key=="umbra"){
        hold("umbra");
        lamp(531,397,223,.76f+.13f*cosf(7*s));
        if(titles){
            text("17 NOV 1980",960,474,34,ice,.5f,6,1,smooth(s,.21f,.56f));
            text("02:10",960,619,154,rag,.5f,5,1,smooth(s,.29f,.63f));
        }
    }else if(key=="extension"){
        hold("extension");
        float glow=.54f+.31f*cosf(s*6.4f);
        lamp(245,394,226,glow);
        lamp(1110,296,67,glow);
        if(titles)label("NORTH RELAY   /   EXT 09","ELI VENN",s-.1f);
    }else if(key=="eye"){
        hold("eye");
        lamp(851,467,177,.54f+.29f*cosf(s*4.45f));
        if(titles){
            rect(616,707,816,69,black,.94f);
            if(s>.12f)letter("CALLER   /   E. VENN   /   EXT 09",649,754,ice,32,2);
            caption("Get everyone off the ground floor.",626,796,985,.39f);
            caption("You've got eight minutes.",970,892,760,2.13f,true);
        }
    }else if(key=="bells"){
        hold("bells");
        for(int j=0;j<7;j++){
            float x=1206-39*j,y=175+j*137;
            float delay=s-.076f*j;
            if(delay>=0)lamp(x,y,131,.54f+.4f*expf(-delay*3));
        }
        paint(rose,.14f*expf(-s*6));
    }else if(key=="knot"){
        hold("knot");
        lamp(1102,187,118,.5f+.44f*cosf(4.3f*s));
        rainfall(s,0,.6f,1.1f);
    }else if(key=="hold"){
        hold("hold");lamp(503,134,282,.56f+.31f*cosf(s*2.4f));
        // Rain drips off the folded sleeve onto the telephone desk.
        for(int j=0;j<5;j++){
            float age=frac(s*1.75f+noise.r[45+j]);
            V p{1695.f+151*noise.r[457+j],699+age*age*224};
            stroke(p,p+V{0,-16},2.6f,ice,.82f*(1-age));
        }
        if(titles){
            rect(116,863,364,121,black,.96f);
            text("02:17",139,958,96,rag,0,4,1);
            rect(480,863,11,121,rose);
        }
    }else if(key=="earth"){
        earth(s);
        if(titles&&s<2.82f){
            float b=smooth(s,2.82f,2.42f);
            rect(112,882,384,94,black,.84f*b);
            text("02:18",135,955,76,rag,0,3,1,b);
        }
    }else if(key=="road"){
        road(s);
        if(titles&&s<2.12f){
            float b=smooth(s,2.12f,1.84f);
            rect(109,92,594,73,black,b*.98f);
            text("DREDGE ROAD   /   KESTREL",136,141,34,ice,0,1,1,b);
        }
    }else if(key=="tram"){
        hold("tram");rainfall(s+.55f,.3f,.59f,1.25f);lamp(585,860,311,.74f+.19f*sinf(22*s));
        for(int j=0;j<215;j++){
            float q=frac(s*(1.47f+noise.r[j])+.4f*rand01(77*j));
            V v{424+rand01(j)*446+q*275,998+rand01(j)*114-q*207};
            tapered(v,v+V{56,-44},4,rag,.63f*(1-q));
        }
    }else if(key=="passengers"){
        hold("passengers");
        for(int j=0;j<146;j++){
            float u=frac(noise.r[611+j]+s*(.36f+.88f*noise.r[161+j]));
            V v{u*2511-449,69+1214*noise.r[j]-165*u};
            tapered(v,v+V{293,-21},4.3f,j%3?ice:rose,.12f+.24f*noise.r[370+j]);
        }
        float x=frac(s*.91f)*2427-264;
        grad(x-150,18,x+190,103,{{0,rose,0},{.5f,rose,.22f},{1,rose,0}});
    }else if(key=="sea"){
        hold("sea");
        float close=smooth(s,1.63f,2.96f);
        for(int i=0;i<2481;i++){
            float age=frac(noise.r[i]+s*(.41f+noise.r[3715+i]));
            V a{986,577};
            V dir=unit(6.28f*noise.r[6361+i]);
            float size=noise.r[15822+i]*sq(age);
            V v=a+dir*(198+1296*age);
            tapered(v,v+dir*(71*size),1.6f+12*size,rag,(.31f+.52f*noise.r[17+i])*age);
        }
        paint(ice,.31f*expf(-s*12));
        paint(black,close*close);
    }else if(key=="silence"){
        paint(black);
    }else if(key=="highstreet"){
        hold("highstreet");
        rainfall(s,0,.54f,1.06f);
        lamp(1348,104,121,.55f+.3f*cosf(s*3));
        lamp(266,173,365,.43f+.13f*cosf(s*21));
        for(int i=0;i<51;i++){
            float age=frac(noise.r[i]+s*.92f);
            float x=731+noise.r[i+156]*602,y=782+noise.r[i+490]*332;
            float r=age*38;
            Scoped scope(c);cairo_translate(c,x,y);cairo_scale(c,1,.23);
            circ(0,0,r,i%2?cyan:rose,(1-age)*.7f,3);
        }
        if(titles)label("KESTREL   /   NOV 1991","ELEVEN YEARS LATER",s-.42f,821,898);
        paint(black,smooth(s,.51f,0));
    }else if(key=="mara"){
        hold("mara");
        float pulse=.55f+.29f*cosf(s*3.3f);
        lamp(1530,419,139,pulse);
        lamp(911,255,44,pulse*.7f);
        if(titles&&s<2.94f)label("17 NOV 1991   /   02:10","MARA VENN",s-.11f,1120,899);
        if(titles){
            caption("Mara?",1011,730,231,3.03f);
            caption("Why'd you leave me on hold?",966,831,845,3.67f,true);
        }
    }else if(key=="offer"){
        hold("offer");lamp(1844,99,193,.54f+.23f*cosf(s*7));
        if(titles){
            label("MARA VENN   /   140 CR","DEAD AIR",s-.04f,109,786);
            if(s>.41f)caption("Bring me my brother's tape.",118,895,797,.41f);
        }
    }else if(key=="logo")endcard(s);
    else throw runtime_error("Bad negative key "+key);
}
