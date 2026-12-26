// Bake the field map when a playable district changes. The atlas and this
// print use the same roof audit, draw ranges and orthographic projection.
#include "overhead.hpp"
#include "../../src/map-sheet.hpp"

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
// Recolour only tall top faces inside the authored crown. Kerbs, sheet
// metal, parked vehicles and low cover retain their own print beneath it.
void trees(){
    int count;
    if(!(cin>>count) || count<0 || count>10000)throw runtime_error("Missing trees");
    for(int j=0;j<count;j++){
        float x,z,r;
        if(!(cin>>x>>z>>r) || r<=0 || r>14)throw runtime_error("Invalid tree");
        x=(x+halfW)*scale;z=(z+halfH)*scale;r*=scale;
        float ground=height(x,z);
        for(int i=0;i<12;i++){
            float a=i*.523599f;
            ground=min(ground,height(x+r*cos(a),z+r*sin(a)));
        }
        for(int b=max(0,int(z-r));b<H && b<=z+r;b++)for(int a=max(0,int(x-r));a<W && a<=x+r;a++){
            auto &p=world[b*W+a];
            if(p.m==13 && p.h>ground+1.6f && (x-a)*(x-a)+(z-b)*(z-b)<=r*r)p.group=Family::crown;
        }
    }
}
// The foot of a high-rise can be shallower than its roof. Printing the
// whole roof as closed would hide the four-metre passages under it.
void podiums(){
    int count;
    if(!(cin>>count) || count<=0 || count>4096)throw runtime_error("Missing podiums");
    for(int i=0;i<count;i++){
        float x,z,w,d,cx,cz,width,depth,top;
        if(!(cin>>x>>z>>w>>d>>cx>>cz>>width>>depth>>top) ||
            width<=0 || depth<=0 || top<=0 || abs(cx-x)*2+width>w+.01f || abs(cz-z)*2+depth>d+.01f)
            throw runtime_error("Invalid podium");
        int x0=int(ceil((x+halfW-w*.5f)*scale-.5f)),x1=int(ceil((x+halfW+w*.5f)*scale-.5f));
        int z0=int(ceil((z+halfH-d*.5f)*scale-.5f)),z1=int(ceil((z+halfH+d*.5f)*scale-.5f));
        if(x0<0 || x1>W || z0<0 || z1>H)throw runtime_error("Off-sheet podium");
        for(int v=z0;v<z1;v++)for(int u=x0;u<x1;u++){
            auto &p=world[v*W+u];
            if(p.h<4.f || roofPixels[v*W+u])throw runtime_error("Missing or overlapping tower base "+to_string(i));
            if(abs((u+.5f)/scale-halfW-cx)*2<=width && abs((v+.5f)/scale-halfH-cz)*2<=depth)
                p.access=Access::sealed;
            else p.group=Family::verge;
        }
    }
}
// Check all pitched sheds against the actual highest face at every
// sample. The long clerestories should remain readable as strips of
// different values, with one colour for the whole traversable building.
void works(){
    int count;
    if(!(cin>>count) || count<1 || count>512)throw runtime_error("Missing sheds");
    for(int i=0;i<count;i++){
        float x,z,w,d,eave;
        if(!(cin>>x>>z>>w>>d>>eave) || min(w,d)<7 || eave<4)throw runtime_error("Invalid shed");
        int u0=int(ceil((x+halfW-w*.5f)*scale-.5f)),u1=int(ceil((x+halfW+w*.5f)*scale-.5f));
        int v0=int(ceil((z+halfH-d*.5f)*scale-.5f)),v1=int(ceil((z+halfH+d*.5f)*scale-.5f));
        if(u0<0 || v0<0 || u1>W || v1>H)throw runtime_error("Off-sheet shed");
        for(int v=v0;v<v1;v++)for(int u=u0;u<u1;u++){
            auto &p=world[v*W+u];
            if(p.h<eave-.5f || p.access!=Access::none)
                throw runtime_error("Incomplete or overlapping production roof "+to_string(i));
            p.access=Access::interior;
        }
    }
    if(!(cin>>count) || count<1 || count>4096)throw runtime_error("Missing works entrances");
    for(int i=0;i<count;i++){
        float x,z,w,dx,dz;
        if(!(cin>>x>>z>>w>>dx>>dz)||w<1||w>14||abs(dx*dx+dz*dz-1)>.001f)
            throw runtime_error("Invalid entrance");
        // Short ivory stroke at the inside edge of every open bay. A
        // powered shutter still has its live marker on top of the chart.
        const int mx=int((x+halfW)*scale),my=int((z+halfH)*scale),r=int(w*.5f*scale)+10;
        int marks=0;
        for(int v=max(0,my-r);v<min(H,my+r);v++)for(int u=max(0,mx-r);u<min(W,mx+r);u++){
            auto &p=world[v*W+u];
            float a=(u+.5f)/scale-halfW-x,b=(v+.5f)/scale-halfH-z;
            float off=a*dx+b*dz;
            if(p.access==Access::interior && off> -1.11f && off<.08f && abs(a*dz-b*dx)<w*.47f){
                p.group=Family::crossing;
                marks++;
            }
        }
        if(!marks)throw runtime_error("Entrance misses roof "+to_string(i));
    }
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
    if(argc==4 && (string(argv[3])=="H" || string(argv[3])=="P")){
        const float k=dc::sheet::extent(string(argv[3])=="P"?4:3);
        scale/=k; halfW*=k; halfH*=k;
    }
    readIndex();
    readMesh(argv[1]);
    audit();
    trees();
    if(argc==4 && string(argv[3])=="H")podiums();
    for(int j=0;j<W*H;j++)if(roofPixels[j])world[j].access=roofs[roofPixels[j]-1].access;
    if(argc==4 && string(argv[3])=="P")works();
    saveChart(argv[2]);
}
