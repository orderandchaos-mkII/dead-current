#pragma once
#include "poses.hpp"
#include "type.hpp"
#include <cstdio>
#include <sstream>
#include <iomanip>
#include <limits>

namespace dc::turntable {
// The archive's orthographic lens and material pass draw both figures.
// Only the physical sweep, projected shadows and two captions are studio art.
constexpr float tilt=.113f, up=.99359499f;
constexpr float aspect=16.f/9;
inline V3 lift(V3 p) {return {p.x,up*p.y-tilt*p.z,tilt*p.y+up*p.z};}

struct Bounds {
    float lo=1.e5f,hi=-1.e5f,left=1.e5f,right=-1.e5f,z=0;
    void take(V3 p) {
        if(!std::isfinite(p.x+p.y+p.z))throw std::runtime_error("Invalid joint transform");
        lo=std::min(lo,p.y);hi=std::max(hi,p.y);
        left=std::min(left,p.x);right=std::max(right,p.x);
        z=std::max(z,std::abs(p.z));
    }
};
struct Plate {
    const Subject &s;
    std::vector<Vertex> still, action;
    float scale=1,base=.15f,depth=1;
    float offsets[2]={};
    Beat cue{};
    static V3 yaw(V3 p,float c,float d) {return {c*p.x+d*p.z,p.y,c*p.z-d*p.x};}
    float angle(int f)const {return 2*pi*f/s.length();}
    explicit Plate(App &app,const Subject &subject):s(subject) {
        auto &data=app.scene.data;
        if(s.group!=Horror) {
            // The native exporter, rig file and archive are ordered differently.
            const int files[]={3,4,21,25,5,6,7,8};
            if(string(folio::stems[files[s.style]])!=s.slug)throw std::runtime_error("Outfit name mismatch");
        }
        if(s.group==Horror && s.style==9) {
            data.clear();
            app.scene.manifestation(9,0,.44f);
        } else pose(app,s,0);
        still=data;
        // Bound the entire continuous turn with each vertex's radial sweep.
        // Use all attack frames to avoid zoom, drift and clipped fingertips.
        Bounds a,b;
        for(const auto &v:still) {
            const auto p=v.p;
            float radius=std::hypot(p.x,p.z);
            a.take(lift({-radius,p.y,radius}));
            a.take(lift({radius,p.y,-radius}));
        }
        for(int f=0;f<s.length();f++) {
            const auto shot=pose(app,s,f);
            float c=std::cos(shot.angle),d=std::sin(shot.angle);
            for(const auto &v:data)b.take(lift(yaw(v.p,c,d)));
        }
        // Keep a common ruler, floor and centre of rotation. Centre a very
        // asymmetric attacking pose once, never pan the camera during a shot.
        const float top=std::max(a.hi,b.hi),bottom=std::min(a.lo,b.lo);
        const float w=std::max(a.right-a.left,b.right-b.left);
        offsets[1]=.5f*(b.left+b.right);
        scale=std::min(.746f/(top-bottom),.787f/w);
        base=.504f-.5f*(top+bottom)*scale;
        depth=std::min(1.f,.807f/(scale*std::max(a.z,b.z)));
        data.clear();
        std::cerr<<s.slug<<" | height "<<int((a.hi-a.lo)*scale*100)<<"%, moving "
                 <<int((b.hi-b.lo)*scale*100)<<"%, width "<<int(w*scale*100)<<"% of frame height"
                 <<" | floor "<<base<<" depth "<<depth<<std::endl;
    }
    void setup(App &app,int f) {
        cue=pose(app,s,f);
        action.swap(app.scene.data);
        app.scene.data.clear();
    }
};

// A low resolution light-space mask covers only the floor. Red is the
// key-light silhouette and green is local contact near feet and hem edges.
struct Sweep {
    GLuint buffer=0,mask=0,project=0,light=0,vao=0,vbo=0;
    static constexpr int sw=1280,sh=288;
    Sweep() {
        glActiveTexture(GL_TEXTURE0);
        glGenVertexArrays(1,&vao);glBindVertexArray(vao);
        glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
        glEnableVertexAttribArray(0);
        glGenTextures(1,&mask);
        glBindTexture(GL_TEXTURE_2D,mask);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,sw,sh,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1,&buffer);glBindFramebuffer(GL_FRAMEBUFFER,buffer);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,mask,0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Turntable shadow buffer");
        project=shaders(R"(
          layout(location=0) in vec3 position;
          uniform vec4 shot;
          uniform vec2 origin;
          out float height;
          void main(){
            float x=dot(position.xz,shot.xy)-origin.x;
            float z=dot(position.xz,vec2(-shot.y,shot.x));
            height=max(position.y,0.)*shot.z;
            vec2 foot=vec2(x,-z*.113)*shot.z+vec2(0.,origin.y);
            foot+=height*vec2(.342,.059);
            gl_Position=vec4(foot.x*1.125+shot.w,foot.y*5.-1.,0.,1.);
          }
        )",R"(
          in float height;
          out vec4 shadow;
          void main(){
            shadow=vec4(1.-smoothstep(.015,.72,height)*.96,1.-smoothstep(.0,.061,height),0.,1.);
          }
        )");
        light=shaders(R"(
          out vec2 uv;
          void main(){
            uv=vec2(gl_VertexID==1?2.:0.,gl_VertexID==2?2.:0.);
            gl_Position=vec4(uv*2.-1.,0.,1.);
          }
        )",R"(
          in vec2 uv;
          uniform vec3 sky,lit,ground;
          uniform float level;
          uniform sampler2D contact;
          out vec4 finish;
          void main(){
            vec2 p=vec2((fract(2.*uv.x)-.5)*.889,uv.y);
            float x=uv.x-.5;
            float edge=4.*x*x;
            float line=.353+level*.21;
            float y=uv.y-line;
            float d=dot(p-vec2(.0,.49),p-vec2(.0,.49));
            float wrap=.18+.46*max(0.,1.-d*2.9)+.23*(1.-uv.y);
            vec3 wall=mix(sky,lit,wrap);
            wall*=1.-.09*edge-.028*uv.y;
            vec2 foot=vec2(p.x,(p.y-level)*2.62);
            float glow=1.-smoothstep(.0,.495,length(foot));
            float spot=1.-smoothstep(.0,.287,length(foot));
            float recede=smoothstep(-.44,0.,y);
            vec3 floorTone=mix(ground,lit,.225+.21*recede+.19*glow);
            floorTone*=.979-.104*edge-.11*(1.-recede);
            // Linear, quiet horizon and a narrow return of light at the cove.
            wall+=.048*exp(-abs(y)*24.);
            vec3 col=mix(floorTone,wall,smoothstep(-.0006,.0006,y));
            col*=1.-.10*exp(-abs(y)*531.);
            if(uv.y<.40){
              vec2 q=uv*vec2(1.,2.5);
              vec2 penumbra=textureLod(contact,q,3.3).rg;
              vec2 detail=textureLod(contact,q,.8).rg;
              float darkness=.17*penumbra.r+.092*detail.r+.17*penumbra.g+.32*detail.g;
              col=mix(col,vec3(.088,.053,.165),darkness+.056*spot);
            }
            float grain=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715))))-.5;
            finish=vec4(col+grain*.014,1.);
          }
        )");
    }
    Sweep(const Sweep &)=delete;
    ~Sweep(){
        glDeleteProgram(project);glDeleteProgram(light);glDeleteFramebuffers(1,&buffer);
        glDeleteBuffers(1,&vbo);glDeleteTextures(1,&mask);glDeleteVertexArrays(1,&vao);
    }
    void draw(const Plate &p,int f,int w,int h)const {
        glBindFramebuffer(GL_FRAMEBUFFER,buffer);
        glViewport(0,0,sw,sh);
        glDisable(GL_SCISSOR_TEST);glDisable(GL_DEPTH_TEST);
        glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glEnable(GL_BLEND);glBlendEquation(GL_MAX);
        glUseProgram(project);
        for(int i=0;i<2;++i) {
            const auto &mesh=i?p.action:p.still;
            const float ang=i?p.cue.angle:p.angle(f);
            glUniform4f(glGetUniformLocation(project,"shot"),std::cos(ang),std::sin(ang),p.scale,i-.5f);
            glUniform2f(glGetUniformLocation(project,"origin"),p.offsets[i],p.base);
            glBufferData(GL_ARRAY_BUFFER,sizeof(Vertex)*mesh.size(),mesh.data(),GL_STREAM_DRAW);
            glDrawArrays(GL_TRIANGLES,0,int(mesh.size()));
        }
        glDisable(GL_BLEND);glBlendEquation(GL_FUNC_ADD);
        glBindFramebuffer(GL_FRAMEBUFFER,0);glViewport(0,0,w,h);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,mask);
        glGenerateMipmap(GL_TEXTURE_2D);
        glUseProgram(light);
        constexpr Color tones[][3]={
            {{1.00f,.598f,.774f},{1.00f,.888f,.869f},{.777f,.394f,.584f}},
            {{.014f,.606f,.611f},{.594f,1.00f,.859f},{.053f,.512f,.562f}},
            {{.106f,.205f,1.00f},{.293f,.744f,1.00f},{.107f,.194f,.779f}},
            {{.721f,.986f,.089f},{.958f,1.00f,.514f},{.489f,.695f,.061f}}};
        const auto &rgb=tones[p.s.tint];
        const char *names[]={"sky","lit","ground"};
        for(int i=0;i<3;++i)glUniform3f(glGetUniformLocation(light,names[i]),rgb[i].x,rgb[i].y,rgb[i].z);
        glUniform1f(glGetUniformLocation(light,"level"),p.base);
        glDrawArrays(GL_TRIANGLES,0,3);
    }
};

