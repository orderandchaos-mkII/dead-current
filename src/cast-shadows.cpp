#include "render.hpp"
#include "render-trace.hpp"
#include "asset_error.hpp"
#include "daylight.hpp"

namespace dc {
namespace {
// Each row has a persistent district tile and a live tile. Geometry from
// behind the camera still casts into the shot. No colour attachment, copy
// of the map, or separate shadow mesh for animated creatures is needed.
constexpr int unit=Renderer::Shadows::unit;
constexpr float extent=18.f, liveExtent=9.f;
constexpr auto vertex=R"(
    layout(location=0) in vec3 pos;
    layout(location=3) in float material;
    layout(location=5) in vec4 placement;
    layout(location=6) in vec3 turn;
    uniform vec3 transform; // packed origin XZ, units to metres
    uniform vec4 tile;      // centre XZ, inverse extent, local light flag
    uniform vec3 source;    // sky slope XZ or lamp position
    uniform bool districtFaces;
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
        // The district print ranges include steel and concrete interleaved
        // with windows, skyline cards, ground paint and wind-driven leaves.
        bool solid=districtFaces && ((m>=113 && m<=118) || m==128 || (m>=130 && m<=133) ||
            (m>=135 && m<=140) || (m>=142 && m<=145) || m==150 || m==151);
        solid=solid || m==154 || m==155;
        if(m==1 || m==7 || m==15 || m==44 || m==53 || m==66 || m==69 ||
           m==74 || m==77 || m==79 || m==80 || m==81 || (m>=100 && !solid)){
            gl_Position=vec4(2.,2.,2.,1.);
        }else if(tile.w>.5){
            vec3 d=p-source;
            float w=-d.y;
            // Downward perspective, near 0.25 m, far 16 m.
            gl_Position=vec4(d.xz*(.21875*tile.w),(65.*w-32.)/63.,w);
        }else{
            gl_Position=vec4((p.xz-tile.xy-p.y*source.xz)*tile.z,-p.y/64.,1.);
        }
    })";
constexpr auto fragment=R"(void main(){})";

void sizeAtlas(int slot,GLuint texture,int width) {
    glActiveTexture(GL_TEXTURE0+slot);
    glBindTexture(GL_TEXTURE_2D,texture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_DEPTH_COMPONENT16,width,width,0,
                 GL_DEPTH_COMPONENT,GL_UNSIGNED_SHORT,nullptr);
    glActiveTexture(GL_TEXTURE0);
}
void initAtlas(int slot,GLuint &texture) {
    glGenTextures(1,&texture);
    glActiveTexture(GL_TEXTURE0+slot);
    glBindTexture(GL_TEXTURE_2D,texture);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
}
}

void Renderer::initShadows() {
    auto &s=shadows;
    glGenFramebuffers(1,&s.target);
    // Even a dormant shadow sampler needs a complete depth texture in WebGL.
    initAtlas(s.poleUnit,s.poleDepth);
    initAtlas(unit,s.depth);
    sizeAtlas(s.poleUnit,s.poleDepth,1);
    sizeAtlas(unit,s.depth,2);
    s.size=s.poleSide=1;
}

