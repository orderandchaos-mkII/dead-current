// Printed in the same works as the civic signs. The two hotel
// landscapes show opposite banks of the reservoir.
Sheet beyond(int id){
    const bool night=id==130;
    const Ink haze=night?0x8C6781:0xF4CA9A, sky=night?0x172544:0x529BA3;
    const Ink glow=night?0xD8DEBF:0xF84D2C;
    Print a(768,384,sky);
    int sun=night?221:525, level=night?108:157;
    for(int y=0;y<241;y+=16)a.rect(0,y,768,16,mix(haze,sky,(15-y/16)*17));
    a.disc(sun,level,night?48:94,glow);
    for(int j=0;j<8;j++){
        float x=hashXY(17,j,id)%811-30.f,y=hashXY(28,j,id)%141+31.f;
        a.rect(x,y,170,3,mix(haze,sky,95));a.rect(x+25,y+7,285,1,haze);
    }
    // Four receding planes. Lino cuts rather than smooth gradients.
    for(int k=0;k<4;k++)for(int i=0;i<768;i++){
        float x=night?767-i:i;
        float y=177+k*18+(35.f-k*4)*sinf(.014f*x+k*2.1f)
                    +13.f*sinf(.027f*x+k*.91f)+5.f*sinf(.062f*x+2.f*k);
        if(k==3)y+=42.f*sinf(.007f*x+4.13f);
        a.rect(float(i),int(y*.5f)*2.f,1,208,mix(haze,night?0x11192E:0x184D59,68+60*k));
    }
    Ink ground=night?0x222743:0x60A5A8;
    a.rect(0,265,768,119,ground);
    for(int j=0;j<210;j++){
        float y=266+hashXY(34,j,id)%118,x=hashXY(35,j,id)%791;
        a.rect(x,y,8+hashXY(46,j,id)%93,1+j%2,abs(x+17-sun)<47?glow:mix(haze,ground,211));
    }
    // The old pole line running out into the water.
    for(int n=0;n<8;n++){
        float j=n*.125f,q=(1-j)*(1-j),d=night?1.f:-1.f,x=384+d*(344*q+26);
        float w=4+q*17,h=232-108*q;
        a.rect(x-w*.22f,h,w*.44f,274-h+q*93,black);
        a.rect(x-w,h+6,w*2,2+q*4,black);
        if(n){
            float p=(1.125f-j)*(1.125f-j),u=384+d*(344*p+26);
            for(int k=0;k<10;k++){
                auto y=[&](float t){return h+7-108*(p-q)*t+sin(t*3.14159f)*17*p;};
                a.line(x+(u-x)*k/10,y(k*.1f),x+(u-x)*(k+1)/10,y((k+1)*.1f),1+2*q,black);
            }
        }
    }
    return a.finish(id);
}

Sheet clockFace(int id){
    Print a(400,400,black);
    a.disc(200,200,196,steel);a.disc(200,200,188,white);
    for(int i=0;i<60;i++){
        float x=sinf(.10471976f*i),y=-cosf(.10471976f*i);
        int r=i%5?160:139;
        a.line(200+r*x,200+r*y,200+178*x,200+178*y,i%5?4:13,black);
    }
    a.emblem(183,87,29,black);
    a.type(156,289,12,"HIGHCROSS",black,91,true);
    // Stopped one minute short of the last service on Route 06.
    a.line(205,240,188,80,15,black);
    a.line(238,208,36,165,11,black);
    a.line(174,232,311,67,4,rubine);
    a.disc(291,91,16,rubine);a.disc(200,200,10,rubine);
    return a.finish(id);
}

Sheet pressing(int id){
    Print a(384,384,id==131?white:0x171E26);
    if(id==131){
        a.type(16,17,45,"Interval",black,290,false,1);
        a.type(323,17,19,"03",rubine,36,true);
        a.rect(16,76,350,4,black);
        for(int i=0;i<15;i++){
            int r=68-4*i;
            a.disc(98+13*i,236-4*i,r,i%2?black:rubine);
            a.disc(98+13*i,236-4*i,r*.64f,white);
        }
        a.type(18,337,16,"PIANO   /   TAPE",black,216,true);
        a.serial(298,341,id,black);
    }else{
        for(int i=0;i<40;i++)a.disc(192,192,190-3*i,i%4?0x263039:0x384048);
        a.disc(192,192,65,rubine);
        a.disc(192,192,49,white);
        a.type(158,169,11,"Interval",black,67,false,1);
        a.disc(192,192,7,black);
        a.type(185,211,11,"B",black,17,true);
    }
    return a.finish(id);
}

