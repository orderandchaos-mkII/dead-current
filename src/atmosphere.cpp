#include "render.hpp"
#include "asset_error.hpp"
#include "daylight.hpp"
#include "atmosphere/bank.hpp"
#include "atmosphere/litter.hpp"
#include "atmosphere/vapour.hpp"
#include "atmosphere/visor.hpp"
#include <zlib.h>

namespace dc::atmosphere {
namespace {
template<typename T>
void upload(GLuint &tex,int unit,int width,int height,GLenum storage,GLenum type,const T *data){
    const GLenum format=storage==GL_R8?GL_RED:GL_RGBA;
    glActiveTexture(GL_TEXTURE0+unit);
    if(!tex){
        glGenTextures(1,&tex);
        glBindTexture(GL_TEXTURE_2D,tex);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D,0,storage,width,height,0,format,type,data);
    }else{
        glBindTexture(GL_TEXTURE_2D,tex);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,width,height,format,type,data);
    }
}
}

// Each renderer owns its own field and locations. A menu, a map change
// or a switch of spectator clears every trail before the next live frame.
struct Scene::Field {
    Bank bank;
    Plume smoke;
    Stream pen;
    LitterPool litter;
    Lens lens;
    Vec drift{},last{};
    float bankTime=0,lensTime=0;
    int viewer=-1,round=-1,district=-1,tickAt=-1;
    uint32_t seed=0;
    GLuint bankTex=0,wetTex=0,canopyTex=0;
#ifdef DC_OFFSCREEN
    std::array<uint8_t,Bank::side*Bank::side*4> webTexels{};
#endif
    struct Inputs {
        GLint eye,across,up,forward,bank,origin,air,light,lens,datum,cover,wet;
        GLint bulb,sky,shafts,canopy,canopyLight;
        GLint poleCount,poleBulbs,poleAim,poleAir;
    } inputs{};
    explicit Field(GLuint program){
        auto loc=[&](const char *name){return glGetUniformLocation(program,name);};
        inputs={loc("bankEye"),loc("bankRight"),loc("bankUp"),loc("bankForward"),
                loc("bank"),loc("bankOrigin"),loc("bankAir"),loc("bankLight"),
                loc("wetFilm"),loc("bankDatum"),loc("bankCover"),loc("wetLens"),
                loc("shaftLamp"),loc("shaftSky"),loc("shaftGain"),loc("canopy"),loc("canopyLight"),
                loc("poleCount"),loc("poleBulbs"),loc("poleAim"),loc("poleAir")};
    }
    // The two mip scales distinguish a gap in a stand from open ground.
    // Unit 6 is shared with an array texture in the separate scene program.
    void canopy(bool enabled,const string &dir){
        if(enabled==bool(canopyTex))return;
        if(!enabled){
            glDeleteTextures(1,&canopyTex);
            canopyTex=0;
            glUniform1i(inputs.canopy,0);
            glUniform2f(inputs.canopyLight,0,0);
            return;
        }
        constexpr int side=mapSize::surface;
        std::vector<uint8_t> pixels(side*side);
        auto file=gzopen((dir+"blackpine-canopy.bin.gz").c_str(),"rb");
        if(!file)assetError("Missing Blackpine canopy");
        const bool valid=gzread(file,pixels.data(),side*side)==side*side &&
                         gzgetc(file)==-1 && gzeof(file);
        if(gzclose(file)!=Z_OK || !valid)assetError("Invalid Blackpine canopy");
        upload(canopyTex,6,side,side,GL_R8,GL_UNSIGNED_BYTE,pixels.data());
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,5);
        glGenerateMipmap(GL_TEXTURE_2D);
        glUniform1i(inputs.canopy,6);
        glActiveTexture(GL_TEXTURE0);
    }
    void clear(){
        bank.ready=false;
        bank.tracks={};
        bank.stamps=0;
        lens.clear();
        smoke={};
        litter.district=-1;
        drift={};
        bankTime=lensTime=0;
        viewer=-1;
    }
    void rays(const Camera &cam){
        auto vec=[](GLint name,V3 v){glUniform3f(name,v.x,v.y,v.z);};
        vec(inputs.eye,cam.eye);vec(inputs.across,cam.x);vec(inputs.up,cam.y);vec(inputs.forward,cam.z);
    }
    void renderBank(const Game &g,const Camera &cam,int id,Vec air,float cover,float t,
                    float dt,float density,bool interactive){
        const Vec q=mist::xz(cam.eye);
        const V3 eye=cam.eye;
        bankTime+=dt;
        if(!bank.ready || bankTime>=2*tick-.00001f){
            const float step=std::min(.1f,bankTime);
            bankTime=0;
            bank.locate(q+mist::xz(cam.z)*5,g.bits);
            bank.feed(air,t,step);
            if(interactive){
                bank.advect(air*(step*.84f),step);
                bank.disturb(g,eye,id,step);
            }
            // Signed alpha distinguishes a doorway from an ordinary
            // obstacle edge without a further texture lookup. Door mist
            // parts underfoot but stays low instead of making a tall rim.
            for(const auto &a:bank.inlets)bank.grid[a.index].lift=-.25f;
#ifdef DC_OFFSCREEN
            // Both WebGL and the GLES recorder decode bytes in bankAt.
            // Encode sixteen metres of relief. Desktop GL uses half floats.
            const float datum=std::floor(eye.y)-8;
            auto pack=[](float f){return uint8_t(clamp(f*255.f+.5f,0.f,255.f));};
            for(size_t i=0;i<bank.grid.size();i++){
                const auto &s=bank.grid[i];
                webTexels[i*4]=pack((s.y-datum)/16);
                webTexels[i*4+1]=pack(s.exposed);
                webTexels[i*4+2]=pack((s.density+1)*.5f);
                webTexels[i*4+3]=pack(s.lift+.25f);
            }
            upload(bankTex,14,Bank::side,Bank::side,GL_RGBA8,GL_UNSIGNED_BYTE,webTexels.data());
            glUniform1f(inputs.datum,datum);
#else
            upload(bankTex,14,Bank::side,Bank::side,GL_RGBA16F,GL_FLOAT,bank.grid.data());
#endif
        }
        glUniform1i(inputs.bank,14);
        glUniform4f(inputs.origin,bank.lower.x,bank.lower.z,1.f/Bank::span,t);
        glUniform4f(inputs.air,drift.x,drift.z,density,g.bits.district==4?1.f:0.f);
        glUniform1f(inputs.cover,cover);
        Vec lamp{};
        int hue=0;
        float nearest=16;
        Vec point=q+mist::xz(cam.z)*7;
        for(const auto &l:world(g.bits).lamps) {
            float d=dist(point,l);
            if(d>=nearest || g.outage(l))continue;
            nearest=d;lamp=l;hue=l.tint;
        }
        glUniform4f(inputs.light,lamp.x,lamp.z,(hue==3||hue==1)?1.f:0.f,nearest<16?.72f:0.f);

    }
};

