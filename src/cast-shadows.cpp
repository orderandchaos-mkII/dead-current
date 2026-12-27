#include "render.hpp"
#include "asset_error.hpp"

namespace dc {
namespace {
// Each row has a persistent district tile and a live tile. Geometry from
// behind the camera still casts into the shot. No colour attachment, copy
// of the map, or separate shadow mesh for animated creatures is needed.
constexpr int unit=11;
constexpr float extent=18.f, liveExtent=9.f;
constexpr auto vertex=R"(
    layout(location=0) in vec3 pos;
    layout(location=3) in float material;
    layout(location=5) in vec4 placement;
    layout(location=6) in vec3 turn;
    uniform vec3 transform; // packed origin XZ, units to metres
    uniform vec4 tile;      // centre XZ, inverse extent, local light flag
    uniform vec3 source;    // sky slope XZ or lamp position
    void main(){
        vec3 p=pos*transform.z+vec3(transform.x,0.,transform.y);
        if(transform.z==0.) {
            vec3 a=pos*placement.w;
            p=placement.xyz+vec3(a.x*turn.y,a.y,-a.x*turn.x)+vec3(a.z*turn.x,0.,a.z*turn.y);
            p=round(p*512.)/512.;
        }
        int m=int(material+.1)&255; // Vertex::anchored only affects pigment
        // Airborne particles, luminous glass, effects and decals must
        // never stamp opaque rectangles onto the ground.
        if(m==1 || m==7 || m==15 || m==44 || m==53 || m==66 || m==69 ||
           m==74 || m==77 || m==79 || m==80 || m==81 || m>=100){
            gl_Position=vec4(2.,2.,2.,1.);
        }else if(tile.w>.5){
            vec3 d=p-source;
            float w=-d.y;
            // Downward perspective, near 0.25 m, far 16 m.
            gl_Position=vec4(d.xz*.21875,(65.*w-32.)/63.,w);
        }else{
            gl_Position=vec4((p.xz-tile.xy-p.y*source.xz)*tile.z,-p.y/64.,1.);
        }
    })";
constexpr auto fragment=R"(void main(){})";

void sizeAtlas(Renderer::Shadows &s,int size) {
    s.size=size;
    s.district=-1;
    glActiveTexture(GL_TEXTURE0+unit);
    glBindTexture(GL_TEXTURE_2D,s.depth);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT16,2*size,2*size,0,
                 GL_DEPTH_COMPONENT,GL_UNSIGNED_SHORT,nullptr);
    glActiveTexture(GL_TEXTURE0);
}
}

void Renderer::initShadows() {
    auto &s=shadows;
    s.sky=glGetUniformLocation(program,"skyTile");
    s.live=glGetUniformLocation(program,"liveTile");
    s.direction=glGetUniformLocation(program,"castSlope");
    s.lamp=glGetUniformLocation(program,"castLamp");
    glUniform4f(s.lamp,0,0,0,-1);
    glUniform1i(glGetUniformLocation(program,"casterDepth"),unit);
    glGenFramebuffers(1,&s.target);
    glGenTextures(1,&s.depth);
    glActiveTexture(GL_TEXTURE0+unit);
    glBindTexture(GL_TEXTURE_2D,s.depth);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
    // Even a dormant shadow sampler needs a complete depth texture in WebGL.
    sizeAtlas(s,1);
}