// A table about a train to the moon. Its backglass and the grooves on
// the playfield use the very same transfers as the station signs.
Sheet orbital(int id){
    constexpr Ink navy=black;
    if(id==133){
        Print a(512,340,navy);
        for(int i=0;i<124;i++)a.disc(hashXY(i,0,id)%512,hashXY(i,1,id)%258,1+i%2,light);
        a.disc(345,143,125,hotPink);
        for(int k=0;k<9;k++)a.rect(210,130+15*k,264,k+1,navy);
        for(int k=0;k<4;k++)a.line(0,162+41*k,512,80+28*k,4+k*2,k%2?hotPink:electric);
        a.type(16,18,17,"NIGHT SERIES   /   03",white,248,true);
        a.rect(16,101,405,88,navy);
        a.type(16,110,65,"Orbital",white,387,false,1);
        a.arrow(377,145,55,-.61f,electric);
        a.rect(0,260,512,80,black);
        a.type(22,282,32,"042500",acid,189,true);
        a.type(314,283,26,"BALL  2",hotPink,159,true);
        return a.finish(id);
    }
    Print a(320,608,navy);
    for(int k=0;k<7;k++){
        a.disc(151,173,144-k*5,k%2?navy:electric);
        a.rect(7,174,287,142,navy);
        for(int i:{-1,1})a.line(151+i*(144-k*5),172,151+i*(98-k*5),411,5,k%2?navy:electric);
    }
    a.rect(295,19,8,561,hotPink);
    a.disc(150,350,70,hotPink);
    for(int k=0;k<7;k++)a.rect(76,350+10*k,148,1+k,navy);
    for(int i:{-1,1}){
        a.line(151+i*131,267,151+i*119,456,11,acid);
        a.line(151+i*120,450,151+i*47,536,11,acid);
        a.line(151+i*82,369,151+i*95,452,9,hotPink);
        for(int j=0;j<5;j++)a.disc(151+i*(77+j*4),191+j*27,9,j%2?white:hotPink);
    }
    for(int i=0;i<4;i++)a.disc(150,260-i*40,11,white);
    a.type(63,559,23,"Orbital  03",white,184,false,1);
    return a.finish(id);
}
Sheet proofSheet(int id){
    Print a(480,384,0x221C1D);
    // Negative, density wedge and the chinagraph marks of the picture desk.
    for(int k=0;k<4;k++){
        const float y=11+k*91;
        for(int i=0;i<39;i++)for(int u:{0,81})a.rect(8+12*i,y+u,7,4,white);
        for(int i=0;i<5;i++){
            float x=12+92*i;
            Ink low=mix(0x21313C,white,9*i),high=mix(white,black,31*i);
            a.rect(x,y+9,87,68,low);
            for(int j=0;j<5;j++){
                int h=9+hashXY(i+k*5,j,id)%43;
                a.rect(x+1+j*17,y+77-h,16,h,high);
                for(int q=0;q<h/6;q++)a.rect(x+j*17+3,y+80-h+q*6,12,2,low);
            }
            a.line(x,y+67,x+87,y+36,4,high);
            a.line(x+28,y+27,x+28,y+76,4,high);
            a.disc(x+17,y+19,7,high);
        }
    }
    for(int i=0;i<24;i++){
        float t=i*.261799f;
        a.line(240+63*cosf(t),236+40*sinf(t),240+63*cosf(t+.2618f),236+40*sinf(t+.2618f),4,rubine);
    }
    a.line(177,266,276,209,10,rubine);
    return a.finish(id);
}

