#pragma once
#include "press.hpp"

// Age the print on the plate before it goes through the ordinary mip chain.
// All distances are in panel heights. A 4:1 strip and a square poster get
// round fixings, vertical runs and chips with the same physical proportions.
namespace {
enum class Stock { enamel, works, paper, vinyl, label };
namespace wear {
float unit(float x){return clamp(x,0.f,1.f);}
float roll(float a,float b,float x){
    float t=unit((x-a)/(b-a));
    return t*t*(3-2*t);
}
float fleck(int x,int y,int seed){return float(hashXY(x,y,seed)&1023)/1023.f;}
float field(float x,float y,int seed){
    int i=int(floorf(x)),j=int(floorf(y));
    float u=roll(0,1,x-i),v=roll(0,1,y-j);
    float a=fleck(i,j,seed),b=fleck(i,j+1,seed);
    return (1-v)*(a+(fleck(i+1,j,seed)-a)*u)+v*(b+(fleck(i+1,j+1,seed)-b)*u);
}
// Separate broad bands of shade, like the other drawn surfaces. This also
// keeps the cost of packaging the prints down in the browser release.
Ink glaze(Ink top,Ink ground,float amount){
    return mix(top,ground,min(255,int(unit(amount)*16+.5f)*16));
}
struct Panel {
    const Stock kind;
    const int seed;
    const float width,age;
    const bool mill=kind==Stock::works;
    const bool paper=kind==Stock::paper || kind==Stock::label;
    const bool fastened=kind==Stock::enamel || mill;
    const float rainSide=fleck(5,1,seed);
    const float scarSide=fleck(7,1,seed);
    const float damageX=width*(.06f+.88f*fleck(0,1,seed));
    const float damageY=.07f+.86f*fleck(1,1,seed);
    const float slope=(fleck(2,1,seed)-.5f)*.54f;
    const float scar=.11f+.29f*fleck(3,1,seed);

