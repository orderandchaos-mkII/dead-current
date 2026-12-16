#pragma once
// Offscreen workshop view. The mesh stream is the same one the world uses.
// Render with the native turntable and font atlas. No screenshot compositing.
#include "stills.hpp"
#include <cctype>
namespace dc {
inline void propSheet(App &app,const string &folder,int target) {
    struct Study {
        string label;
        vector<Vertex> mesh;
        V3 span;
        bool vehicle;
        float x,y,w,h;
    };
    auto &r=app.scene;
    auto &ui=app.ui;
    std::ifstream in(folder+"props.bin",std::ios::binary);
    auto read=[&](void *p,size_t n) {
        if(!in.read(static_cast<char *>(p),n))throw std::runtime_error("Truncated prop sheet input");
    };
    char magic[4];uint32_t count;
    read(magic,4);read(&count,4);
    if(std::memcmp(magic,"DCP1",4)||count<11||count>512)throw std::runtime_error("Invalid prop sheet");
    vector<Study> all(count);
    for(int i=0;i<int(count);i++){
        auto &s=all[i];
        char name[24]{};
        uint32_t triangles;
        read(name,sizeof(name));read(&triangles,4);
        if(!triangles||triangles>8192||!name[0]||name[23])throw std::runtime_error("Malformed study");
        const string key=name;
        s.label=key;
        for(char &ch:s.label)ch=ch=='-'?' ':std::toupper(static_cast<unsigned char>(ch));
        s.vehicle=key=="saloon"||key=="motorbike"||key=="tractor"||key=="truck"||
                  key=="van"||key=="garbage-truck";
        // Turn road vehicles to favour the long side and look down on the
        // small countertop pieces to keep the controls or labels visible.
        const float angle=s.vehicle?1.037f:i==6?.154f:i==7?.561f:i==10?.436f:.525f;
        float tilt=i==10?.19f:.232f;
        if(key=="vhs"||key=="ashtray"||key=="hymnal"||key=="drain-grate"||key=="oil-pan"||
            key=="hatch"||key=="pipe-bend"||key=="pipe-offset"||key=="pipe-return"||
            key=="pipe-tee"||key=="pipe-cross")tilt=.83f;
        if(key=="rotary-phone"||key=="till"||key=="market-scale"||key=="lectern"||
           key=="shopping-basket"||key=="milk-crate"||key=="font"||key=="pallet")tilt=.512f;
        const float a=std::cos(angle),b=std::sin(angle),c=std::cos(tilt),d=std::sin(tilt);
        auto rot=[&](V3 p){
            float z=b*p.x+a*p.z;
            return V3{a*p.x-b*p.z,c*p.y-d*z,d*p.y+c*z};
        };
        V3 lo{99,99,99},hi{-99,-99,-99};
        s.mesh.resize(3*triangles);
        for(auto &v:s.mesh) {
            float values[10];
            read(values,sizeof(values));
            v.paint={values[0],values[1],values[2]};
            v.p=rot(v.paint);
            v.c={values[3],values[4],values[5]};
            v.n=rot({values[6],values[7],values[8]});
            v.material=values[9];
            lo={std::min(lo.x,v.p.x),std::min(lo.y,v.p.y),std::min(lo.z,v.p.z)};
            hi={std::max(hi.x,v.p.x),std::max(hi.y,v.p.y),std::max(hi.z,v.p.z)};
        }
        const V3 mid=(lo+hi)*.5f;
        s.span=hi+lo*(-1.f);
        for(auto &v:s.mesh)v.p=v.p+mid*(-1.f);
    }
    const int height=target*5/6;
    ui.w=2160;ui.h=ui.clipBottom=1800;ui.clipTop=0;
    r.displayWidth=target;r.displayHeight=height;r.outline=2;
    r.resize(1216,1088);
    constexpr Color paper{.934f,.862f,.725f},pale{.89f,.832f,.783f},fuchsia{.96f,.247f,.476f};
    constexpr Color tones[]{{.274f,.235f,.411f},{.177f,.358f,.356f},{.381f,.214f,.313f}};
    auto number=[](int n){return (n<10?"0":"")+std::to_string(n);};
    Sheet sheet(target,height);
    int page=0;
    for(int start=0;start<int(count);){
        ++page;
        // Keep the original launch plate, including the double-width shell.
        // Later runs stay in file order, with wider cards for vehicle profiles.
        const bool first=page==1,road=all[start].vehicle;
        const int columns=road?2:4;
        int end=first?11:start;
        if(!first)while(end<int(count)&&end-start<columns*3&&all[end].vehicle==road)++end;
        const int n=end-start,rows=(n+columns-1)/columns;
        const float rowHeight=1491.f/rows;
        glBindFramebuffer(GL_FRAMEBUFFER,0);
        glViewport(0,0,target,height);
        glDisable(GL_DEPTH_TEST);
        glClearColor(.069f,.057f,.112f,1);
        glClear(GL_COLOR_BUFFER_BIT);
        ui.data.clear();
        ui.text(58,44,"DEAD CURRENT",44,paper);
        ui.text(2102,45,"KESTREL    /    SILT MARSH",31,mint,1);
        ui.rect(58,104,2044,3,tones[0]);
        ui.text(55,127,"DISTRICT PROPS",73,paper);
        ui.text(2102,161,"NATIVE MESH STUDIES    /    "+number(page),28,pale,1);
        int total=0,i=start;
        for(int row=0;row<rows;row++){
            // Distribute a short last page evenly instead of leaving empty cells.
            const int remaining=rows-row;
            const int cells=first?4:(end-i+remaining-1)/remaining;
            const float stride=2064.f/cells;
            for(int col=0;col<cells&&i<end;col++,i++){
                auto &s=all[i];
                const int triangles=int(s.mesh.size()/3);
                total+=triangles;
                const float x=58+col*stride,y=231+row*rowHeight;
                const float w=i==10?1012:stride-20,h=rowHeight-88;
                const Color tone=tones[(start+col+row*2)%3];
                const float band=(h/409)*7.63f;
                for(int k=0;k<54;k++)
                    ui.rect(x,y+k*band,w,band+.14f,tone*(.886f+.213f*k/53));
                ui.rect(x+17,y+16,17,2,paper,.64f);
                ui.rect(x+17,y+16,2,17,paper,.64f);
                ui.rect(x+w-34,y+h-17,17,2,paper,.64f);
                ui.rect(x+w-19,y+h-31,2,16,paper,.64f);
                ui.text(x+w-26,y+20,number(i+1),24,pale,1);
                ui.rect(x,y+h,w,70,{.11f,.094f,.166f});
                ui.rect(x,y+h,6,70,i%2?mint:fuchsia);
                const string cost=std::to_string(triangles)+" TRI";
                const float size=std::min(29.f,(w-68-ui.measure(cost,22))/ui.measure(s.label,1));
                ui.text(x+24,y+h+19+(29-size)*.5f,s.label,size,paper);
                ui.text(x+w-19,y+h+23,cost,22,pale,1);
                s.x=x;s.y=y;s.w=w;s.h=h;
                const float fit=std::min({(first?1.71f:1.88f)*w/h/s.span.x,
                                          (first?1.548f:1.765f)/s.span.y,3.64f/s.span.z});
                for(auto &v:s.mesh) {
                    v.p=v.p*fit+V3{0,1.115f,0};
                    v.paint=v.paint*fit;
                }
            }
        }
        ui.text(58,1738,"FIELD EQUIPMENT    /    INK PASS",23,pale);
        ui.text(2102,1738,std::to_string(n)+(n==1?" MODEL":" MODELS")+"    /    "+
                std::to_string(total)+" TRIANGLES",23,mint,1);
        ui.flush();
        for(int j=start;j<end;j++){
            auto &s=all[j];
            r.data.swap(s.mesh);
            r.previewMesh(s.x*.4f,s.y*.4f,s.w*.4f,s.h*.4f);
        }
        sheet.take(0,0,target,height);
        sheet.save(folder+"props"+(first?"":"-"+std::to_string(page)));
        start=end;
    }
}
} // namespace dc