void Scene::expose(Renderer &r,const Game &g,int id,const View &v,V3 eye,float focal,
                   float cant,const Gunfire &gun,const storm::Weather &weather) {
    const float dt=directed?tick:elapsed;
    elapsed=0;
    if(!layers || v.menu || (!v.showDevice() && !v.detailTier())){
        impact=rollSpeed=0;
        wet=false;
        if(field && field->viewer>=0){
            field->clear();
            glUseProgram(r.film);
            field->canopy(false,r.assetDir);
            glUniform4f(field->inputs.air,0,0,0,0);
            glUniform3f(field->inputs.shafts,0,0,0);
            glUniform1i(field->inputs.poleCount,0);
            glUniform1i(field->inputs.wet,0);
            glUseProgram(r.program);
        }
        return;
    }
    if(!field)field=std::make_shared<Field>(r.film);
    auto &f=*field;
    const Vec q=mist::xz(eye);
    if(f.viewer!=id || f.round!=g.round || f.district!=g.bits.district ||
       f.seed!=g.bits.weatherSeed || g.time+20<f.tickAt || dist(q,f.last)>23){
        f.clear();
        f.viewer=id;f.round=g.round;f.district=g.bits.district;f.seed=g.bits.weatherSeed;
        f.lens.seed=storm::mix(f.seed^unsigned(id+1));
        emitted=wakes=0;
        impact=rollSpeed=0;
    }
    f.last=q;f.tickAt=g.time;
    if(!directed){
        seconds=g.time*tick;
        constexpr int litterBudget[]{384,432,480,512};
        count=v.quality>=View::Medium?litterBudget[v.detailTier()]:v.quality==View::Low?176:96;
    }
    Camera cam(eye,v,focal,cant,r.displayAspect());
    const bool outside=!sheltered(q,g.bits);
    wind=weather.gust;
    if(directed){
        // The film compares two takes of the same gust.
        float crest=storm::ease(.95f,2.35f,seconds)*(1-storm::ease(3.68f,5.57f,seconds));
        wind=calm?.045f:std::min(1.f,.14f+weather.gust*.41f+.79f*crest);
    }
    const Vec air=weather.wind*wind;
    f.drift=f.drift+air*(1.52f*dt);
    if(layers&Litter)f.litter.advance(f.pen,cam,weather,wind,g,id,dt,*this);
    if((layers&Smoke) && v.showDevice()){
        f.smoke.emit(r,cam,g,id,v,gun,air,dt,emitted);
        f.smoke.paint(f.pen,cam,dt);
    }
    // Solid debris writes the same scene depth and surface ID as the
    // buildings, before rain, lights, transparent marks and smoke.
    if(!f.pen.solids.empty()){
        f.pen.solids.swap(r.data);
        r.flush();
        f.pen.solids.swap(r.data);
    }
    glUseProgram(r.film);
    auto &u=f.inputs;
    const auto front=fog::forecast(g.bits,g.time);
    const float density=.65f*front.ground*front.ground;
    const bool mist=(layers&Mist) && density>.0001f && (directed || v.quality>=View::Medium);
    const bool lightShafts=(layers&Mist) && v.detailTier()>=2;
    f.canopy(lightShafts && r.loaded==mapSize::blackpine,r.assetDir);
    const bool shafts=lightShafts && !g.p[id].vision &&
                      !g.p[id].diet.left(Benefit::Heat);
    const auto &poles=r.shadows.poles.air;
    const int poleCount=(layers&Mist) && !g.p[id].vision && !g.p[id].diet.left(Benefit::Heat)
                        ? poles.count : 0;
    if(mist || shafts || poleCount)f.rays(cam);
    glUniform1i(u.poleCount,poleCount);
    if(poleCount){
        glUniform4fv(u.poleBulbs,poleCount,poles.bulb.data());
        glUniform4fv(u.poleAim,poleCount,poles.aim.data());
        glUniform3f(u.poleAir,weather.rain,density,front.dense);
    }
    if(mist){
        f.renderBank(g,cam,id,air,weather.cover,seconds,dt,density,layers&Wake);
        wakes=f.bank.stamps;
    }else{
        if(f.bank.ready)f.bank.tracks={};
        f.bank.ready=false;
        glUniform1i(u.bank,0);
        glUniform4f(u.air,0,0,0,0);
    }
    // The directional road pass replaces the round shaft for a pole.
    // Indoor fittings and daylight still use the two live projections.
    if(shafts){
        const auto &s=r.shadows;
        const float radius=dist(q,{s.bulb.x,s.bulb.z});
        const float local=s.lit ? (1-storm::ease(8,12,radius))*
            (.34f+.48f*weather.rain+.36f*density+.23f*front.dense) : 0.f;
        const float sky=g.night ? 0.f :
            (1-storm::ease(.16f,.87f,weather.cover))*(.44f+.45f*density+.11f*front.dense);
        glUniform4f(u.bulb,s.bulb.x,s.bulb.y,s.bulb.z,s.gel);
        glUniform4f(u.sky,s.centre.x,s.centre.z,s.slope.x,s.slope.z);
        // A flash uses a different direction from the baked sunlight.
        const bool match=f.canopyTex && s.slope.x==daylight::slopeX && s.slope.z==daylight::slopeZ;
        glUniform2f(u.canopyLight,1.f/(2*mapSize::half),match?.072f:0.f);
        glUniform3f(u.shafts,local*(1-s.poleShare)*s.handoff.weight(),sky,s.moving?1.f:0.f);
    }else glUniform3f(u.shafts,0,0,0);
    const bool worn=v.showDevice() && (layers&Glass) && g.p[id].gear.wear(Head)==Visor;
    f.lensTime+=dt;
    // Carry fractional time over to the next frame. A 75 Hz display
    // should still see 60 updates per second.
    const int steps=std::min(6,int((f.lensTime+.00001f)/tick));
    if(!worn || steps){
        // Only drifting rain hits the front when looking down. Headwind
        // and looking up increase the projected area exposed to the sky.
        const float arrival=clamp(.81f+.61f*cam.z.y-.49f*mist::dot(air,mist::xz(cam.z)),.09f,1.f);
        const float cross=mist::dot(air,mist::xz(cam.x));
        if(f.lens.draw(worn,outside,weather.rain*arrival,steps*tick,cross) && f.lens.wet)
            upload(f.wetTex,15,Lens::w,Lens::h,GL_R8,GL_UNSIGNED_BYTE,f.lens.film.data());
        f.lensTime=worn?std::max(0.f,f.lensTime-steps*tick):0;
    }
    wet=worn && f.lens.wet;
    glUniform1i(u.lens,wet?15:0);
    glUniform1i(u.wet,wet);
    glActiveTexture(GL_TEXTURE0);
    glUseProgram(r.program);
}
void Scene::composite(Renderer &r,const View &v,V3 eye,float focal,float cant){
    if(field && !field->pen.points.empty())
        field->pen.draw(r,Camera(eye,v,focal,cant,r.displayAspect()));
}
void Scene::dispose(){
    if(!field)return;
    field->pen.dispose();
    glDeleteTextures(1,&field->bankTex);
    glDeleteTextures(1,&field->wetTex);
    glDeleteTextures(1,&field->canopyTex);
    field.reset();
}
}
