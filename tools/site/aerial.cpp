// Orthographic plate from the game's packed 16-byte district stream.
// No camera frustum or fog cut. This is an offline render for the atlas.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <webp/encode.h>
#include <zlib.h>
namespace fs=std::filesystem;
namespace {
using namespace std;
using Byte=unsigned char;
constexpr int scale=8, W=760*scale,H=418*scale;
struct Colour {
    float r,g,b;
    Colour operator*(float v)const{return {r*v,g*v,b*v};}
    Colour operator+(Colour v)const{return {r+v.r,g+v.g,b+v.b};}
};
struct RGB {Byte r,g,b;};
Byte clip(float a){return Byte(clamp(a,0.f,255.f));}
RGB pack(Colour c){return {clip(c.r),clip(c.g),clip(c.b)};}
Colour unpack(RGB c){return {float(c.r),float(c.g),float(c.b)};}
Colour mix(Colour a,Colour b,float v){return a*(1-v)+b*v;}
struct Vertex {
    int16_t x,y,z;
    RGB colour;
    int8_t nx,ny,nz;
    Byte material,u,v,w;
};
static_assert(sizeof(Vertex)==16);
struct P {
    float x,y,h;
    P(Vertex a,float ox,float oz):x((380-(oz+a.z/512.f))*scale),y((209+(ox+a.x/512.f))*scale),h(a.y/512.f){}
};
// The compiler emits vertex intervals as it builds the blocks. Confirm
// each roof against the packed triangles before publishing any plates.
// This makes a shifted, missing or re-angled building a build error.
enum class Family : uint8_t { other, road, fence, crossing, crown, verge, poles, boundary, line, van, field };
enum class Access : uint8_t { none, interior, foyer, sealed };
Family family(string s) {
    if (s=="roads") return Family::road;
    if (s=="canopies") return Family::crown;
    if (s=="grass_and_fronds") return Family::verge;
    if (s=="crossings" || s=="quays" || s=="landings") return Family::crossing;
    if (s=="overhead_lines" || s=="feeder_brackets") return Family::line;
    if (s=="line_poles") return Family::poles;
    if (s=="outer_works" || s=="boundary_returns") return Family::boundary;
    if (s=="fence_runs") return Family::fence;
    if (s=="boot_interiors_and_lids") return Family::van;
    if (s=="relief") return Family::field;
    return Family::other;
}
struct Roof {
    string id;
    int first,end;
    Access access;
    float x,z,w,d,c,s;
    int corners=0;
    float high=0,error=0;
    // An upper deck or an annex can overlap a roof. Test the roof
    // slab itself, independent of any geometry above it.
    bool roof(Vertex a,Vertex b,Vertex e,float ox,float oz) {
        if(a.ny<125 || a.y<3*512 || a.y!=b.y || a.y!=e.y)return false;
        const float pad=access==Access::interior?.25f:.29f;
        const float u=w*.5f+pad, v=d*.5f+pad;
        int bits=0;
        float delta=0;
        for(auto q:{a,b,e}){
            const float dx=(500-(oz+q.z/512.f))-x,dz=(275+(ox+q.x/512.f))-z;
            const float X=dx*c+dz*s,Z=-dx*s+dz*c;
            float er=hypotf(abs(X)-u,abs(Z)-v);
            if(er>.0112f)return false;
            delta=max(delta,er);
            bits|=1<<((X>=0)+2*(Z>=0));
        }
        if(bits!=7 && bits!=11 && bits!=13 && bits!=14)return false;
        if(corners && a.y!=high)return false;
        high=a.y;
        error=max(error,delta);
        corners|=bits;
        return true;
    }
};
vector<Roof> roofs;
vector<Family> groups;
void readIndex(){
    int batches,plots;
    if(!(cin>>batches>>plots) || batches<=0 || plots<=0 || plots>4096)throw runtime_error("Missing mesh index");
    for(int i=0;i<batches;i++){string name;cin>>name;groups.push_back(family(name));}
    for(int i=0;i<plots;i++){
        Roof r{};
        float bearing;string access;
        if(!(cin>>r.id>>r.first>>r.end>>r.x>>r.z>>r.w>>r.d>>bearing>>access)
            || r.first<3 || r.end<=r.first || r.first%3 || r.end%3 || (!roofs.empty() && r.first<roofs.back().end))
            throw runtime_error("Bad plot "+r.id);
        r.access=access=="interior"?Access::interior:access=="foyer"?Access::foyer:Access::sealed;
        r.c=cos(bearing*.017453292519943295);r.s=sin(bearing*.017453292519943295);
        roofs.push_back(r);
    }
}
struct Pixel {float h=-100;RGB c{};Byte m=0;Family group{};Access access{};};
// Independently rasterise the roof faces into an ID buffer. A covered
// centre alone would not prove that the displayed footprint was right.
vector<uint16_t> roofPixels(W*H);
void audit(){
    int n=0,samples=0;
    float error=0;
    for(auto &r:roofs){
        n++;
        if(r.corners!=15)throw runtime_error("No continuous eaves at the declared corners of "+r.id);
        error=max(error,r.error);
        for(int i=-8;i<=8;i++)for(int j=-8;j<=8;j++){
            float u=r.w*i/16.f,v=r.d*j/16.f;
            int x=int((r.x+r.c*u-r.s*v-120)*scale),y=int((r.z+r.s*u+r.c*v-66)*scale);
            if(x<0 || x>=W || y<0 || y>=H || roofPixels[y*W+x]!=n)
                throw runtime_error("Missing roof surface inside "+r.id);
            samples++;
        }
    }
    cout<<"{\"roofs\":"<<n<<",\"samples\":"<<samples<<",\"cornerErrorMm\":"<<ceil(error*10000)/10<<"}\n";
}
vector<Pixel> world(W*H);
vector<RGB> photo(W*H),plan(W*H);
vector<array<Byte,4>> mask(2048*2048);
void triangle(Vertex v,Vertex b,Vertex c,Family family,size_t plot,float ox,float oz){
    P a(v,ox,oz),p(b,ox,oz),q(c,ox,oz);
    const float ux=p.x-a.x,uy=p.y-a.y,vx=q.x-a.x,vy=q.y-a.y,det=ux*vy-vx*uy;
    if(fabs(det)<.001f)return;
    const int l=max(0,int(floor(min({a.x,p.x,q.x})))),r=min(W-1,int(max({a.x,p.x,q.x})));
    const int t=max(0,int(floor(min({a.y,p.y,q.y})))),d=min(H-1,int(max({a.y,p.y,q.y})));
    const float light=clamp(.72f+(.34f*v.ny+.29f*v.nz-.23f*v.nx)/127,.52f,1.22f);
    RGB rgb=pack(unpack(v.colour)*light);
    const uint16_t mark=plot && roofs[plot-1].roof(v,b,c,ox,oz)?plot:0;
    auto access=plot?roofs[plot-1].access:Access::none;
    for(int y=t;y<=d;y++)for(int x=l;x<=r;x++){
        float dx=x+.5f-a.x,dy=y+.5f-a.y;
        float u=(dx*vy-dy*vx)/det,w=(ux*dy-uy*dx)/det;
        if(u<-.00001f||w<-.00001f||u+w>1.00001f)continue;
        auto &s=world[x+y*W];
        float z=a.h+u*(p.h-a.h)+w*(q.h-a.h);
        if(mark)roofPixels[x+y*W]=mark;
        if(z>=s.h)s={z,rgb,v.material,family,access};
    }
}
void readMesh(const string &path){
    gzFile f=gzopen(path.c_str(),"rb");
    if(!f)throw runtime_error("Missing district mesh");
    auto load=[&](void *p,size_t size){if(gzread(f,p,unsigned(size))!=int(size))throw runtime_error("Short stream");};
    float header[2];load(header,sizeof header);
    if(!(header[0]>0&&header[0]<=4096&&header[1]>3&&header[1]<16777216))throw runtime_error("Invalid header");
    vector<float> batches(int(header[0])*6);
    load(batches.data(),batches.size()*4);
    if(groups.size()!=size_t(header[0]))throw runtime_error("Stale mesh index");
    size_t range=0,plot=0;
    int head=3;
    for(size_t j=0;j<groups.size();j++){
        const float *b=batches.data()+j*6;
        if(b[0]!=head || !(b[1]>0) || int(b[1])%3)throw runtime_error("Incomplete draw list");
        head+=int(b[1]);
    }
    if(head!=int(header[1]))throw runtime_error("Unaccounted scenery");
    vector<Vertex> block(3*8192);
    for(int i=0;i<int(header[1]);){
        int n=min(int(header[1])-i,int(block.size()));
        if(n%3)throw runtime_error("Incomplete faces");
        load(block.data(),n*sizeof(Vertex));
        for(int j=i?0:3;j<n;j+=3){
            while(range+1<groups.size() && batches[6*(range+1)]<=i+j)range++;
            while(plot<roofs.size() && roofs[plot].end<=i+j)plot++;
            // Use the actual near-detail meshes. Never superimpose
            // a second low-detail tree or the clip-space sky triangle.
            if(batches[6*range+5]==2)continue;
            const auto lot=(plot<roofs.size() && roofs[plot].first<=i+j)?plot+1:0;
            triangle(block[j],block[j+1],block[j+2],groups[range],lot,batches[6*range+2],batches[6*range+3]);
        }
        i+=n;
    }
    load(mask.data(),mask.size()*4);
    if(gzgetc(f)!=-1 || !gzeof(f) || gzclose(f)!=Z_OK)throw runtime_error("Bad mesh");
}
float noise(unsigned x,unsigned y){
    unsigned n=0xe8723b17u*x^(y*0x1217cdadu);
    n=(n^(n>>15))*0x7feb352du;
    return (n>>8)/16777216.f;
}
float height(int x,int y){return world[clamp(y,0,H-1)*W+clamp(x,0,W-1)].h;}
// Both treatments consume the same visible fragment at the same
// sample centre. The ground lookup uses the gameplay UV transform
// and bilinear filtering of the actual 2048² RGBA survey texture.
array<float,4> pavement(int x,int y){
    float tx=(.5f*(x*2+1)/scale-209)*2+1023.5f;
    float ty=(380-.5f*(y*2+1)/scale)*2+1023.5f;
    int u=int(tx),v=int(ty);
    float dx=tx-u,dy=ty-v;
    int i=v*2048+u;
    array<float,4> value;
    for(int k=0;k<4;k++){
        float a=mask[i][k]*(1-dx)+mask[i+1][k]*dx;
        float b=mask[i+2048][k]*(1-dx)+mask[i+2049][k]*dx;
        float t=(a+(b-a)*dy)/255;
        if(k){
            t=clamp((t-.085f)/.845f,0.f,1.f);
            t=t*t*(3-2*t);
        }
        value[k]=t;
    }
    return value;
}
float tone(RGB c){return (.3f*c.r+.58f*c.g+.12f*c.b)/255;}
Colour ink(int x,int y,const Pixel &p,const array<float,4> &m,float sun,float grain,float fine,float edge,float cavity){
    const float luminance=tone(p.c);
    Colour col;
    constexpr Colour outline{16,19,29};
    if(p.access!=Access::none){
        // Ink the real vents, parapets and clerestories. The three washes
        // communicate how much of each block can be entered.
        Colour paper=p.access==Access::interior?Colour{237,128,106}:
            p.access==Access::foyer?Colour{139,186,161}:Colour{189,170,149};
        col=paper*(.87f+.33f*min(.67f,luminance));
        if(luminance>.28f)col=mix(col,{249,223,173},min(.57f,luminance-.2f));
        if(p.m==1)col=mix(col,unpack(p.c)*1.72f,.62f);
    }else if(p.m==2){
        float slope=clamp((height(x-4,y-4)-height(x+4,y+4))*.13f,-.09f,.09f);
        float hill=clamp(p.h/12.f,0.f,1.f);
        col=mix({47,64,58},{93,107,79},hill+.09f)*(1+slope+fine*.078f);
        float contour=abs(p.h*.8f-round(p.h*.8f));
        if(p.h>.06f && contour<.048f)col=mix(col,{184,162,103},.29f*(1-contour/.048f));
        col=mix(col,{162,138,97},m[2]);
        col=mix(col,{120,116,111},m[3]);
        col=mix(col,{79,79,92},m[1]);
        float rim=max({m[1]*(1-m[1]),m[3]*(1-m[3]),m[2]*(1-m[2])*.7f});
        col=col*(1-.99f*rim);
    }else if(p.m==6){
        const bool rim=world[max(0,y-2)*W+x].m!=6 || world[min(H-1,y+2)*W+x].m!=6 ||
                       world[y*W+max(x-2,0)].m!=6 || world[y*W+min(W-1,x+2)].m!=6;
        col=rim?Colour{68,124,139}:Colour{13,45,65}*(.95f+.2f*noise(x/23,y/2));
    }else if(p.group==Family::crown || p.group==Family::verge || p.m==4){
        col=mix({23,47,42},{78,110,76},min(1.f,.085f+1.7f*luminance+fine*.1f));
    }else if(p.group==Family::fence || p.group==Family::boundary){
        col=mix({152,131,109},{235,204,154},luminance);
    }else if(p.group==Family::line){
        col={28,25,30};
    }else if(p.group==Family::road || p.group==Family::crossing){
        col=mix({84,80,85},{223,196,153},min(1.f,luminance*1.27f));
    }else{
        col=mix({88,80,76},{213,184,126},min(1.f,luminance*1.28f));
        col=mix(col,unpack(p.c)*1.63f,.44f);
        if(p.m==1)col=mix(col,unpack(p.c)*1.86f,.68f);
    }
    float dim=.62f+sun*.38f;
    col=col*(dim+grain*.067f);
    float line=0;
    for(auto [dx,dy]:array<pair<int,int>,4>{{{1,0},{0,1},{-1,0},{0,-1}}}){
        const Pixel &q=world[clamp(y+dy,0,H-1)*W+clamp(x+dx,0,W-1)];
        float contrast=abs(luminance-tone(q.c));
        if(p.access!=q.access)line=max(line,.98f);
        else if(p.access!=Access::none || p.group==Family::road)line=max(line,min(.79f,contrast*1.94f));
        if(p.group!=q.group && (q.group==Family::fence||p.group==Family::fence))line=max(line,.55f);
    }
    float relief=clamp(max(.92f*edge,.73f*cavity)-.024f,0.f,.92f);
    return mix(col,outline,max(line,relief));
}
void print(){
    // Sun from the upper left. Carry the horizon a row at a time. Two
    // adjacent traces give a small penumbra on a crane or a tree crown.
    vector<float> skyline(W+2,-100),prev=skyline;
    for(int y=0;y<H;y++){
        for(int x=0;x<W;x++){
            int pos=y*W+x;
            const auto &p=world[pos];
            if(p.h<-30)throw runtime_error("Empty pixels");
            float shadow=max(prev[x]-.174f,prev[x+1]-.232f);
            skyline[x+1]=max(p.h,shadow);
            const float sun=1.f-.49f*clamp((shadow-p.h)*1.8f,0.f,1.f);
            const float grain=noise(x,y)-.5f,fine=noise(x/3,y/3)-.5f;
            Colour col=unpack(p.c);
            const auto m=pavement(y,x);
            float ao=.71f+.29f*m[0];
            if(p.m==2){
                const float slope=height(x-4,y-4)-height(x+4,y+4);
                float hill=clamp(p.h/11,0.f,1.f);
                col=mix({41,75,67},{118,136,86},hill*.8f+.13f);
                col=col*(1+slope*.137f+fine*.11f);
                col=mix(col,{161,133,96},m[2]);
                col=mix(col,{138,136,136},m[3]);
                col=mix(col,{74,77,90},m[1]);
            }else if(p.m==6){
                col=Colour{16,63,85}*(.92f+noise(x/11,y/2)*.22f);
            }else if(p.m==1){
                col=col*1.54f;
            }else if(p.m==4){
                col=mix(col,{43,92,61},.42f);
            }else{
                // Lift the shadow side of felt roofs without washing out
                // the bright ventilators and rails along the ridge.
                float roof=clamp(p.h*.232f,0.f,1.f);
                col=col*(.93f+.125f*roof)+Colour{31,32,35}*roof;
                ao=1;
            }
            float edge=0,cavity=0;
            for(int k:{-1,1}){
                edge=max({edge,p.h-height(x+k,y),p.h-height(x,y+k)});
                cavity+=max({0.f,height(x+k*3,y)-p.h,height(x,y+k*3)-p.h});
            }
            col=col*(p.m==1?1:ao*sun);
            col=col*(1.f-.38f*min(1.f,edge*1.26f))*(1.f-.19f*min(1.f,cavity));
            col=col+Colour{9,12,20}*(1.21f-sun*.7f+grain*.55f);
            photo[pos]=pack(col);
            plan[pos]=pack(ink(x,y,p,m,sun,grain,fine,edge,cavity));
        }
        swap(skyline,prev);
    }
}
void save(const vector<RGB> &plate,const fs::path &file,int x,int y,int step){
    const int w=W/4,h=H/4;
    vector<RGB> chips(w*h);
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        Colour sum{};
        for(int dy=0;dy<step;dy++)for(int dx=0;dx<step;dx++)
            sum=sum+unpack(plate[(y+j*step+dy)*W+x+i*step+dx]);
        chips[j*w+i]=pack(sum*(1.f/(step*step)));
    }
    Byte *buf=nullptr;
    size_t len=WebPEncodeRGB(reinterpret_cast<Byte*>(chips.data()),w,h,3*w,step==1?88:91,&buf);
    ofstream f(file,ios::binary);
    if(!len||!f.write(reinterpret_cast<char*>(buf),len))throw runtime_error("Plate export failed");
    WebPFree(buf);
}
}
int main(int argc,char **argv){
    if(argc!=4)return 1;
    fs::path dir=argv[2];
    fs::create_directories(dir);
    readIndex();
    readMesh(argv[1]);
    audit();
    print();
    for(bool paper:{false,true}){
        const std::string name=std::string(argv[3])+(paper?"-plan":"-air");
        const auto &plate=paper?plan:photo;
        save(plate,dir/(name+".webp"),0,0,4);
        for(int i=0;i<4;i++)for(int j=0;j<4;j++)
            save(plate,dir/(name+"-"+std::to_string(i)+std::to_string(j)+".webp"),i*W/4,j*H/4,1);
    }
}
