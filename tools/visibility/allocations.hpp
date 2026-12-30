#pragma once
#include "app.hpp"
#include <fstream>
#include <iomanip>

namespace survey {
// Query live GL objects once outside the timed region. Drivers may pad
// textures and recycle storage. This measures the payload of each object.
inline void allocations(dc::App &app,const char *path) {
    auto &r=app.scene;
    std::ofstream out(path);
    out.exceptions(std::ios::failbit|std::ios::badbit);
    const auto name=dc::mapSize::slug(app.game.bits.district);
    const std::string prefix=std::string(name)+","+dc::View::profileFor(app.v.quality).name+","+
        std::to_string(r.width)+"x"+std::to_string(r.height)+",";
    out<<"district,profile,resolution,object,width,height,layers,gl_internal_format,bits_per_texel,mip_levels,bytes,MiB,if_RGB24_padded_to_32_MiB\n";
    out<<std::fixed<<std::setprecision(5);
    GLint original;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&original);
    const auto buffer=[&](GLuint id,const char *label) {
        if(!id)return;
        glBindBuffer(GL_ARRAY_BUFFER,id);
        GLint size=0;glGetBufferParameteriv(GL_ARRAY_BUFFER,GL_BUFFER_SIZE,&size);
        out<<prefix<<label<<",,,,,,,"<<size<<','<<size/1048576.<<','<<size/1048576.<<'\n';
    };
    buffer(r.mesh,"geometry");
    buffer(r.propMesh,"sharedModels");
    buffer(r.placements,"instanceTransforms");
    buffer(r.stream,"dynamic");
    buffer(app.ui.buf,"hudVertices");
    glBindBuffer(GL_ARRAY_BUFFER,original);
    const auto texture=[&](GLuint id,const char *label,bool array=false) {
        if(!id)return;
        GLint previous;
        const GLenum target=array?GL_TEXTURE_2D_ARRAY:GL_TEXTURE_2D;
        glGetIntegerv(array?GL_TEXTURE_BINDING_2D_ARRAY:GL_TEXTURE_BINDING_2D,&previous);
        glBindTexture(target,id);
        const auto get=[&](int level,GLenum field) {
            GLint value=0;
            glGetTexLevelParameteriv(target,level,field,&value);
            return value;
        };
        int levels=0;
        uint64_t bytes=0,padded=0;
        int bits=0;
        for(GLenum channel:{GL_TEXTURE_RED_SIZE,GL_TEXTURE_GREEN_SIZE,GL_TEXTURE_BLUE_SIZE,
                            GL_TEXTURE_ALPHA_SIZE,GL_TEXTURE_DEPTH_SIZE,GL_TEXTURE_STENCIL_SIZE})
            bits+=get(0,channel);
        for(;levels<15;levels++) {
            const int w=get(levels,GL_TEXTURE_WIDTH),h=get(levels,GL_TEXTURE_HEIGHT);
            if(!w||!h)break;
            const uint64_t texels=uint64_t(w)*h*get(levels,GL_TEXTURE_DEPTH);
            bytes+=texels*bits/8;
            padded+=texels*(bits==24?32:bits)/8;
        }
        if(bytes)out<<prefix<<label<<','<<get(0,GL_TEXTURE_WIDTH)<<','<<get(0,GL_TEXTURE_HEIGHT)<<','
                    <<get(0,GL_TEXTURE_DEPTH)<<','<<get(0,GL_TEXTURE_INTERNAL_FORMAT)<<','
                    <<bits<<','<<levels<<','<<bytes<<','<<bytes/1048576.<<','<<padded/1048576.<<'\n';
        glBindTexture(target,previous);
    };
    texture(r.frame,"colour");texture(r.depth,"depth");texture(r.shadows.depth,"shadow");
    texture(r.portrait.colour,"portrait");
    if(r.portrait.depth) {
        glGetIntegerv(GL_RENDERBUFFER_BINDING,&original);
        glBindRenderbuffer(GL_RENDERBUFFER,r.portrait.depth);
        const auto get=[](GLenum field) {
            GLint value=0;
            glGetRenderbufferParameteriv(GL_RENDERBUFFER,field,&value);
            return value;
        };
        const int w=get(GL_RENDERBUFFER_WIDTH),h=get(GL_RENDERBUFFER_HEIGHT);
        const int bits=get(GL_RENDERBUFFER_DEPTH_SIZE);
        const uint64_t bytes=uint64_t(w)*h*bits/8,padded=uint64_t(w)*h*(bits==24?32:bits)/8;
        out<<prefix<<"portrait depth,"<<w<<','<<h<<",1,"<<get(GL_RENDERBUFFER_INTERNAL_FORMAT)
           <<','<<bits<<",1,"<<bytes<<','<<bytes/1048576.<<','<<padded/1048576.<<'\n';
        glBindRenderbuffer(GL_RENDERBUFFER,original);
    }
    texture(r.shadows.poleDepth,"pole shadows");
    texture(r.textures[0],"noise");texture(r.textures[1],"ground");texture(r.basinMap,"basin");
    texture(r.wallMap,"walls",true);texture(r.brushMap,"ink");texture(r.spatterMap,"spatter",true);
    texture(r.findMap,"items",true);texture(r.floorMap,"floors",true);texture(r.printMap,"art",true);
    texture(r.lodgeMap,"lodge");texture(app.ui.atlas,"hud");texture(app.ui.mapTexture,"district");
    texture(r.litterMap,"litter",true);
}
} // namespace survey
