// Bake the field map when a playable district changes. The atlas and this
// print use the same roof audit, draw ranges and orthographic projection.
#include "overhead.hpp"

namespace {
using namespace dc::sheet;
constexpr int step=W/cols;
static_assert(step==3 && H==step*rows);

// Reserve the bright cyan and yellow inks for live symbols. Pavements and
// roads have distinct weights, even on the unlabelled overview.
constexpr Colour inks[]={
    {36,71,69},{63,82,103},{10,62,110},{66,118,85},{198,108,99},
    {138,111,129},{160,177,184},{95,116,134},{188,160,117},{243,201,140}
};
constexpr Colour black{8,16,29};
Colour wash(Ink ink,float value){
    return mix(black,inks[ink],clamp(value,0.f,1.f));
}
Ink pigment(const Pixel &p){
    if(p.access!=Access::none)return p.access==Access::sealed?Shutter:OpenRoof;
    if(p.group==Family::crown)return Tree;
    if(p.group==Family::verge)return Verge;
    switch(p.m){
        case 1:return Lamp;
        case 2:case 134:return Soil;
        case 3:return Street;
        case 4:case 87:case 148:return Tree;
        case 6:return Water;
        case 90:return Verge;
        case 91:return Yard;
        default:return Steel;
    }
}
Byte printAt(int x,int y){
    if(!inside[y*W+x])return 0;
    const auto &p=world[y*W+x];
    if(p.group==Family::crossing)return Byte(16*Lamp+14);
    Ink ink=pigment(p);
    const float light=tone(p.c);
    float value=.68f+.66f*light;
    if(ink==Soil){
        const auto m=pavement(x,y);
        if(m[1]>.42f)ink=Street;
        else if(m[3]>.5f || m[2]>.45f)ink=Yard;
        value=.8f+.18f*m[0];
    }
    if(ink==Water)value=.67f+((x+y*2)%87<7?.33f:0.f);
    if(ink==Tree)value=.43f+light*1.66f;
    if(ink==Yard)value=.89f+clamp(p.h*.025f,-.1f,.1f);
    if(ink==OpenRoof || ink==Shutter){
        value=.77f+.47f*light;
        if(p.m==1)value=1;
        if(ink==Shutter && (x+y)%42<6)value-=.22f;
    }
    // Heavy outer contour, thin parapets, and a short shadow to the south
    // east. Work in survey samples so these survive the reduction to 4 px/m.
    int edge=0;
    float crease=0;
    for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
        int u=clamp(x+dx*step,0,W-1),v=clamp(y+dy*step,0,H-1);
        const auto &q=world[v*W+u];
        if(q.access!=p.access || (q.m==6)!=(p.m==6))edge++;
        if(p.h-q.h>.22f)crease=max(crease,min(1.f,p.h-q.h));
    }
    float cast=clamp((height(x-9,y-12)-p.h)*.41f,0.f,1.f);
    value*=1-.39f*cast;
    value*=1-.68f*crease;
    if(edge>0){
        if(ink==Water)return Byte(Verge*16+11);
        value*=max(.13f,1.f-edge*.26f);
    }
    return Byte(16*int(ink)+clamp(int(value*15+.5f),0,15));
}
void saveChart(const char *name){
    vector<Byte> out(palette+cols*rows);
    for(int ink=0;ink<int(size(inks));ink++)for(int j=0;j<16;j++){
        auto c=pack(wash(Ink(ink),j/15.f));
        int k=3*(ink*16+j);
        out[k]=c.r;out[k+1]=c.g;out[k+2]=c.b;
    }
    for(int y=0;y<rows;y++)for(int x=0;x<cols;x++)
        out[palette+y*cols+x]=printAt(x*step+step/2,y*step+step/2);
    gzFile file=gzopen(name,"wb9");
    if(!file)throw runtime_error("Cannot open map sheet");
    const auto n=gzwrite(file,out.data(),unsigned(out.size()));
    if(gzclose(file)!=Z_OK || n!=int(out.size()))throw runtime_error("Cannot write complete map sheet");
}
}

int main(int argc,char **argv){
    if(argc!=3 && argc!=4)return 1;
    survey(argv[1],argc==4?argv[3]:"");
    saveChart(argv[2]);
}