Sheet sightTest(int id){
    Print a(320,448,white);
    a.rect(16,15,288,2,black);
    for(int row=0;row<7;++row){
        int r=37/(1+row*.42f),n=1+row;
        const int lines[]={66,138,196,242,281,318,377};
        int v=lines[row];
        for(int j=0;j<n;j++){
            int x=160+(j-row*.5f)*r*2.951f;
            a.disc(x,v,r,black);a.disc(x,v,r*.59f,white);
            int turn=hashXY(row,j,id)%4;
            float d=r*.44f;
            if(turn<2)a.rect(x+(turn?-r-2:0),v-d*.5f,r+2,d,white);
            else a.rect(x-d*.5f,v+(turn==2?-r-2:0),d,r+2,white);
        }
    }
    a.rect(24,344,272,7,electric);
    a.rect(24,399,272,7,rubine);
    a.type(23,419,11,"06 M    /    1.00",black,198,true);
    return a.finish(id);
}

Sheet scaleDial(int id){
    Print a(392,256,black);
    a.rect(11,12,370,232,white);
    for(int i=0;i<51;i++){
        float t=.035f*(i-25),x=sinf(t),y=-cosf(t),r=i%5?199:179;
        a.line(196+x*r,256+y*r,196+x*218,256+y*218,i%5?3:6,i>40?rubine:black);
    }
    a.type(34,169,22,"0",black);
    a.type(304,169,22,"100",rubine,56);
    a.type(147,128,23,"kPa",black,86,true);
    a.line(196,237,319,79,6,hotPink);
    a.disc(196,237,17,black);
    return a.finish(id);
}

Sheet counterBoard(int id){
    const bool kitchen=id==139;
    Print a(464,324,black);
    a.type(18,14,37,kitchen?"All day":"Wholesale",white,301,false,1);
    a.type(358,32,14,kitchen?"06 - 23":"PER KG",acid,88,true);
    a.rect(17,69,430,4,white);
    const char* dishes[]={"Fried egg","Tea","Black coffee","Soup and roll","Fish supper"};
    const char* crops[]={"Apples","Oranges","Lemons","Pears","Tomatoes"};
    const int prices[]={65,25,40,95,245,52,90,115,66,79};
    for(int i=0;i<5;i++){
        auto y=93+44*i;
        a.type(18,y,22,kitchen?dishes[i]:crops[i],i==3?acid:white,298);
        int p=prices[i+(kitchen?0:5)];
        a.type(355,y,22,to_string(p/100)+"."+to_string(p/10%10)+to_string(p%10),white,92,true);
        if(i!=4)a.rect(17,y+33,430,1,steel);
    }
    return a.finish(id);
}

Sheet draftingPrint(int id){
    Print a(608,384,black);
    for(int i=0;i<30;++i)a.rect(16+20*i,16,1,351,soot);
    for(int i=0;i<18;++i)a.rect(16,16+20*i,581,1,soot);
    auto border=[&](int x,int y,int w,int h){
        a.rect(x,y,w,2,white);a.rect(x,y+h,w,2,white);
        a.rect(x,y,2,h,white);a.rect(x+w,y,2,h+2,white);
    };
    border(13,12,580,354);
    border(315,294,278,72);
    a.type(331,307,18,"Transfer   /   D03",white,224,true);
    a.type(331,337,14,"SCALE 1   200   /   03 89",white,213,true);
    for(int i=0;i<4;i++){
        float x=83+119*i;
        border(x,96,23,178);
        border(x-21,83,66,22);
        border(x-21,266,66,14);
        border(x+24,98,72,14);
        for(int j=0;j<7;j++)border(x-12+j*15,60,13,22);
        a.line(x,47,x,298,1,electric);
        a.line(x+23,47,x+23,298,1,electric);
        a.type(x-1,33,12,"0"+to_string(i+1),electric,32,true);
    }
    border(40,49,520,213);
    border(168,137,199,125);
    for(int i=0;i<6;i++)border(172+31*i,153,27,54);
    a.type(34,324,24,"Section  AA",white,217,false,1);
    return a.finish(id);
}

