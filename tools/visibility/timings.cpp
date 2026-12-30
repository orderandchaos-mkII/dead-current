#include "timings.hpp"
#include "district-fog.hpp"
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace {
survey::Timings *active=nullptr;
constexpr const char *names[]={
    "setup","models","fixed","live","visibility","prepass","district",
    "sky","actors","effects","weapon","mips","film","hud","pose","portrait","ink"
};
static_assert(std::size(names)==dc::trace::Count);
double ms(survey::Timings::Time a,survey::Timings::Time b){
    return std::chrono::duration<double,std::milli>(b-a).count();
}
}
namespace dc::trace {
void next(Phase phase) { if(active)active->mark(phase); }
void tiles(int sky,int lamp,int poles,int live) {
    if(active)active->tiles={sky,lamp,poles,live};
}
bool studyFilm(){return active && active->mode==survey::Timings::Film;}
}
namespace survey {
Timings::Timings(int width,int height):w(width),h(height) {
    const char *path=std::getenv("DC_TRACE_PATH");
    if(!path || !*path)throw std::runtime_error("Set DC_TRACE_PATH to a CSV file");
    const char *key=std::getenv("DC_TRACE_MODE");
    const std::string style=key ? key : "cpu";
    if(style=="gpu")mode=Gpu;
    else if(style=="sync")mode=Sync;
    else if(style=="film")mode=Film;
    else if(style!="cpu")throw std::runtime_error("Expected cpu, gpu, sync or film");
    if(const char *value=std::getenv("DC_TRACE_STRIDE"))stride=std::stoi(value);
    if(stride<=0)throw std::runtime_error("Nonpositive trace stride");
    if(mode==Gpu){
        GLint bits=0;
        glGetQueryiv(GL_TIME_ELAPSED,GL_QUERY_COUNTER_BITS,&bits);
        if(bits<=0 || glGetError()!=GL_NO_ERROR)
            throw std::runtime_error("GL_TIME_ELAPSED unavailable. Use cpu or sync");
        std::cerr<<"GL_TIME_ELAPSED has "<<bits<<" counter bits\n";
        glGenQueries(maxQueries,queries.data());
    }
    out.exceptions(std::ios::badbit|std::ios::failbit);
    out.open(path);
    out<<std::fixed<<std::setprecision(6);
    if(mode==Film){
        reference.resize(size_t(w)*h*4);
        result.resize(reference.size());
        out<<"frame,effect,first,changed,pixels,full_ms,without_ms,difference_ms\n";
    }else{
        out<<"frame,view,shots,ms,update_ms,wait_ms,audio_ms,solid,sky_tiles,lamp_tiles,pole_tiles,live_tiles";
        for(auto name:names)out<<','<<name<<"_cpu";
        if(mode!=Cpu)for(auto name:names)out<<','<<name<<(mode==Gpu?"_gpu":"_fence");
        out<<'\n';
    }
    active=this;
}
Timings::~Timings(){
    active=nullptr;
    if(mode==Gpu)glDeleteQueries(maxQueries,queries.data());
}
// Choose a real, settled front so storm cover, lighting and the bank
// match. Scope the seed change to the offline fixture before its first step.
void Timings::weather(dc::Game &g){
    const char *key=std::getenv("DC_TRACE_WEATHER");
    if(!key)return;
    const std::string name=key;
    if(name!="rain" && name!="sun")throw std::runtime_error("Expected rain or sun");
    const auto sky=name=="rain" ? dc::storm::Sky::Rain : dc::storm::Sky::Clear;
    g.night=false;
    for(int seed=0;seed<4096;++seed){
        g.bits.weatherSeed=seed;
        const auto cell=dc::storm::cell(g.bits,g.time);
        const auto bank=dc::fog::forecast(cell,g.time);
        if(cell.sky==sky && cell.from==sky && bank.ground>=1 && !bank.dense && cell.end>g.time+1200){
            std::cerr<<name<<" seed "<<seed<<", ground "<<bank.ground<<", until "<<cell.end<<'\n';
            return;
        }
    }
    throw std::runtime_error("Missing weather for film trace");
}
void Timings::begin(int index,Time start){
    frame=index;
    sampling=frame%stride==0;
    if(!sampling || mode==Film)return;
    tiles={};n=0;cpu={};gpu={};
    update=ms(start,Clock::now());
    mark(dc::trace::Setup);
}
void Timings::mark(dc::trace::Phase next){
    if(!sampling || mode==Film)return;
    const auto now=Clock::now();
    if(phase!=dc::trace::Count){
        cpu[phase]+=ms(since,now);
        if(mode==Gpu)glEndQuery(GL_TIME_ELAPSED);
        if(mode==Sync){
            glFinish();
            gpu[phase]+=ms(since,Clock::now());
        }
    }
    phase=next;
    if(mode==Gpu && phase!=dc::trace::Count){
        if(n==maxQueries)throw std::runtime_error("Too many rendering passes");
        owners[n]=phase;
        glBeginQuery(GL_TIME_ELAPSED,queries[n++]);
    }
    since=Clock::now();
}
void Timings::screen(const dc::Renderer &r){
    if(!sampling)return;
    if(mode==Film) {
        if(frame)film(r);
    } else {
        solid=r.solid.id && r.program==r.solid.id;
        mark(dc::trace::Hud);
    }
}
void Timings::submitted(){mark(dc::trace::Count);}
void Timings::completed(){
    if(!sampling || mode==Film)return;
    finished=Clock::now();
    wait=ms(since,finished);
}
void Timings::write(const char *view,double total,int shots){
    if(!sampling || mode==Film)return;
    const auto audio=ms(finished,Clock::now());
    for(int i=0;i<n;i++){
        GLuint64 elapsed=0;
        glGetQueryObjectui64v(queries[i],GL_QUERY_RESULT,&elapsed);
        gpu[owners[i]]+=double(elapsed)*1.e-6;
    }
    out<<frame<<','<<view<<','<<shots<<','<<total<<','<<update<<','<<wait<<','<<audio<<','<<solid;
    for(int count:tiles)out<<','<<count;
    for(double value:cpu)out<<','<<value;
    if(mode!=Cpu)for(double value:gpu)out<<','<<value;
    out<<'\n';
}
// A pair of full-screen resolves from identical colour, depth and mipmaps.
// Alternate ABBA and BAAB ordering. Do not time the readbacks, UI, particle
// simulation, mip generation, or shader warm-up as part of an effect.
void Timings::film(const dc::Renderer &r){
    GLint program=0;
    glGetIntegerv(GL_CURRENT_PROGRAM,&program);
    const GLint omit=glGetUniformLocation(r.film,"omitEffect");
    if(omit<0 || GLuint(program)!=r.film)throw std::runtime_error("Expected instrumented film pass before HUD");
    auto read=[&](auto &pixels){glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());};
    read(reference);
    auto draw=[&](int effect){
        glUniform1i(omit,effect);
        const auto t=Clock::now();
        glDrawArrays(GL_TRIANGLES,0,3);
        glFinish();
        return ms(t,Clock::now());
    };
    const int sample=frame/stride;
    constexpr const char *effects[]={"mist","reflection","daylight"};
    for(int pass=0;pass<3;++pass){
        const int effect=1+(sample+pass)%3;
        const bool first=(sample+effect)%2==0;
        draw(effect);
        read(result);
        int changed=0;
        for(size_t i=0;i<result.size();i+=4)
            changed+=reference[i]!=result[i] || reference[i+1]!=result[i+1] || reference[i+2]!=result[i+2];
        draw(0);
        double full=0,without=0;
        for(bool original:{first,!first,!first,first}){
            if(original)full+=.5*draw(0);
            else without+=.5*draw(effect);
        }
        out<<frame<<','<<effects[effect-1]<<','<<first<<','<<changed<<','<<w*h
           <<','<<full<<','<<without<<','<<full-without<<'\n';
    }
    draw(0);
    read(result);
    if(result!=reference)throw std::runtime_error("Film replay did not restore the frame");
}
}
