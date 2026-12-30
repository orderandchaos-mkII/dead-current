#pragma once
#include "utility-fx.hpp"
// Paired native eye-level views for the street utilities and planted yards.
// The input points are in civil plan coordinates, like pads.cjs and the plans.
namespace dc {
// Native control pairs. Find a clear standing position and wait for a real
// event on the district clock. No extra light, seed or mesh in the scene.
template<class Shoot,class Match> void inspectFaults(App &app,const string &key,Shoot shoot,Match match) {
    auto &g=app.game;
    auto &v=app.v;
    const auto &layout=trial::layout(g.bits.district);
    const auto &grid=utility::wiring(g.bits.district);
    if(app.scene.loaded!=g.bits.district)app.scene.loadDistrict(g.bits.district);
    int good=0,bad=0;
    for(const auto &s:layout.sources)if(s.kind==utility::tube){
        uint8_t seed=0;
        for(size_t i=0;i<layout.lamps.size();i++)
            if(dist(s.pos,layout.lamps[i])<.01f && std::abs(s.height-layout.lamps[i].y)<.31f)
                seed=grid.seeds[i];
        if(seed!=(s.seed>=128?s.seed:0))throw std::runtime_error("Wrong ballast at "+key);
        if(seed)bad++;else good++;
    }
    if(!good || !bad || !grid.wire.seed)throw std::runtime_error("Missing utility at "+key);
    const int saved=g.time;
    const bool flashes=v.lightning;
    for(int kind:{utility::tube,utility::cable}){
        const bool room=kind==utility::tube;
        const string tag=key+(room?"-tube-":"-wire-");
        bool found=false;
        for(const auto &s:layout.sources) {
            if(s.kind!=kind || !utility::faulty(kind,s.seed))continue;
            Vec camera{};
            for(int j=0;j<24 && !found;j++){
                const auto dir=front((j%12)*pi/6);
                const float distance=(room?3.45f:3.14f)-(j/12)*.92f;
                const auto p=s.pos-dir*distance;
                const float h=elevation(p,g.bits)+1.62f;
                if(blocked(p,g.bits,.46f)||sheltered(p,g.bits)!=room||
                   !interiors::unoccluded(app.scene,p,dir,h,.97f))continue;
                auto savedFocus=app.scene.lootFocus;
                app.scene.lootFocus={{p.x,h,p.z},V3::unit({s.pos.x-p.x,s.height-h,s.pos.z-p.z}),
                                     std::hypot(distance,s.height-h)-.24f,0};
                app.scene.blockOccluded();
                found=app.scene.lootFocus.index==0;
                app.scene.lootFocus=savedFocus;
                if(found)camera=p;
            }
            if(!found)continue;
            auto delta=s.pos-camera;
            const float focus=s.height-(room?.74f:.32f);
            app.goTo(camera,std::atan2(delta.x,-delta.z),std::atan2(focus-elevation(camera,g.bits)-1.62f,delta.len()),"");
            int start=7200;
            while(start<limit && utility::cue(start,kind,s.seed)!=1)++start;
            if(start>=limit)throw std::runtime_error("No fault trigger at "+tag);
            std::cout<<tag<<"seed "<<int(s.seed)<<" tick "<<start<<" camera "<<camera.x<<" "<<camera.z<<"\n";
            auto take=[&](const char *name,int offset,bool on=true){
                if(!match(tag+name))return;
                g.time=start+offset;
                v.lightning=on;
                v.flash=0;
                shoot(tag+name);
                float value[4]{};
                const int id=s.seed&127;
                string slot="tubeLevels["+std::to_string(id/4)+"]";
                GLint location=room?glGetUniformLocation(app.scene.program,slot.c_str()):app.scene.u.cableArc;
                if(location<0)throw std::runtime_error("Missing utility uniform");
                glGetUniformfv(app.scene.program,location,value);
                float expected=on?utility::level(g.time,kind,s.seed):float(room);
                if(std::abs(value[room?id%4:3]-expected)>.001f)throw std::runtime_error("Utility drift at "+tag+name);
            };
            take("idle",-2);
            take(room?"dip":"burst",10);
            take(room?"retry":"fall",utility::onset(kind,s.seed,2)+5);
            take(room?"catch":"tail",utility::onset(kind,s.seed,3)+(room?15:9));
            take("reduced",10,false);
            break;
        }
        if(!found)throw std::runtime_error("No walkable utility view at "+tag);
    }
    g.time=saved;
    v.lightning=flashes;
}
template<class Shoot,class Match> void inspectUtilities(App &app,const string &key,Shoot shoot,Match match){
    const auto bits=app.game.bits;
    auto &scene=app.scene;
    if(scene.loaded!=bits.district)scene.loadDistrict(bits.district);
    auto view=[&](string name,float x,float z,float tx,float tz,float height) {
        string tag=key+"-"+name;
        if(!match(tag))return;
        Vec origin{z-275,500-x},to{tz-275,500-tx};
        bool found=false;
        Vec p{};
        float score=-1e9f;
        for(int r=0;r<=12;r++){
            for(int i=0;i<(r?18:1);i++){
                const float a=i*.349066f+.3f*r;
                auto q=origin+Vec{std::cos(a),std::sin(a)}*(r*.685f);
                if(blocked(q,bits,.48f)||sheltered(q,bits))continue;
                const float d=dist(q,to);
                if(d<2.4f)continue;
                Vec dir=(to-q)*(1.f/d);
                float eye=elevation(q,bits)+1.62f;
                if(!clear(q,q+dir*1.1f,bits))continue;
                // Prefer an unobstructed eye line, including the lower
                // legs of a tower, near the authored standing point.
                float value=-r;
                for(float y:{height,height*.46f})
                   value-=8*Ray{q,to-dir*.84f,eye,y}.loss(bits,true);
                for(auto b:spatial(bits).get(q).brush)
                    if(b->h>1.04f && inside(q,*b,.36f))value-=7;
                if(value>score && interiors::unoccluded(scene,q,dir,eye,.85f)){
                    score=value;p=q;found=true;
                }
            }
            if(score>=-r)break;
        }
        if(!found)throw std::runtime_error("No walkable vantage for "+tag);
        auto aim=to-p;
        const float pitch=std::atan2(height-elevation(p,bits)-1.62f,aim.len());
        app.goTo(p,std::atan2(aim.x,-aim.z),pitch,"");
        shoot(tag);
    };
    if(!bits.district) {
        view("relay",361,112,360,76,11);
        view("works",449,226,467,189,12);
        view("intake",449,219,450,235,5.49f);
        view("tower",455,207,467,189,10);
        view("showroom",198.43f,281.18f,210.44f,299.53f,3.56f);
        view("arcade",204,288,217,287,3.61f);
        view("lane",214,305,215.66f,300.46f,1.68f);
        view("seals",221,267,225,272,1.85f);
        view("court",249,334,244,328,1.8f);
        view("clinic",620,430,626,430,1.74f);
        view("lodgings",655,436,654,430,2);
    }else{
        view("intake",528,155,518,132,9.41f);
        view("mill",651,128,648,87,12.9f);
        view("water",603,191,582,184,8.63f);
        view("bank",713,220,693,209,8.9f);
        view("transfer",778,224,793,230,4.81f);
        view("parish",182,420,188,422,1.74f);
        view("tenements",761,252,762,246,1.8f);
        view("market",571,363,569,369,2.02f);
    }
}
}