Sheet hotel(int id){
    if(id==141){
        Print a(600,240,0x492E20);
        for(int x=0;x<6;x++)for(int y=0;y<3;y++){
            float u=5+x*100,v=6+y*78;
            a.rect(u,v,89,65,0x201D1F);
            a.rect(u+1,v+53,87,12,0x95613F);
            a.rect(u+5,v+6,42,17,white);
            a.type(u+9,v+8,10,to_string(y+2)+"0"+to_string(x+1),black,32,true,1);
        }
        return a.finish(id);
    }
    Print a(384,544,white);
    a.type(21,17,44,"Highcross",black,323,false,1);
    a.type(24,79,16,"Central Line    /    1983",black,332,true);
    a.rect(22,113,340,359,electric);
    a.disc(249,232,95,hotPink);
    for(int j=0;j<3;j++){
        float x=22+j*94,y=146+j*76;
        a.rect(x,y,93,472-y,black);a.rect(x+93,y,36,472-y,light);
        for(float v=y+12;v<448;v+=22){
            a.rect(x+6,v,86,9,steel);a.rect(x+100,v,19,9,white);
        }
    }
    a.rect(22,383,340,43,black);a.rect(22,383,340,6,hotPink);a.rect(22,401,340,6,white);
    a.rect(265,378,19,94,white);
    a.emblem(321,490,30,black);
    a.type(23,499,17,"Stay the night",black,234);
    return a.finish(id);
}

Sheet rota(int id){
    Print a(536,352,white);
    a.rect(0,0,536,66,rubine);
    a.emblem(13,12,36,white);
    a.type(79,15,31,"Duty roster",white,295,false,1);
    a.type(423,22,23,"12 / 91",white,97,true);
    for(int i=0;i<11;i++){
        float v=112+21*i;
        a.rows(20,v+4,92,1,black,id+i);
        for(int j=0;j<7;j++)if((i+j*3)%5>=2)
            a.rect(151+j*52,v,45,14,i%3?steel:black);
        a.rect(18,v+17,496,1,steel);
    }
    for(int j=0;j<7;j++){
        a.type(150+52*j,80,18,to_string(16+j),black,39,true);
        a.rect(146+j*52,73,1,268,steel);
    }
    return a.finish(id);
}

// One 384px sheet, six cells per channel. A mask carries coverage only.
// The wall shader supplies the real substrate, chipped paint and runoff.
// Leave a gutter around each cell for the bilinear and mip footprints.
Sheet stencils(){
    Sheet result{};
    for(int channel=0;channel<3;channel++){
        Print a(edge,edge,0);
        for(int cell=0;cell<6;cell++){
            const int id=6*channel+cell,x=192*(cell%2),y=128*(cell/2);
            constexpr Ink full=0xFFFFFF;
            if(id<6){
                a.type(x+3,y+16,97,"0"+to_string(1+id),full,185,false,1);
            }else if(id<14){
                // The first 50 px turn into the gateway, leaving the
                // entire letter visible to an approaching lorry.
                a.type(x+71,y+16,97,string(1,'A'+id-6),full,102,false,1);
                for(int k=0;k<4;k++)
                    a.line(x+5,y+37+k*22,x+44,y+19+k*22,11,full);
            }else if(id<16){
                a.arrow(x+96,y+64,108,id==14?right:left,full);
            }
        }
        auto pixels=a.finish(17);
        for(size_t n=channel;n<pixels.size();n+=3)result[n]=pixels[n];
    }
    // The last two blue cells are unused by the sixteen glyphs. Give the
    // casting one continuous fracture mask across both faces. The normal
    // mip chain filters the fine flakes as the player moves away.
    for(int y=0;y<128;y++)for(int x=0;x<edge;x++){
        float u=x/384.f,v=y/128.f;
        float chip=.29f*wear::field(u*11,v*7,197)+.22f*wear::field(u*41,v*19,211)
                   +.25f*wear::field(u*124,v*67,123)+.14f*wear::field(u*102,v*6,118)
                   +.10f*wear::fleck(x,y,115);
        result[((y+256)*edge+x)*3+2]=byteOf(chip*255.f);
    }
    return result;
}
Sheet localPress(int id){
    switch(id){
        case 128:return clockFace(id);
        case 129:case 130:return beyond(id);
        case 131:case 132:return pressing(id);
        case 133:case 134:return orbital(id);
        case 135:return proofSheet(id);
        case 136:return sightTest(id);
        case 137:return scaleDial(id);
        case 138:case 139:return counterBoard(id);
        case 140:return draftingPrint(id);
        case 141:case 142:return hotel(id);
        case 143:return rota(id);
        case 144:return stencils();
        default:throw runtime_error("Unassigned print");
    }
}