void Renderer::castShadows(const View &v,Vec eye,float elevation,Vec strike,float flash,const float *lights,int vertices) {
    auto &s=shadows;
    // Leave a tiny, complete sampler at base and on the lower presets.
    const int side=v.menu || v.quality<View::High ? 1 : v.quality==View::Ultra ? 1152 : 768;
    if(side!=s.size)sizeAtlas(s,side);
    if(side==1) {
        glUniform4f(s.sky,0,0,0,0);
        glUniform4f(s.lamp,0,0,0,-1);
        return;
    }
    if(!s.program) {
        s.program=shaders(vertex,fragment);
        s.transform=glGetUniformLocation(s.program,"transform");
        s.tile=glGetUniformLocation(s.program,"tile");
        s.source=glGetUniformLocation(s.program,"source");
        glBindFramebuffer(GL_FRAMEBUFFER,s.target);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,s.depth,0);
        const GLenum none=GL_NONE;
        glDrawBuffers(1,&none);
        glReadBuffer(GL_NONE);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)
            assetError("Incomplete shadow target");
    }
    // Align the projection to world texels. A little camera sway cannot
    // move the map, even on a frame that crosses the cell boundary.
    const Vec slope=flash>.045f ? strike*1.32f : Vec{.57f,-1.54f};
    const Vec ground=eye-slope*elevation;
    const Vec centre{6*std::round(ground.x/6),6*std::round(ground.z/6)};
    // Concentrate twice the linear resolution on nearby feet and legs.
    // Both atlas sizes contain an integral texel count per 75 cm step.
    const Vec ahead=ground+front(v.yaw)*3.f;
    const Vec live{.75f*std::round(ahead.x/.75f),.75f*std::round(ahead.z/.75f)};
    const bool fresh=s.district!=loaded;
    const bool skyDirty=fresh || centre.x!=s.centre.x || centre.z!=s.centre.z ||
                        dist(slope,s.slope)>.07f;
    if(skyDirty) { s.slope=slope;s.centre=centre; }

    // Only a powered overhead lamp can cast. Prefer the same fitting as
    // last frame at the boundary of two pools, even if light slots swap.
    int index=-1;
    float best=12*12;
    V3 bulb{};
    for(int i=0;i<4;i++) {
        const float *l=lights+4*i;
        // lampPower in scene.frag encodes the colour in the integer part.
        const float gel=l[3];
        const float power=gel<1.5f?std::abs(gel):gel<3.5f?gel-2:gel<5.5f?gel-4:gel-6;
        if(power<=.01f || l[1]<elevation+.6f)continue;
        const float dx=l[0]-eye.x,dz=l[2]-eye.z;
        bool same=s.lit && l[0]==s.bulb.x && l[2]==s.bulb.z && l[1]==s.bulb.y;
        float score=(dx*dx+dz*dz)*(same?.80f:1.f);
        if(score>=best)continue;
        index=i;
        bulb={l[0],l[1],l[2]};
        best=score;
    }
    const bool lampDirty=fresh || !s.lit || s.bulb.x!=bulb.x || s.bulb.y!=bulb.y || s.bulb.z!=bulb.z;
    s.lit=index>=0;
    s.bulb=bulb;
    s.district=loaded;
    glUniform4f(s.sky,centre.x,centre.z,1/extent,vertices?1.f:0.f);
    glUniform3f(s.live,live.x,live.z,1/liveExtent);
    glUniform2f(s.direction,s.slope.x,s.slope.z);
    glUniform4f(s.lamp,bulb.x,bulb.y,bulb.z,float(index));

    glBindFramebuffer(GL_FRAMEBUFFER,s.target);
    glEnable(GL_SCISSOR_TEST);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.32f,2.f);
    glUseProgram(s.program);
    auto tile=[&](int column,int row) {
        glViewport(column*side,row*side,side,side);
        glScissor(column*side,row*side,side,side);
        glClear(GL_DEPTH_BUFFER_BIT);
        if(column && !row)glUniform4f(s.tile,live.x,live.z,1/liveExtent,0);
        else glUniform4f(s.tile,centre.x,centre.z,1/extent,float(row));
        if(row)glUniform3f(s.source,bulb.x,bulb.y,bulb.z);
        else glUniform3f(s.source,s.slope.x,0,s.slope.z);
    };
    auto district=[&](int row) {
        tile(0,row);
        const Vec origin=row ? Vec{bulb.x,bulb.z} : centre;
        const float reach=row?16.f:42.f;
        auto inside=[&](const DistrictRanges::Box &box) {
            const V3 p=box.centre,h=box.half;
            if(row) {
                float bottom=bulb.y-p.y+h.y;
                return bottom>=.25f && bottom-2*h.y<=16.f &&
                       std::abs(p.x-bulb.x)<=h.x+bottom/.21875f &&
                       std::abs(p.z-bulb.z)<=h.z+bottom/.21875f;
            }
            return std::abs(p.x-centre.x-p.y*s.slope.x)<=extent+h.x+h.y*std::abs(s.slope.x) &&
                   std::abs(p.z-centre.z-p.y*s.slope.z)<=extent+h.z+h.y*std::abs(s.slope.z);
        };
        for(const auto &b:batches) {
            if(b.level>=2 || !b.count)continue;
            const float dx=b.x-origin.x,dz=b.z-origin.z;
            if(dx*dx+dz*dz>(reach+b.r)*(reach+b.r))continue;
            if constexpr(mapSize::full) {
                glUniform3f(s.transform,b.x,b.z,1.f/mapSize::localUnits);
                ranges.submit(&b-batches.data(),inside,[&](int start,int n){drawDistrict(start,n);});
            } else {
                glUniform3f(s.transform,0,0,1.f/mapSize::units);
                draw(int(b.start),int(b.count));
            }
        }
        if constexpr(mapSize::full) {
            glUniform3f(s.transform,0,0,0);
            drawProps([&](const DistrictInstances::Copy &copy){return inside(copy.box);});
        }
    };
    // The district VAO still describes the packed mesh. Only the upload
    // target has changed since bind(mesh).
    if(skyDirty)district(0);
    if(s.lit && lampDirty)district(1);
    if(vertices) {
        glUseProgram(program);
        bind(stream);
        glUseProgram(s.program);
        glUniform3f(s.transform,0,0,1);
        tile(1,0);
        draw(0,vertices);
        if(s.lit) {
            tile(1,1);
            draw(0,vertices);
        }
        glUseProgram(program);
        bind(mesh);
    } else glUseProgram(program);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glViewport(0,0,width,height);
}
} // namespace dc
