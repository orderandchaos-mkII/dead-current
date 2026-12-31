// Blackpine Works print and coating shop. A hall, its gate, its loading
// boards and every satellite workshop share the same letter and tab.
#include "sign-wear.hpp"
namespace {
constexpr Livery section[]={
    {acid,black}, {rubine,white}, {hotPink,black}, {electric,black},
    {acid,white}, {electric,white}, {hotPink,white}, {rubine,black}
};
constexpr const char *unitName[]={"TIMBER","HOT END","CONTRACT","FREIGHT","ARMOUR","OPTICS","WELFARE","GARRISON"};
string two(int n){return (n<10?"0":"")+to_string(n);}
string latin(string s){
    for(auto key:{"’","‘"})for(size_t i=0;(i=s.find(key,i))!=string::npos;)s.replace(i,3,"'");
    return s;
}
// The stamp is two cuts of a saw against a straight length of track.
void mark(Print &a,float x,float y,float d,Ink ink){
    auto stroke=[&](int i,int j,int k,int l){a.line(x+i*d/16,y+j*d/16,x+k*d/16,y+l*d/16,d*.132f,ink);};
    stroke(1,12,8,2);stroke(8,2,15,12);stroke(5,12,8,8);stroke(8,8,11,12);
    stroke(1,15,15,15);
}
struct Line {int zone; const char *title,*service;};
constexpr Line lines[]={
    {0,"Green chain","LOG INTAKE  /  800 MM"},{0,"Case works","CUT, NAIL & DESPATCH"},
    {1,"Melt shop","ELECTRIC ARC  02"},{1,"Caster","NO LADLE ENTRY"},{1,"Wheel forge","HYDRAULIC PRESS  /  04"},
    {2,"Motor works","TRACTION  /  WINDING"},{2,"Weld bays","HOT WORK PERMITS"},{2,"Recovery","FLEET REPAIRS"},
    {3,"Transfer 04","RAIL FREIGHT"},{3,"Bonded stores","CUSTOMS"},
    {4,"Refit line","VEHICLE UNIT"},{5,"Optical glass","LAB  01"},{5,"Test gallery","100 M  /  CLOSED"},
    {6,"Pithead baths","CLEAN SIDE"},{7,"Drill shed","PLATOON  03"},
};
Sheet header(int id){
    const auto &b=lines[id];
    const int k=b.zone;
    const auto [tab,field]=section[k];
    const auto label=lettering(tab),type=lettering(field);
    Print a(960,214,field);
    a.rect(0,0,193,214,tab);
    a.type(11,12,122,string(1,'A'+k),label,126,false,1);
    a.type(17,175,16,unitName[k],label,160,true);
    a.type(216,21,98,b.title,type,553,false,1);
    a.type(806,25,73,two(id+1),type,133,true,1);
    a.rect(222,150,559,4,type);
    a.rect(790,145,146,9,tab);
    a.type(221,171,17,b.service,type,429,true);
    a.type(679,173,14,"BLACKPINE     1991",type,206,true);
    mark(a,911,168,25,type);
    for(int i=0;i<4;i++)a.disc(7+(i&1)*945,7+(i/2)*199,3,grey);
    return worn(a,id,Stock::works,id==2?1.32f:1.18f);
}

Sheet addresses(int id,istream &dir){
    Print a(384,384,black);
    for(int i=0;i<4;i++){
        string key,name,upstairs;
        if(!getline(dir,key,'\t')||!getline(dir,name,'\t')||!getline(dir,upstairs)
            ||key.size()!=3||key[0]<'A'||key[0]>'H'||name.empty())throw runtime_error("Invalid works directory");
        int k=key[0]-'A',z=96*i;
        const auto [stock,bg]=section[k];
        const Ink fg=lettering(bg),tab=lettering(stock);
        a.rect(0,z,384,96,bg);
        a.rect(0,z,104,96,stock);
        a.type(7,z+10,39,key,tab,90,false,1);
        a.type(8,z+71,11,unitName[k],tab,88,true);
        a.type(116,z+12,29,latin(name),fg,257,false,1);
        a.rect(117,z+57,254,2,fg);
        if(upstairs.empty()){
            mark(a,117,z+66,16,fg);
            a.type(142,z+70,10,"BLACKPINE WORKS",fg,210,true);
        }else{
            a.arrow(124,z+76,14,up,fg);
            a.type(139,z+68,11,latin(upstairs),fg,224,true);
        }
    }
    return worn(a,id,Stock::works,1.04f,4,4);
}

// Seamless three-ink separations. Red gives the cut in the print (albedo
// and relief), green the secondary pigment, blue the remaining surface film.
// All integer periods divide the image. Broad colour masses survive mipmaps.
Sheet coating(int id){
    Sheet a;
    const auto ramp=[](float a,float b,float x){return clamp((x-a)/(b-a),0.f,1.f);};
    for(int y=0;y<edge;y++)for(int x=0;x<edge;x++) {
        const auto u=hashXY(x,y,id);
        const float dust=(float(u%151)-75.f)/255.f;
        auto n=[&](int xrate,int yrate,int shift=0){return noise(x,y,xrate,yrate,id*31+shift);};
        const float v=n(6,6),q=n(22,22,1),k=n(64,64,2), grain=n(128,128,3);
        const float flake=.38f*k+.42f*q+.20f*v;
        float r=.71f+.11f*(q-.5f)+.06f*dust,g=0,b=0;
        switch(id){
        case 89:{ // Slipped seams in the gneiss, crustose lichen, water in narrow cuts
            const float split=n(3,28,3),rib=n(5,63,21);
            const float f=8.f*y/edge+.44f*v+.33f*split+.127f*k;
            const float seam=abs(f-roundf(f));
            r=.41f+.33f*q+.186f*split+.23f*grain+.24f*dust-.31f*ramp(.063f,.016f,seam);
            r+=.124f*ramp(.42,.68,rib-.061f*k);
            g=ramp(.57f,.69f,.28f*v+.32f*q+.186f*grain+.28f*n(9,8,31));
            b=.35f*ramp(.092f,.006f,seam)+.112f*rib;
            break;}
        case 16:{ // Cut needles, gravel and exposed peat
            const float turf=ramp(.42,.57,.61f*v+.3f*q+.09f*grain);
            const float stone=ramp(.66,.78,k+.2f*dust);
            r=.35f+.34f*q+.18f*grain+.24f*stone+.27f*dust;
            int tx=(x+2*y)%96,ty=(y+edge*2-x)%48;
            if((tx<2&&ty<33&&k>.32f)||(ty<2&&tx<34&&k<.34f))r+=.23f;
            if((x+y/2)%48<2 && k>.57f)r-=.17f;
            g=turf*.93f;b=(1-turf)*ramp(.58,.73,flake)*.37f;
            break;}
        case 17:{ // Bark with split, ragged lips
            float ridges=n(39,6,12)*.54f+n(104,27,5)*.46f;
            float lip=ramp(.51,.546,ridges)*ramp(.609,.555,ridges);
            r=.31f+.53f*ridges+.19f*k+.11f*dust+.21f*lip;
            if(ridges<.305f)r*=.47f;
            g=ramp(.65,.84,.57f*v+.43f*k);
            break;}
        case 18:{ // Trapezoidal shed sheet, fasteners and water runs
            int u=x%32,t=y%192;
            float fold=u<5?-.29f:u<13?.091f:u<16?-.14f:0;
            r+=fold+.16f*(n(68,2,17)-.5f);
            g=ramp(.575,.77,.45f*n(36,4,1)+.22f*q+.33f*v+.1f*dust);
            if(t<3)r*=.46f;else if(t==3)r+=.18f;
            if(hypotf(u-10,t-14)<2.7f)r=(t<14?.88f:.18f);
            b=(.42f+.49f*flake)*(1-.8f*g);
            break;}
        case 19:{ // Refractory brick, chipped at the arris
            int a=y/32,t=y%32,h=(x+(a&1)*32)%64;
            float m=min(min(t,31-t),min(h,63-h))+2.2f*(grain-.5f);
            r=.49f+.14f*flake+.23f*(hashXY(a,(x+32*(a&1))%edge/64,id)%117)/117.f+.12f*dust;
            if(m<1.6f)r=.19f+.29f*k;
            else if(t<4||h<3)r+=.17f;
            g=.45f*ramp(.57,.73,v*.53f+k*.27f+q*.2f);b=g*.13f;
            break;}
        case 20:{ // Formwork scars and plugged tie rods
            int tx=(x+96)%192,ty=(y+48)%96;
            float h=hypotf(tx-96,ty-48);
            r+=.22f*(n(7,53)-.49f)+.14f*(v-.5f)+.16f*dust;
            if(x%192<2||y%96<2)r*=.46f;
            if(x%192==2||y%96==2)r+=.13f;
            if(h<4.3f)r=ty<49?.24f:.446f;else if(h<5.5f)r+=.21f;
            if(u%65==0)r*=.58f;
            g=ramp(.6,.85,.55f*n(32,3,1)+.24f*v+.21f*q);
            b=.25f*flake;
            break;}
        case 21:{ // Oxidised structural steel under loose paint
            float flay=.44f*v+.27f*q+.15f*k+.14f*grain+.12f*dust;
            g=ramp(.599,.65,flay);
            if(flay>.56f&&flay<.602f)r+=.16f;
            r-=g*.15f;
            if(k>.64f&&y%7==2)r*=.866f;
            b=.69f-.55f*g+.11f*dust;
            break;}
        case 22:{ // Access plate and corner bolts
            int u=x%192,t=y%192,h=min(u,191-u),j=min(t,191-t);
            int m=min(h,j);
            r+=.21f*(q-.5f)-.061f*(t>155);
            if(m<2)r*=.32f;else if(t<6||u<6)r+=.19f;
            float d=hypotf(h-13,j-13);
            if(d<6)r=d>4.f?.2f:j<14?.92f:.55f;
            g=ramp(.62,.81,flake+.16f*dust+.19f*(m<12));b=(1-g)*.58f;
            break;}
        case 23:{ // Glass block grid with two directions of fine wire
            int u=x%96,t=y%128;
            float m=min(min(u,95-u),min(t,127-t));
            r=.453f+.29f*n(23,7)+.13f*grain+.21f*(hashXY(x/96,y/128)%71)/71.f;
            if((u+t)%16==0||(u+128-t)%16==0)r*=.68f;
            if(m<3)r*=.23f;else if(u<6||t<6)r+=.19f;
            g=.27f*n(12,2);b=m<3?.12f:.5f+.41f*v;
            break;}
        case 24:{ // Drained tread plate with opposing raised lozenges
            int h=x%48,t=y%48;
            int dx=h%24-12,dz=t%24-12,dir=(h/24==t/24)?1:-1;
            int d=abs(dx+dir*dz)*3+abs(dx-dir*dz);
            if(d<18)r+=dz<0?.19f:-.236f;
            if(d<6)r+=.18f;
            g=ramp(.58,.81,flake+.11f*dust);b=clamp(.31f+.5f*q-g*.3f+.1f*(d<8),0.f,1.f);
            break;}
        case 25:{ // Sawn boards with staggered wet ends
            int t=y%48,h=(x+(y/48)*96)%edge;
            float knot=hypotf((h-103)*.19f,t-19);
            r=.49f+.29f*n(5,89)+.16f*n(23,185)+.14f*grain+.12f*dust;
            if(knot<12)r+=.18f*cosf(knot*2.3f)-.13f;
            if(t==0||t==47||h<2)r*=.37f;
            if(t==1||h==2)r+=.19f;
            if(h<21&&t%32<8)r*=.71f;
            g=ramp(.46,.77,.6f*n(5,32)+.4f*q);b=.11f;
            break;}
        case 26:{ // Crushed slag and headstock ballast
            float grit=.59f*k+.26f*grain+.15f*q;
            r=.217f+.67f*grit+.26f*ramp(.42,.56,grit)+.12f*dust;
            if((x+2*y)%12<2&&q<.32f)r*=.7f;
            g=ramp(.65,.74,v+.18f*dust);b=.14f;
            break;}
        case 27:{ // Lapped shutter, guide channel and old oil
            const int h=y%24;
            r+=h<5?-.34f:h<8?.16f:h>17?-.112f:0;
            if(x%192<5)r*=.68f;
            g=ramp(.53,.8,.57f*n(28,3,9)+.22f*q+.21f*k);b=.43f+.18f*k;
            break;}
        }
        const int i=(y*edge+x)*3;
        a[i]=byteOf(255*r);a[i+1]=byteOf(255*g);a[i+2]=byteOf(255*b);
    }
    return a;
}

// Reused 4:3 process screens. Thick traces, dark phosphor, short legends.
// Their backs, switches, grilles and bezels are real geometry in the hall.
Sheet console(int id){
    int i=id-49;
    const char *title[]={"CHARGE   /   061","HOLD   04","ROUTE   /   72","WINDER    2",
        "OPTICAL ZERO","THRUST   06","YARD   /   04","RELAY    RX 1"};
    constexpr Ink phosphor[]={white,hotPink,acid,acid,electric,white,acid,electric};
    Ink ink=phosphor[i];
    Print a(512,384,black);
    a.type(18,17,28,title[i],ink,416,true,1);
    a.rect(18,58,476,3,ink);
    auto ghost=mix(black,ink,45);
    for(int x=24;x<505;x+=24)a.rect(x,73,1,236,ghost);
    for(int y=78;y<313;y+=24)a.rect(20,y,476,1,ghost);
    if(i==2||i==6){
        for(int j=0;j<5;j++){
            int y=98+j*46;
            a.line(40,y,467,y,4,ghost);
            a.line(68+25*j,98,68+67*j,y,4,ink);
            a.line(68+67*j,y,403,y,4,ink);
            a.rect(256+32*(j%3),y-8,46,16,j==1?hotPink:ink);
            a.type(436,y-18,14,two(j+1),ink,32,true);
        }
    }else if(i==4){
        for(int j=4;j>0;j--){a.disc(256,190,29*j,ink);a.disc(256,190,29*j-2,black);}
        a.line(39,190,474,190,2,ink);a.line(256,70,256,310,2,ink);
        for(int j=-6;j<=6;j++){
            a.rect(256+j*23,181,3,18,ink);a.rect(247,190+j*17,18,3,ink);
        }
        a.disc(260,187,5,hotPink);a.type(31,84,32,"+",ink);
    }else{
        for(int j=0;j<2;j++){
            auto wave=[&](int x){
                float t=x/95.f;
                return 131+j*113+21*sinf(t*4+i)+6*sinf(t*17+j)-28*(fmodf(t,1)>.8f)+21*(x>292);
            };
            for(int x=27;x<480;x+=2)a.line(x,wave(x),x+2,wave(x+2),j?3:4,ink);
        }
        a.rect(298,73,3,232,ink);
        a.disc(299,126,7,ink);
    }
    a.rect(19,323,475,40,ink);
    a.type(31,333,18,i==4?"ALIGN   /   -0.04":"LOCAL     02:10:00",black,320,true);
    a.type(412,334,16,"BP"+two(i+1),black,70,true);
    for(int y=1;y<384;y+=4)for(int x=0;x<a.w;x++)
        a.pixels[y*a.ss*a.w+x]=mix(a.pixels[y*a.ss*a.w+x],black,110);
    return a.finish(id);
}
Sheet guide(int id){
    // Display in the direction of travel. Keep the way out on the second rule.
    static const struct { const char *one,*two; int a,b; float d,e; } turns[]={
        {"Timber yard","Scrap lift",0,1,left,right},
        {"Furnace","Forge",1,1,up,right},
        {"Recovery","Kerr's",2,2,up,right},
        {"Rail transfer","Bonded stores",3,3,right,left},
        {"North gate","Refit line",7,4,up,up},
        {"Test gallery","Sight assembly",5,5,left,up},
        {"Last bus","Pithead baths",6,6,left,right},
        {"Barracks","East sluice",7,7,up,right}
    };
    auto [l,r,s,t,d,e]=turns[id-57];
    Print a(768,336,black);
    for(int j=0;j<2;j++){
        int k=j?t:s,y=j*168;
        const auto [tab,field]=section[k];
        a.rect(0,y,768,168,field);
        a.rect(16,y+15,124,138,tab);
        a.type(33,y+31,88,string(1,'A'+k),lettering(tab),90,false,1);
        a.type(166,y+41,69,j?r:l,lettering(field),439,false,1);
        a.arrow(692,y+83,108,j?e:d,lettering(field));
        if(j)a.rect(15,167,738,2,steel);
    }
    return worn(a,id,Stock::works,1.10f);
}
Sheet campaign(int id){
    const int i=id-65;
    const char *words[]={"Face down","Stand clear","Move as one","Keep clean","Report in","Stay on line","No entry","Change here"};
    const char *small[]={"BEFORE STRIKING AN ARC","LONG STOCK  /  SWING AREA","SIGNAL THE CRANE DRIVER",
        "DUST RUINS GLASS","HOME GUARD   1991","CROSS AT SIGNALS","LIVE RANGE   F12","CLEAN SIDE   /   2F"};
    constexpr Ink accent[]={hotPink,acid,electric,electric,rubine,acid,rubine,hotPink};
    const Ink bg=i==1||i==3||i==5||i==7?black:white,fg=lettering(bg);
    const Ink spot=accent[i];
    Print a(448,688,bg);
    a.type(21,26,12,"SAFETY CIRCULAR   19 / "+two(i+1),fg,337,true);
    mark(a,390,13,32,fg);
    a.rect(24,57,400,4,fg);
    a.type(18,84,63,words[i],fg,402,false,1);
    // Use the same three inks for eight separate pictograms.
    if(i==0) {
        a.disc(205,346,159,spot);
        a.rect(66,276,217,234,fg);
        a.line(208,291,298,471,72,fg);
        a.rect(118,293,199,105,bg);
        a.rect(131,304,176,81,fg);
        for(int d=-2;d<=2;d++)a.line(309,422,382+d*16,453-45*d,8,spot);
        a.disc(320,424,21,bg);a.disc(320,424,11,spot);
    }else if(i==1){
        for(int j=0;j<5;j++){
            a.line(81,512-48*j,354,414-48*j,35,fg);
            a.disc(81,512-48*j,13,spot);
        }
        a.line(100,234,360,507,28,spot);
    }else if(i==2){
        for(int k:{95,345})a.line(k,194,220,363,10,fg);
        a.rect(107,361,223,116,spot);
        for(int j=0;j<8;j++)a.rect(117+j*27,369,6,101,bg);
        a.arrow(223,480,146,up,fg);
    }else if(i==3||i==6){
        for(int j=8;j>0;j--){
            a.disc(225,377,j*23,j%2?fg:spot);
            a.disc(225,377,j*23-6,bg);
        }
        a.disc(225,377,42,spot);a.disc(225,377,12,bg);
        if(i==6){a.rect(30,361,390,32,fg);a.rect(210,201,29,343,fg);}
        else for(int x:{117,311}){a.line(x,213,x,534,3,spot);a.disc(x,327,12,fg);}
    }else if(i==4){
        for(int j=0;j<3;j++){
            int x=90+130*j,y=242+48*j;
            a.disc(x,y,53,fg);
            a.rect(x-53,y,106,74,fg);
            a.rect(x-53,y+8,91,19,bg);
            a.rect(x-63,y+82,126,179-j*48,j==1?spot:fg);
        }
    }else if(i==5){
        for(int j=-3;j<=3;j++)a.line(228+13*j,208,222+58*j,554,14,fg);
        for(int r=0;r<3;r++){a.rect(94+r*63,417-r*73,121,56,spot);a.arrow(161+r*63,444-r*73,48,right,bg);}
    }else {
        for(int i=0;i<5;i++){
            a.line(128,208+i*58,312,257+i*58,25,i%2?spot:fg);
            a.disc(128,208+i*58,37,i%2?spot:fg);
        }
        a.arrow(224,363,181,up,bg);
    }
    a.rect(24,584,400,4,fg);
    a.type(24,606,22,small[i],fg,399,true,1);
    a.type(24,651,11,"BLACKPINE   /   WORKS COUNCIL",fg,358,true);
    return worn(a,id,Stock::paper,1.14f);
}
Sheet dispatch(int id){
    if(id==15){
        Print a(384,384,rubine);mark(a,42,38,301,white);return worn(a,id,Stock::works,1.15f);
    }
    int i=id-73;
    Print a(512,256,white);
    if(i<8){
        const char *label[]={"LOG INTAKE","HOT METAL","FLEET SERVICE","FREIGHT",
            "VEHICLE GROUP","CLEAN AREA","SHIFT BUS","SECURITY"};
        const auto [tab,field]=section[i];
        a.rect(0,0,512,256,field);
        a.rect(0,0,254,205,tab);
        a.type(7,14,167,two(i+1),lettering(tab),228,false,1);
        mark(a,275,24,62,lettering(field));
        a.type(270,115,27,label[i],lettering(field),227,false,1);
        a.type(270,169,12,"B P    /    1 9 9 1",lettering(field),224,true);
        for(int n=0;n<10;n++)a.line(n*55-15,257,n*55+16,215,21,tab);
    }else if(i==8||i==9){
        bool lens=i==9;
        const Ink bg=lens?electric:black,spot=lens?black:hotPink;
        a.rect(0,0,512,256,bg);
        if(lens) {
            for(int j=0;j<4;j++){
                a.disc(78,98,68-j*15,spot);a.disc(78,98,64-j*15,bg);
            }
            a.rect(12,96,133,4,spot);a.rect(76,31,4,133,spot);
        }else{
            for(int j=0;j<3;j++)a.line(23+j*32,149,73+j*32,45,23,spot);
        }
        a.type(155,55,69,lens?"Optics":"Kerr's",spot,337,false,1);
        a.rect(21,187,473,3,spot);
        a.type(21,206,20,lens?"SIGHT ASSEMBLY   /   F01":"WEAPON FITTING   /   C01",lettering(bg),460,true);
    }else if(i==10||i==11){
        // 7-61 is repeated on packing cases, the stalled box van and the lab.
        a.rect(19,16,475,224,black);
        a.rect(23,21,467,214,white);
        a.type(38,38,74,"7-61",black,238,false,1);
        a.type(303,41,31,i==10?"GLASS":"RAIL",black,156,false,1);
        a.type(305,91,16,"BP  /  F 01",black,160,true);
        a.rect(34,134,438,3,black);
        a.serial(44,168,1337,black);a.serial(44,182,1337,black);
        a.type(37,200,12,"S  221  94",black,142,true);
        a.type(186,159,30,i==10?"FRAGILE":"BONDED",rubine,195,false,1);
        a.arrow(425,184,66,up,black);
    }else if(i==12){
        a.rect(0,0,512,256,rubine);
        a.type(11,14,56,"STOP",white,246,false,1);
        a.rect(15,103,480,6,white);
        a.type(16,133,34,"ARMY CONTROL",white,474,false,1);
        a.type(16,210,16,"SHOW PASS   /   KILL LIGHTS",white,460,true);
        a.rect(355,12,140,69,white);a.rect(373,37,104,19,rubine);
    }else if(i==13){
        a.rect(0,0,512,256,black);
        a.type(14,19,62,"N4",hotPink,151,false,1);
        a.type(192,32,39,"Last bus",white,304,false,1);
        a.rect(32,147,441,8,hotPink);
        for(int j=0;j<5;j++)a.disc(34+j*110,151,13,j?white:hotPink);
        a.type(18,206,17,"PITHEAD     20:10       22:10       02:10",white,473,true);
    }else{
        a.rect(0,0,512,256,black);
        for(int j=0;j<19;j++)a.rect(17+j*26,14,2,173,soot);
        for(int j=0;j<8;j++)a.rect(17,14+j*24,470,2,soot);
        a.type(33,25,97,"061",hotPink,285,true,1);
        a.type(348,38,27,"LAST",white,133,true);
        a.type(348,93,25,"HEAT",hotPink,132,true);
        a.rect(15,196,473,43,hotPink);
        a.type(32,209,16,"FURNACE 02    /    ISOLATED",black,420,true);
    }
    return worn(a,id,i==10||i==11?Stock::label:Stock::works,i==14?.31f:i<10?1.14f:.89f);
}
// One print for the seven wind-weighted corners of a folded spray. Red is
// coverage, green is new growth and blue is exposed wood along the spine.
// These are data channels, so keep the sign press's weathering off this page.
Sheet spruce(){
    static_assert(edge==384);
    vector<uint8_t> ink(edge*edge*3);
    auto stroke=[&](double x0,double y0,double x1,double y1,double w0,double w1,double tone,int stem=0){
        const double dx=x1-x0,dy=y1-y0,inv=1./(dx*dx+dy*dy);
        const double pad=max(w0,w1)+2.;
        const int left=max(0,int(floor(min(x0,x1)-pad))),right=min(edge-1,int(ceil(max(x0,x1)+pad)));
        const int top=max(0,int(floor(min(y0,y1)-pad))),bottom=min(edge-1,int(ceil(max(y0,y1)+pad)));
        for(int y=top;y<=bottom;++y)for(int x=left;x<=right;++x){
            const double t=clamp(((x-x0)*dx+(y-y0)*dy)*inv,0.,1.);
            const double distance=hypot(x-x0-dx*t,y-y0-dy*t);
            const double cover=clamp(.56+(w0+(w1-w0)*t-distance)*.81,0.,1.);
            auto *pixel=ink.data()+(y*edge+x)*3;
            pixel[0]=max(pixel[0],uint8_t(round(255*cover)));
            if(cover>.45){
                pixel[1]=max(pixel[1],uint8_t((.59+.41*t)*tone));
                pixel[2]=max(pixel[2],uint8_t(stem));
            }
        }
    };
    uint32_t state=0x3a91fff;
    auto next=[&](){
        state=1664525u*state+1013904223u;
        return (state>>8)/16777216.;
    };
    stroke(192,0,192,379,15,3,86,185);
    for(int side:{-1,1})for(int j=0;j<9;++j){
        const double u=j/9.,base=-16+u*335+next()*13;
        const double radius=39+105*pow(max(0.,sin(.18+u*3.02)),.91);
        const double width=radius*(.7+.43*next()),rise=(44+next()*55)*(1-.4*u);
        const double level=63+next()*73,mass=10+next()*15;
        stroke(192,base,192+side*width,base+rise,mass,2,level);
        stroke(192,base+4,192+side*width*.81,base+rise*.84,3.8,1.6,47,120);
        for(int k=0;k<9;++k){
            const double t=(k+.2)/9.,x=192+side*width*t,y=base+rise*t;
            const double len=(1-t*.44)*(.63+next()*.53);
            const double tx=x+side*(k%2?46+next()*35:10+next()*36)*len;
            const double ty=y+(k%2?4+next()*19:33+next()*38)*len;
            const double light=level+(k%3?20:60)+next()*29;
            stroke(x,y,tx,ty,(7+next()*6)*len,1.17,light);
            for(int m=0;m<4;++m){
                const double f=m*.176+.24,ax=x+f*(tx-x),ay=y+f*(ty-y);
                stroke(ax,ay,ax+side*(m%2?17:30)*len,ay+(m%2?24:8)*len,4.9*len,.28,min(240.,light+next()*57));
            }
        }
    }

    // Merge individual needles into readable groups before mip generation.
    // The central wood stays continuous even when a gust twists the tip.
    Sheet out;
    for(int y=0;y<edge;++y)for(int x=0;x<edge;++x){
        int cover=0,young=0;
        for(int j=-3;j<=3;++j)for(int i=-3;i<=3;++i){
            const auto *p=ink.data()+3*(clamp(y+j,0,edge-1)*edge+clamp(x+i,0,edge-1));
            cover+=p[0];young+=p[1];
        }
        const int k=3*(y*edge+x);
        const double v=y/383.,side=abs(x-192)/192.;
        const double taper=min({1.,v/.56,(1-v)/.44});
        const double core=1.-clamp((side/(.07+taper)-.35)/.25,0.,1.);
        out[k]=uint8_t(round(max({255.*(1.-side/.136),255.*core,cover/49.*.74+ink[k]*.26})));
        out[k+1]=uint8_t(min(255.,round(85.+young/49.*.675+ink[k+1]*.17)));
        out[k+2]=ink[k+2];
    }
    return out;
}
// Control-room switch diagram. East is down on the table so both
// loading points and all six crossings fit beside the lever key.
Sheet dispatchBoard(){
    Print a(800,400,black);
    for(int x=10;x<800;x+=25)a.rect(x,0,1,400,soot);
    for(int y=10;y<400;y+=25)a.rect(0,y,800,1,soot);
    a.rect(0,0,800,48,black);
    mark(a,12,6,36,hotPink);
    a.type(57,7,30,"Works dispatch",white,360);
    a.type(555,14,17,"POWER   /   SECTOR 04",acid,226,true);
    auto block=[&](int x,int y,int w,int h,int zone){
        const auto badge=section[zone].tab;
        a.rect(x-1,y-1,w+2,h+2,white);
        a.rect(x,y,w,h,badge);
        a.type(x+6,y+3,28,string(1,'A'+zone),lettering(badge),w-12);
    };
    block(114,75,91,45,0);block(218,74,132,42,2);block(462,82,119,58,3);block(601,63,79,61,6);
    block(168,268,169,68,1);block(423,249,92,60,4);block(546,253,96,62,5);block(453,341,147,39,7);
    for(int y:{191,207})a.line(36,y,765,y,4,white);
    for(int x:{122,241,359,455,577,689}){
        a.line(x,185,x,213,7,hotPink);
        a.disc(x,171,7,acid);
    }
    for(auto [x,y,u,v]:{array<int,4>{108,131,193,131},{193,131,256,191},{104,207,146,242},{146,242,317,242},
        {379,191,449,153},{449,153,650,153},{377,207,411,228},{411,228,585,228},{585,228,658,207}}){
        a.line(x,y,u,v,4,electric);a.disc(u,v,4,white);
    }
    a.type(24,357,17,"HOT END     061    /    RESTRICTED",hotPink,398,true);
    return a.finish(90);
}
Sheet draw(int id,istream &dir){
    if(id==90)return dispatchBoard();
    if(id==88)return spruce();
    if(id==89)return coating(id);
    if(id<15)return header(id);
    if(id>=16&&id<28)return coating(id);
    if(id>=28&&id<49)return addresses(id,dir);
    if(id>=49&&id<57)return console(id);
    if(id>=57&&id<65)return guide(id);
    if(id>=65&&id<73)return campaign(id);
    return dispatch(id);
}
}
int main(int argc,char**argv){
    if(argc!=4)return 1;
    ifstream directory(argv[3]);
    if(!directory)throw runtime_error("Missing Blackpine directory");
    auto dir=string(argv[1])+"/";
    if(FT_Init_FreeType(&library)||FT_New_Face(library,(dir+"Inter-SemiBold.ttf").c_str(),0,&text)
       ||FT_New_Face(library,(dir+"OverpassMono-Bold.ttf").c_str(),0,&mono))
        throw runtime_error("Cannot open district fonts");
    auto f=gzopen(argv[2],"wb6");
    if(!f)throw runtime_error("Cannot start print run");
    for(int id=0;id<dc::hcPrints::works;id++){
        auto page=draw(id,directory);
        if(gzwrite(f,page.data(),page.size())!=int(page.size()))throw runtime_error("Incomplete print");
    }
    if(directory.peek()!=EOF)throw runtime_error("Blackpine directory exceeds print allocation");
    FT_Done_Face(text);FT_Done_Face(mono);FT_Done_FreeType(library);
    return gzclose(f)==Z_OK?0:1;
}