inline string capitals(string s) {
    for(auto &c:s)if(c>='a' && c<='z')c=char(c-'a'+'A');
    return s;
}
inline string digits(int n,int width=2) {
    std::ostringstream out;
    out<<std::setw(width)<<std::setfill('0')<<n;
    return out.str();
}
inline void legend(Ui &ui,const Plate &p,int f,int idx) {
    constexpr Color dark{.056f,.049f,.123f},light{1,.984f,.88f};
    Color ink=p.s.tint==Blue?light:dark;
    ui.w=1920;ui.h=ui.clipBottom=1080;ui.clipTop=0;
    ui.data.clear();
    plateType(ui,capitals(p.s.label),59,44,51,ink);
    plateType(ui,"#",1560,36,59,ink);
    plateType(ui,"DEAD CURRENT",1640,39,23,ink);
    ui.text(1859,75,capitals(sections[p.s.group])+"    /    "+digits(idx+1),20,ink,1);
    ui.rect(60,973,1800,2,ink,.49f);
    ui.rect(959,996,2,38,ink,.45f);
    ui.text(60,999,"TURNTABLE",28,ink);
    ui.text(905,999,digits(int(std::lround(f*360.f/(p.s.length()-1))),3)+"   /   360",25,ink,1);
    ui.text(1015,999,"MOTION",28,ink);
    ui.text(1860,998,capitals(p.cue.label),29,ink,1);
    ui.rect(60,972,std::max(1.f,845.f*f/(p.s.length()-1)),4,ink);
    ui.rect(1015,972,845.f*p.cue.mix(f),4,ink);
    ui.flush();
}
inline void frame(App &app,Plate &p,const Sweep &studio,int f,int idx) {
    auto &r=app.scene;
    p.setup(app,f);
    studio.draw(p,f,r.displayWidth,r.displayHeight);
    for(int i=0;i<2;++i) {
        const float ang=i?p.cue.angle:p.angle(f);
        const float c=std::cos(ang),d=std::sin(ang),scale=2*p.scale/r.previewLens;
        const auto &source=i?p.action:p.still;
        r.data.assign(source.begin(),source.end());
        for(auto &v:r.data) {
            V3 pos=Plate::yaw(v.p,c,d);
            pos.x-=p.offsets[i];
            v.p=lift(pos)*scale;
            v.p.y+=1.04f+(.072f+2*p.base-1)/r.previewLens;
            v.p.z*=p.depth;
            v.n=lift(Plate::yaw(v.n,c,d));
        }
        glUseProgram(r.program);
        glUniform1f(r.u.time,i?f/float(fps):0);
        r.previewMesh(i*640,0,640,720);
    }
    legend(app.ui,p,f,idx);
}
inline void capture(App &app,int argc,char **argv,int w) {
    if(argc>5 && string(argv[5])=="list") {
        std::ofstream out(string(argv[2])+"roster.tsv");
        for(const auto &s:roster)out<<s.slug<<'\t'<<s.label<<'\t'<<sections[s.group]<<'\t'
            <<swatches[s.tint]<<'\t'<<s.length()<<'\t'<<fps<<'\n';
        if(!out)throw std::runtime_error("Roster output");
        return;
    }
    int h=w*9/16;
    auto &r=app.scene;
    glActiveTexture(GL_TEXTURE0);
    r.resize(std::min(1280,w),std::min(1440,2*h));
    r.displayWidth=w;r.displayHeight=h;
    Sweep studio;
    Sheet image(w,h);
    std::string root=argv[2],slug=argc>5?argv[5]:"all";
    const int from=argc>6?std::atoi(argv[6]):0;
    const int limit=argc>7?std::atoi(argv[7]):0;
    const bool tga=argc>9 && string(argv[9])=="tga";
    const int step=argc>8?std::atoi(argv[8]):1;
    if(from<0 || limit<0 || step<=0)throw std::runtime_error("Invalid frame range");
    int rendered=0;
    for(int i=0;i<count;++i) {
        const Subject &s=roster[i];
        if(slug!="all" && slug!=s.slug)continue;
        const int end=limit?limit:s.length();
        if(from>=end || end>s.length())throw std::runtime_error("Invalid frame range");
        const auto stem=root+s.slug;
        Plate plate(app,s);
        std::ofstream track(stem+".tsv");
        if(!track)throw std::runtime_error("Missing turntable output directory");
        track<<s.label<<'\t'<<sections[s.group]<<'\t'<<swatches[s.tint]<<'\t'<<s.length()<<'\t'<<fps<<'\n';
        string label;
        for(int f=from;f<end;f+=step) {
            frame(app,plate,studio,f,i);
            if(plate.cue.label!=label) {
                label=plate.cue.label;
                track<<f<<'\t'<<label<<'\n';
            }
            image.take(0,0,w,h);
            const string filename=stem+"-"+digits(f+1000);
            if(tga) {
                // Stream the bottom-up GL colour buffer in lossless 24-bit BGR.
                // The staging folder lives only until the MP4 passes validation.
                const uint8_t header[18]={0,0,2,0,0,0,0,0,0,0,0,0,uint8_t(w),uint8_t(w>>8),
                                          uint8_t(h),uint8_t(h>>8),24,0};
                std::ofstream file(filename+".tga",std::ios::binary);
                file.write((const char*)header,sizeof(header));
                auto p=image.pixels.data();
                for(int j=0;j<w*h;++j) {
                    uint8_t red=p[4*j],green=p[4*j+1];
                    p[3*j]=p[4*j+2];p[3*j+1]=green;p[3*j+2]=red;
                }
                file.write((const char*)p,w*h*3);
                file.close();
                if(!file)throw std::runtime_error("Failed writing "+filename);
                if(f%60==0)std::cout<<s.slug<<" "<<f<<" / "<<end<<std::endl;
            } else image.save(filename);
            ++rendered;
        }
    }
    if(!rendered)throw std::runtime_error("Unknown turntable subject "+slug);
}
} // namespace dc::turntable
