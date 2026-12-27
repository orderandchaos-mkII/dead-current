#include "render.hpp"
#include "atmosphere/bank.hpp"
#include "atmosphere/litter.hpp"
#include "atmosphere/vapour.hpp"
#include "atmosphere/visor.hpp"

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
    GLuint bankTex=0,wetTex=0;
#ifdef DC_WEB
    std::array<uint8_t,Bank::side*Bank::side*4> webTexels{};
#endif
    struct Inputs {
        GLint eye,across,up,forward,bank,origin,air,light,lens,datum,cover,wet;
    } inputs{};
    explicit Field(GLuint program){
        auto loc=[&](const char *name){return glGetUniformLocation(program,name);};
        inputs={loc("bankEye"),loc("bankRight"),loc("bankUp"),loc("bankForward"),
                loc("bank"),loc("bankOrigin"),loc("bankAir"),loc("bankLight"),
                loc("wetFilm"),loc("bankDatum"),loc("bankCover"),loc("wetLens")};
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
#ifdef DC_WEB
            // The existing texture bridge accepts bytes. Encode sixteen
            // metres of local relief. Native uses half floats on the GPU.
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
        auto vec=[](GLint name,V3 v){glUniform3f(name,v.x,v.y,v.z);};
        vec(inputs.eye,eye);vec(inputs.across,cam.x);vec(inputs.up,cam.y);vec(inputs.forward,cam.z);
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
    if(!layers || v.menu || !v.showDevice()){
        impact=rollSpeed=0;
        wet=false;
        if(field && field->viewer>=0){
            field->clear();
            glUseProgram(r.film);
            glUniform4f(field->inputs.air,0,0,0,0);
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
        count=v.quality>=View::High?384:v.quality==View::Low?176:96;
    }
    Camera cam(eye,v,focal,cant,float(r.width)/r.height);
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
    if(layers&Smoke){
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
    if((layers&Mist) && density>.0001f && (directed || v.quality>=View::High)){
        f.renderBank(g,cam,id,air,weather.cover,seconds,dt,density,layers&Wake);
        wakes=f.bank.stamps;
    }else{
        if(f.bank.ready)f.bank.tracks={};
        f.bank.ready=false;
        glUniform1i(u.bank,0);
        glUniform4f(u.air,0,0,0,0);
    }
    const bool worn=(layers&Glass) && g.p[id].gear.wear(Head)==Visor;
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
        field->pen.draw(r,Camera(eye,v,focal,cant,float(r.width)/r.height));
}
void Scene::dispose(){
    if(!field)return;
    field->pen.dispose();
    glDeleteTextures(1,&field->bankTex);
    glDeleteTextures(1,&field->wetTex);
    field.reset();
}
}