void Renderer::castShadows(const Game &g,const View &v,const DistrictRanges::Frustum &view,Vec strike,float flash,const float *lights,int vertices) {
    const Vec eye{view.eye.x,view.eye.z};
    const float elevation=view.eye.y-1.62f;
    auto &s=shadows;
    // Leave a tiny, complete sampler at base and on the lower presets.
    // Each of the two columns needs a whole tile. Preserve the 75 cm
    // world grid on hardware with a 2048-wide texture limit.
    const int side=v.menu ? 1 : std::min(View::profileFor(v.quality).shadowSide,textureLimit/48*24);
    const int detail=mapSize::full && !v.menu ? v.detailTier() : 0;
    const int poleSide=detail ? std::min(64*(1+detail),textureLimit/4) : 1;
    if(s.poleSide!=poleSide){
        s.poleSide=poleSide;
        sizeAtlas(s.poleUnit,s.poleDepth,detail ? poleSide*4 : 1);
        s.poles.cache={};
    }
    if(side!=s.size) {
        s.size=side;
        s.district=-1;
        sizeAtlas(unit,s.depth,side*2);
    }
    auto &poles=s.poles;
    if(s.district!=loaded)poles.cache={};
    poles.clearFrame();
#ifdef DC_FULL_DISTRICTS
    if(detail)poles.collect(trial::layout(g.bits.district),eye,detail,lights,
        [&](Vec p){return g.outage(p);});
#else
    (void)g;
#endif
    poles.project(view);
    const auto &surface=poles.surface;
    sceneUniforms([&](const SceneInputs &inputs){
        glUniform1i(inputs.poleCount,surface.count);
        glUniform4fv(inputs.poleOverlap,1,poles.overlap.data());
        if(surface.count){
            glUniform4fv(inputs.poleBulbs,surface.count,surface.bulb.data());
            glUniform4fv(inputs.poleAim,surface.count,surface.aim.data());
        }
        if(side==1){
            glUniform4f(inputs.sky,0,0,0,0);
            glUniform4f(inputs.lamp,0,0,0,-1);
        }
    });
    if(side==1) {
        s.lit=s.moving=false;
        s.gel=0;
        return;
    }
    if(!s.program) {
        s.program=shaders(vertex,fragment);
        s.transform=glGetUniformLocation(s.program,"transform");
        s.tile=glGetUniformLocation(s.program,"tile");
        s.source=glGetUniformLocation(s.program,"source");
        s.districtFaces=glGetUniformLocation(s.program,"districtFaces");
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
    const Vec slope=flash>.045f ? strike*1.32f : Vec{daylight::slopeX,daylight::slopeZ};
    const Vec ground=eye-slope*elevation;
    const Vec centre{6*std::round(ground.x/6),6*std::round(ground.z/6)};
    // Concentrate twice the linear resolution on nearby feet and legs.
    // All atlas sizes contain an integral texel count per 75 cm step.
    const Vec ahead=ground+front(v.yaw)*3.f;
    const Vec live{.75f*std::round(ahead.x/.75f),.75f*std::round(ahead.z/.75f)};
    const bool fresh=s.district!=loaded;
    const bool skyDirty=fresh || centre.x!=s.centre.x || centre.z!=s.centre.z ||
                        dist(slope,s.slope)>.07f;
    if(skyDirty) { s.slope=slope;s.centre=centre; }

    // Only a powered overhead lamp can cast. Prefer the same fitting as
    // last frame at the boundary of two pools, even if light slots swap.
    int index=-1,previous=-1;
    float best=12*12;
    for(int i=0;i<4;i++) {
        const float *l=lights+4*i;
        // lampPower in scene.frag encodes the colour in the integer part.
        const float gel=l[3];
        const float power=gel<1.5f?std::abs(gel):gel<3.5f?gel-2:gel<5.5f?gel-4:gel-6;
        if(power<=.01f || l[1]<elevation+.6f)continue;
        const float dx=l[0]-eye.x,dz=l[2]-eye.z;
        bool same=!fresh && s.lit && l[0]==s.bulb.x && l[2]==s.bulb.z && l[1]==s.bulb.y;
        if(same)previous=i;
        float score=(dx*dx+dz*dz)*(same?.80f:1.f);
        if(score>=best)continue;
        index=i;
        best=score;
    }
    index=s.handoff.select(previous,index,eye,v.time,fresh);
    const V3 bulb=index<0 ? V3{} : V3{lights[4*index],lights[4*index+1],lights[4*index+2]};
    // A flicker or an outage deselects the light without changing the
    // fixed depth tile. Live casters still update every illuminated frame.
    if(fresh)s.bulbCached=false;
    const bool lampDirty=!s.bulbCached || s.fixedBulb.x!=bulb.x || s.fixedBulb.y!=bulb.y || s.fixedBulb.z!=bulb.z;
    s.lit=index>=0;
    s.bulb=bulb;
    s.gel=s.lit ? lights[4*index+3] : 0;
    s.poleShare=s.lit ? poles.overlap[index] : 0;
    s.moving=vertices!=0;
    s.district=loaded;
    sceneUniforms([&](const SceneInputs &inputs){
        glUniform4f(inputs.sky,centre.x,centre.z,1/extent,vertices?1.f:0.f);
        glUniform3f(inputs.live,live.x,live.z,1/liveExtent);
        glUniform2f(inputs.direction,s.slope.x,s.slope.z);
        glUniform4f(inputs.lamp,bulb.x,bulb.y,bulb.z,float(index));
        glUniform1f(inputs.lampMix,s.handoff.weight());
    });

    glBindFramebuffer(GL_FRAMEBUFFER,s.target);
    glEnable(GL_SCISSOR_TEST);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.32f,2.f);
    glUseProgram(s.program);
    glUniform1i(s.districtFaces,v.detailTier()>0);
    auto tile=[&](int column,int row) {
        glViewport(column*side,row*side,side,side);
        glScissor(column*side,row*side,side,side);
        glClear(GL_DEPTH_BUFFER_BIT);
        if(column && !row)glUniform4f(s.tile,live.x,live.z,1/liveExtent,0);
        else glUniform4f(s.tile,centre.x,centre.z,1/extent,float(row));
        if(row)glUniform3f(s.source,bulb.x,bulb.y,bulb.z);
        else glUniform3f(s.source,s.slope.x,0,s.slope.z);
    };
    auto district=[&](int row,V3 source,float scale) {
        const Vec origin=row ? Vec{source.x,source.z} : centre;
        const float reach=row?16.f:42.f;
        auto inside=[&](const DistrictRanges::Box &box) {
            const V3 p=box.centre,h=box.half;
            if(row) {
                float bottom=source.y-p.y+h.y;
                return bottom>=.25f && bottom-2*h.y<=16.f &&
                       std::abs(p.x-source.x)<=h.x+bottom/scale &&
                       std::abs(p.z-source.z)<=h.z+bottom/scale;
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
            drawProps([&](const auto &copy){return inside(copy.box);},PropPass::Shadow);
        }
    };
    // The district VAO still describes the packed mesh. Only the upload
    // target has changed since bind(mesh).
    if(skyDirty){tile(0,0);district(0,{},1.f);}
    if(s.lit && lampDirty){
        tile(0,1);district(1,bulb,.21875f);
        s.fixedBulb=bulb;
        s.bulbCached=true;
    }
    // Cache the fixed district in a 4x4 depth atlas. No redraw when a
    // light changes rank, the player turns, or the grid trips and resets.
    bool switched=false;
    for(int k=0;k<poles.count;k++) {
        if(!poles.dirty[k])continue;
        if(!switched){
            glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,s.poleDepth,0);
            switched=true;
        }
        const int idx=int(poles.aim[k*4+3]);
        const float *p=poles.bulb.data()+k*4;
        const int x=(idx%4)*poleSide,y=(idx/4)*poleSide;
        glViewport(x,y,poleSide,poleSide);
        glScissor(x,y,poleSide,poleSide);
        glClear(GL_DEPTH_BUFFER_BIT);
        glUniform4f(s.tile,0,0,0,2.f);
        glUniform3f(s.source,p[0],p[1],p[2]);
        district(1,{p[0],p[1],p[2]},.4375f);
    }
    if(switched)glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,s.depth,0);
#ifdef DC_FRAME_SURVEY
    trace::tiles(skyDirty,s.lit && lampDirty,
                 std::count(poles.dirty.begin(),poles.dirty.begin()+poles.count,true),vertices ? 1+s.lit : 0);
#endif
    trace::next(trace::LiveShadows);
    if(vertices) {
        glBindVertexArray(streamVao);
        glUniform3f(s.transform,0,0,1);
        tile(1,0);
        draw(0,vertices);
        if(s.lit) {
            tile(1,1);
            draw(0,vertices);
        }
        glBindVertexArray(vao);
    }
    glUseProgram(program);
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_SCISSOR_TEST);
    glBindFramebuffer(GL_FRAMEBUFFER,fbo);
    glViewport(0,0,width,height);
}
} // namespace dc
