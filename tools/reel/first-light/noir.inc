// First Light, alternate cel boards. Full painted frame, film subtitles and
// small optical location titles. The pen-and-ink edit remains separately runnable.
void Camera::noir(const string &key,float s) {
    constexpr int pale=0xeee9da, shadow=0x05090d;
    if(key=="slate"){
        paint(shadow);
        text("FIRST LIGHT",960,567,139,pale,.5f,27);
        text("DEAD CURRENT",960,672,37,0xbd8e70,.5f,10,1);
        return;
    }
    hold("noir/"+(key=="beam"?string("twins"):key));
    if(key=="beam"){
        // Register the optical pass to the nozzle and flare on the new drawing.
        const float on=smooth(s,1.16f,2.06f);
        Scoped scope(c);
        add();
        V source{926,563},tip{1740,302};
        stroke(source,tip,12,0xc7eaff,on*.10f);
        stroke(source,tip,3,pale,on*.67f);
        halo(source,81,0xa6cffa,.45f*on);
        halo(tip,145,0xffd194,.51f*on);
        flint(tip,79*on,pale,.7f,.46f);
    }
    auto place=[&](string top,string line){
        grad(0,1080,0,815,{{0,shadow,.85f},{.58f,shadow,.44f},{1,shadow,0}});
        if(!top.empty())text(top,100,936,31,0xd3b193,0,2.6f,1,.99f,1500);
        text(line,100,997,47,pale,0,1.05f,0,1,1620);
    };
    auto speech=[&](string line){
        grad(0,1080,0,848,{{0,shadow,.80f},{.55f,shadow,.43f},{1,shadow,0}});
        text(line,962,993,53,shadow,.5f,0.f,0,.92f,1630);
        text(line,960,990,53,pale,.5f,0.f,0,1,1630);
    };
    if(key=="lab")place("16 NOVEMBER 1980","Kestrel Particle Lab");
    if(key=="beam")place("PERIHELION","Beam test");
    if(key=="blackout")place("","Both signals lost");
    if(key=="extension")place("17 NOVEMBER 1980    02:10","Eli Venn   /   North Relay   /   Ext. 09");
    if(key=="eye"){
        grad(0,0,0,153,{{0,shadow,.68f},{1,shadow,0}});
        text("CALLER    E. VENN    EXT. 09",99,98,34,pale,0,1.8f,1);
        speech(s<2.25f?"Get everyone off the ground floor.":"You've got eight minutes.");
    }
    if(key=="hold")place("","02:17");
    if(key=="tram")place("17 NOVEMBER 1980    02:18","Dredge Road");
    if(key=="refuge")place("03:18","Kestrel Particle Lab");
    if(key=="proof")place("","Weeks later");
    if(key=="infall")place("PERIHELION","Reconstruction");
    if(key=="broadcast" && s>=.42f)speech("Our experiment caused the Rip.");
    if(key=="chapel")place("FIRST WINTER","Tide Chapel");
    if(key=="foundry")place("1982","Kestrel Particle Lab");
    if(key=="trial")place("LUMEN","Test 01");
    if(key=="null")place("TEAR CLOSED","8 seconds");
    if(key=="cassette")place("PULSE TIMING","Only copy");
    if(key=="highstreet")place("NOVEMBER 1991","Kestrel");
    if(key=="mara"){
        if(s<1.18f)place("","17 November 1991    02:10");
        else speech(s<2.48f?"Mara?":"Why'd you leave me on hold?");
    }
    if(key=="offer"){
        if(s<1.57f)place("","Dead air   /   140 CR");
        else speech("Bring me my brother's tape.");
    }
}
