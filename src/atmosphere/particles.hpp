#pragma once
#include "render.hpp"
#include "device-pose.hpp"
#include "mist.hpp"

namespace dc::atmosphere {
struct Camera {
    V3 eye,x,y,z;
    float lens,aspect;
    Camera(V3 eye,const View &v,float focal,float cant,float aspect)
        :eye(eye),lens(focal),aspect(aspect) {
        const auto h=front(v.yaw);
        const float sp=std::sin(v.pitch),cp=std::cos(v.pitch);
        V3 across{h.z*-1,0,h.x},up{-h.x*sp,cp,-h.z*sp};
        x=across*std::cos(cant)-up*std::sin(cant);
        y=up*std::cos(cant)+across*std::sin(cant);
        z={h.x*cp,sp,h.z*cp};
    }
    V3 unproject(V3 p) const {
        return eye+(x*p.x+y*p.y)*(View::deviceFocal/lens)+z*p.z;
    }
};

// Keep the solids in the opaque scene. Shadows, dust and gas blend over
// the resolved street depth before the foreground hands.
struct Stream {
    struct Vertex {V3 pos,colour; float u,v,alpha,style,seed;};
    GLuint program=0,vao=0,vbo=0;
    GLint eye=-1,across=-1,up=-1,forward=-1,lens=-1,grain=-1;
    vector<dc::Vertex> solids;
    vector<Vertex> points;
    void quad(V3 p,V3 across,V3 up,V3 c,float a=1,float style=0,float seed=0) {
        auto corner=[&](float u,float v){
            points.push_back({p+across*u+up*v,c,u,v,a,style,seed});
        };
        corner(-1,-1);corner(1,-1);corner(1,1);
        corner(-1,-1);corner(1,1);corner(-1,1);
    }
    void init(){
        program=shaders(R"(
            layout(location=0)in vec3 pos;
            layout(location=1)in vec3 colour;
            layout(location=2)in vec4 ink;
            layout(location=3)in float seed;
            uniform vec3 eye,across,up,fwd;
            uniform vec2 lens;
            out vec3 dye;
            out vec4 detail;
            out float phase;
            void main(){
                vec3 v=pos-eye;
                float z=dot(v,fwd);
                gl_Position=vec4(vec2(dot(v,across),dot(v,up))*lens,z*1.00026-.07001,z);
                dye=colour; detail=ink; phase=seed;
            })",R"(
            uniform sampler2D grain;
            in vec3 dye;
            in vec4 detail;
            in float phase;
            out vec4 col;
            float noiseAt(vec2 p){return textureLod(grain,p/128.,0.).r;}
            void main(){
                vec2 p=detail.xy;
                float a=detail.z;
                vec3 c=dye;
                if(detail.w>.5 && detail.w<1.5){
                    // One narrow sheet. The longitudinal coordinate travels
                    // with the material, so the details don't swim on turns.
                    vec2 f=vec2(p.x*.91+phase,p.y*4.2+.57*phase);
                    float curl=noiseAt(f)-.5;
                    float knot=noiseAt(vec2(f.y,phase)*1.13);
                    float split=noiseAt(f*vec2(2.3,1.41)+vec2(3.4,28.));
                    float striae=noiseAt(f*vec2(7.8,2.7)+curl);
                    float x=p.x+.53*curl+.27*(split-.5);
                    float lobe=x*.93-.43+.53*split;
                    float ridge=exp(-x*x*(22.-12.*knot));
                    float filigree=exp(-lobe*lobe*57.);
                    float plume=exp(-x*x*4.3);
                    float rim=1.-smoothstep(.6,1.,abs(p.x));
                    float body=.51*ridge+.32*filigree+.22*plume;
                    a*=rim*body*(.53+.65*striae)*(.38+.62*smoothstep(.045,.71,knot+.19*curl));
                    c*=.92+.12*split;
                }else if(detail.w>1.5 && detail.w<2.5) {
                    a*=1.-smoothstep(.08,1.,dot(p,p));
                }else if(detail.w>5.5){
                    // Ground dust breaks into islands, the suspended
                    // dust feathers into the air with a less defined rim.
                    float cloud=noiseAt(p*1.7+phase);
                    float grit=noiseAt(p*4.2+cloud+phase*3.21);
                    float r=dot(p,p)+.76*(cloud-.5)+.27*(grit-.5);
                    a*=(1.-smoothstep(.04,1.,r))*(1.-smoothstep(.76,1.,max(abs(p.x),abs(p.y))));
                    if(detail.w<6.5)a*=smoothstep(.07,.8,grit+cloud-.41);
                }
                col=vec4(c,a);
            })");
        eye=glGetUniformLocation(program,"eye");across=glGetUniformLocation(program,"across");
        up=glGetUniformLocation(program,"up");forward=glGetUniformLocation(program,"fwd");
        lens=glGetUniformLocation(program,"lens");grain=glGetUniformLocation(program,"grain");
        glGenVertexArrays(1,&vao);
        glGenBuffers(1,&vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER,vbo);
        for(int i=0;i<4;i++){
            glEnableVertexAttribArray(i);
            constexpr int offsets[]={0,3,6,10},sizes[]={3,3,4,1};
            glVertexAttribPointer(i,sizes[i],GL_FLOAT,GL_FALSE,sizeof(Vertex),
                                  reinterpret_cast<void*>(offsets[i]*sizeof(float)));
        }
        points.reserve(8192);
    }
    void draw(Renderer &r,const Camera &cam){
        if(points.empty())return;
        if(!program)init();
        glUseProgram(program);
        auto vec=[](GLint loc,V3 v){glUniform3f(loc,v.x,v.y,v.z);};
        vec(eye,cam.eye);vec(across,cam.x);vec(up,cam.y);vec(forward,cam.z);
        glUniform2f(lens,cam.lens/cam.aspect,cam.lens);
        glUniform1i(grain,0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D,r.textures[0]);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,points.size()*sizeof(Vertex),points.data(),GL_STREAM_DRAW);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glDrawArrays(GL_TRIANGLES,0,int(points.size()));
        ++r.draws;r.tris+=int(points.size())/3;
        glBindVertexArray(r.streamVao);
        // The next stock draw streams the foreground weapon.
        glBindBuffer(GL_ARRAY_BUFFER,r.stream);
        glUseProgram(r.program);
        points.clear();
    }
    void dispose(){
        if(!program)return;
        glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);glDeleteProgram(program);
    }
};
}