    Ink ageInk(Ink ink,float u,float v,int i,int j) const {
        const float x=u*width,y=v;
        // Dust trapped by the lip, splash above the lower rail and runs
        // under the high edge. Only a few rivulets travel the full height.
        float damp=field(x*4,y*3,seed);
        float chips=field(x*19,y*22,seed+1);
        float grit=field(x*89,y*93,seed+2);
        float dust=fleck(i,j,seed+3);
        float rag=.41f*(chips-.5f)+.39f*(grit-.5f)+.20f*(dust-.5f);
        float fall=field(x*37+rag*.45f,y*1.7f,seed+4);
        float run=field(x*112+rag*.91f,y*3,seed+5);
        float wind=roll(.23f,.77f,rainSide>.5f?u:1-u);
        float shelter=roll(.19f,.69f,damp+.18f*wind);
        float leak=roll(.39f,.81f,fall*.76f+run*.24f-.25f*y);
        float wick=roll(.54f,.91f,run-.11f*y);
        float toe=roll(.72f,1.09f,y+(damp-.5f)*.33f+rag*.21f);
        float lip=roll(.19f,0,y+rag*.15f-.12f*leak);
        float border=min(min(x,width-x),min(y,1-y));
        float corners=min(x,width-x)+min(y,1-y);
        float scale=age*(.77f+.35f*damp);
        float rain=(.39f*leak+.26f*wick)*(.37f+.72f*shelter);
        float dirt=scale*(.068f+.31f*lip+.45f*toe+rain+.15f*rag);
        float rust=0;
        if(fastened){
            float dx=min(x,width-x)-.037f;
            float dy=min(y,1-y)-.041f;
            float d=dx*dx+dy*dy;
            // Rain carries oxide down from the top screws. A fine bright
            // crescent on one side of each pit catches the light.
            float drip=abs(dx+.004f*(fall-.5f)+.009f*rag);
            float streak=roll(.042f,.001f,drip+.012f*y)*roll(.85f,.12f,y+rag*.36f);
            rust=scale*(streak+.27f*roll(.006f,.0f,d));
            dirt+=.31f*rust;
            if(d<.00029f)return dy<-.006f?0x838483:0x231F21;
        }
        // Chalked pigments and a smoke film. Pale enamel yellows, black
        // ink goes grey at the sunward edge. Keep some clean colour islands.
        float bleach=scale*(.051f+.20f*roll(.39f,.94f,damp+.13f*rag-.11f*y));
        Ink paint=glaze(ink,paper?0xD1BC94:0xB9B29D,bleach);
        paint=glaze(paint,mill?0x201C21:0x1B2226,dirt);
        paint=glaze(paint,0x763C22,.66f*rust);

        // A dragged load, a scrape through the backing, or one torn corner.
        // Break up the scar along its length so it skips across high spots.
        float dx=x-damageX,dy=y-damageY-dx*slope;
        float scratch=roll(scar,.0f,abs(dx))*roll(.019f,.003f,abs(dy+rag*.013f));
        float lipWear=roll(.10f,.0f,border)*(.13f+.62f*shelter);
        float notch=roll(.28f,.02f,corners+.09f*rag)*(.13f+.42f*wind+.23f*damp);
        float scuff=roll(.11f,0,abs(dy))*roll(scar,.0f,abs(dx));
        float damage=max(lipWear,notch)+.18f*rust;
        damage+=(.31f*scuff+.73f*scratch)*roll(.15f,.54f,scarSide);
        if(paper){
            // Lift a corner off an older pasted sheet. Keep the dry fibre
            // of the tear lighter than the grime and the paper underneath.
            float tear=damageX<width*.5f?x:width-x;
            tear+=(.66f+.6f*wind)*(damageY<.5f?y:1-y);
            float size=(kind==Stock::label?.12f:.19f)*(.42f+rainSide);
            damage=max(damage*.68f,roll(size,.0f,tear+.086f*rag));
            float fold=abs(v-.5f+dx*.006f+.004f*rag);
            paint=glaze(paint,0xE0CEAF,age*.26f*roll(.009f,.0f,fold));
        }
        float loss=age*(damage+.39f*rag+.23f*(damp-.5f))+.41f*rag;
        if(loss>.44f){
            Ink under=paper?0xD5C9A9:kind==Stock::vinyl?0xB0B7AB:0x935534;
            Ink core=0x373B3F;
            if(paper){
                core=chips+.49f*grit>.87f?0x706455:0x484448;
            }else if(fastened && grit+damp>1.13f){
                core=chips>.48f?0x6F3A25:0x4B3029;
            }
            if(scratch>.15f && !paper)core=grit>.47f?0xA8A7A1:0x4A5258;
            paint=glaze(paint,under,roll(.44f,.53f,loss));
            paint=glaze(paint,core,roll(.53f,.60f,loss));
        }
        return paint;
    }
};
}

Sheet worn(Print &a,int id,Stock kind,float exposure,int rows=1,int count=1){
    Sheet out=a.finish(id);
    int h=edge/rows;
    for(int row=0;row<count;row++){
        // Each address has its own rainfall and knock marks. Never run
        // across a cut in a sheet or into the stock-room strips below it.
        int key=731+id*117+row*19+int(kind)*3133;
        float age=exposure*(.79f+.34f*wear::fleck(8,9,key));
        wear::Panel panel{kind,key,float(a.w*rows)/a.h,age};
        for(int j=0;j<h;j++)for(int i=0;i<edge;i++){
            auto *p=out.data()+3*((row*h+j)*edge+i);
            const Ink base=(Ink(p[0])<<16)|(Ink(p[1])<<8)|p[2];
            auto c=panel.ageInk(base,(i+.5f)/edge,(j+.5f)/h,i,j);
            p[0]=uint8_t(c>>16);p[1]=uint8_t(c>>8);p[2]=uint8_t(c);
        }
    }
    return out;
}
}
