#pragma once
#include <fstream>
#include <optional>
#include <sstream>

// Camera plans come from the two private bake indices. Keep them out of the
// shipped layout. All spatial tests and photographs run in the normal walk.
namespace dc::interiors {
struct Pose {
    Vec pos;
    float yaw, pitch;
};
inline float dot(Vec a, Vec b) { return a.x*b.x + a.z*b.z; }
inline float bearing(Vec d) { return std::atan2(d.x,-d.z); }

struct FloorPlan {
    Vec centre, in;
    float width, depth;
    std::optional<Vec> fixture{};
    Vec across() const { return {-in.z,in.x}; }
    Vec at(float u,float v) const {
        return centre + across()*((u-.5f)*width) + in*((v-.5f)*depth);
    }
    bool contains(Vec p) const {
        return std::abs(dot(p-centre,in))<depth*.5f-.4f &&
               std::abs(dot(p-centre,across()))<width*.5f-.4f;
    }
    bool stand(Vec p,WorldState bits) const {
        return contains(p) && sheltered(p,bits) && !blocked(p,bits,.42f);
    }
    // Test the approach, stopping just short of the fixture's own hull.
    bool seeFixture(Vec p,WorldState bits) const {
        if(!fixture)return false;
        Vec d=*fixture-p;
        return d.len()>2.15f &&
            !Ray{p,*fixture-d*(1.05f/d.len()),elevation(p,bits)+1.62f,1.34f}.loss(bits,true);
    }
};

// Collision leaves some decorative meshes out. Use the same opaque triangle
// test as the loot picker to catch curtains or a lamp in front of the lens.
inline bool unoccluded(Renderer &scene,Vec p,Vec dir,float eye,float distance){
    auto saved=scene.lootFocus;
    scene.lootFocus={{p.x,eye,p.z},{dir.x,0,dir.z},distance,0};
    scene.blockOccluded();
    bool clear=scene.lootFocus.index==0;
    scene.lootFocus=saved;
    return clear;
}

// A sealed building has no former interior. Photograph its actual closed
// door from the street and keep this image out of the playable room count.
inline Pose exterior(const FloorPlan &plan,Vec door,WorldState bits,Renderer &scene){
    for(float range:{5.9f,4.4f,3.2f,2.4f,1.84f,1.39f,1.02f,.84f}){
        for(float offset:{.22f,-.22f,0.f,.49f,-.49f,.82f,-.82f,1.1f,-1.1f}){
            float yaw=bearing(plan.in)+offset;
            Vec dir=front(yaw),pos=door-dir*range;
            if(blocked(pos,bits,.39f) || sheltered(pos,bits))continue;
            Vec to=door-dir*.48f;
            float eye=elevation(pos,bits)+1.62f;
            if(Ray{pos,to,eye,1.62f}.loss(bits,true))continue;
            if(!unoccluded(scene,pos,dir,eye,range-.48f))continue;
            return {pos,yaw,std::atan2(1.94f-eye,range)};
        }
    }
    throw std::runtime_error("No clear view of the sealed door");
}

// Aim from the opposite side or across an aisle. Reward an open foreground,
// long sightlines on both sides of frame, and visible exhibits or finds.
// A blocked cell is often furniture. Show its near face without asking the
// ray to continue through that furniture. Never stand on the cell itself.
inline Pose compose(const FloorPlan &plan,WorldState bits,Renderer &scene,const Pose &first,bool reverse){
    struct Subject {Vec p; float height,weight;};
    vector<Subject> subjects;
    for(int i=0;i<8;i++)for(int j=0;j<8;j++){
        Vec p=plan.at((i+.5f)/8,(j+.5f)/8);
        // Looking over a large flooded void tells little about the landing.
        float height=0;
        for(const auto *b:spatial(bits).get(p).solid)
            if(!b->y && inside(p,*b,.025f))height=std::max(height,b->h);
        if(height>0 && height<.25f)continue;
        subjects.push_back({p,height?1.38f:.81f,height?2.6f:1.f});
    }
    for(const auto &site:world(bits).sites)
        if(plan.contains(site.display()))subjects.push_back({site.display(),site.sy+.27f,5.f});
    Pose choice{};
    float best=-1e6f;
    auto trySpot=[&](Vec p){
        if(!plan.stand(p,bits) || (reverse && dist(p,first.pos)<2.2f))return;
        float eye=elevation(p,bits)+1.62f;
        const bool focus=plan.seeFixture(p,bits);
        vector<Subject> visible;
        for(const auto &s:subjects){
            Vec delta=s.p-p;
            float length=delta.len();
            if(length<1.23f || length>26.f)continue;
            if(Ray{p,s.p-delta*(.36f/length),eye,s.height}.loss(bits,true)>0)continue;
            visible.push_back({delta*(1.f/length),s.height,s.weight*std::min(1.f,10.f/length)});
        }
        // Evaluate a fan of directions. It can be better to face along the
        // landing than to aim at the inaccessible middle of a stairwell.
        for(int k=0;k<32;k++){
            const float yaw=k*pi/16;
            Vec dir=front(yaw);
            if(!plan.contains(p+dir*1.24f))continue;
            if(Ray{p,p+dir*1.47f,eye,eye-.19f}.loss(bits,true))continue;
            float score=0;
            for(const auto &s:visible)score+=clamp((dot(dir,s.p)-.63f)*4,0.f,1.f)*s.weight;
            for(float side:{-.58f,-.29f,.29f,.58f}){
                Vec to=p+front(yaw+side)*2.12f;
                if(!plan.contains(to) || Ray{p,to,eye,eye-.34f}.loss(bits,true))score-=4.f;
            }
            float alignment=dot(dir,front(first.yaw));
            if(reverse)score+=.74f*std::min(10.f,dist(p,first.pos))-9.f*alignment;
            else score+=3.f*alignment-.62f*dist(p,first.pos);
            if(plan.fixture){
                Vec delta=*plan.fixture-p;
                const float length=delta.len();
                const float weight=focus?62.f:24.f;
                if(length>1.8f)score+=weight*clamp((dot(dir,delta)/length-.70f)*4.f,0.f,1.f);
            }
            if(score<=best || !unoccluded(scene,p,dir,eye,1.22f))continue;
            for(float side:{-.5f,.5f})
                if(!unoccluded(scene,p,front(yaw+side),eye+.09f,1.35f))score-=9.f;
            if(score>best){
                best=score;
                choice={p,yaw,-.092f};
            }
        }
    };
    trySpot(first.pos);
    int nx=clamp(int(plan.width/1.34f),5,16),nz=clamp(int(plan.depth/1.34f),5,16);
    for(int i=0;i<nx;i++)for(int j=0;j<nz;j++){
        float dx=.92f/plan.width,dz=.92f/plan.depth;
        trySpot(plan.at(dx+(1-2*dx)*i/(nx-1),dz+(1-2*dz)*j/(nz-1)));
    }
    if(best<=-1e6f)throw std::runtime_error("No clear angle");
    return choice;
}

template<class Photograph>
void survey(App &app,const string &folder,const string &district,Photograph photograph){
    auto bits=app.game.bits;
    const auto &map=trial::layout(bits.district);
    auto &scene=app.scene;
    if(scene.loaded!=bits.district)scene.loadDistrict(bits.district);
    std::ifstream plans(folder+district+"-floors.tsv");
    std::ofstream log(folder+district+"-cameras.tsv");
    if(!plans || !log)throw std::runtime_error("Missing interior survey folder or plan");
    log.precision(9);
    string id;
    int floor;
    FloorPlan building;
    Vec door;
    while(plans>>id>>floor>>building.centre.x>>building.centre.z>>building.in.x>>building.in.z
               >>building.width>>building.depth>>door.x>>door.z){
        if(id[0]!=district[0] || id.find_first_not_of("KSE0123456789-")!=string::npos)
            throw std::runtime_error("Invalid interior ID");
        try {
            FloorPlan plan=building;
            const bool street=floor<0,annex=floor>0;
            string rest;
            std::getline(plans,rest);
            std::istringstream cells(rest);
            // Some asymmetric layouts supply a framing point in the bake.
            // Require it to pass the same collision and lens checks.
            Pose a{};
            cells>>std::ws;
            const bool directed=cells.peek()=='@';
            if(directed){
                Vec aim;
                cells.get();
                if(!(cells>>a.pos.x>>a.pos.z>>aim.x>>aim.z>>a.pitch))
                    throw std::runtime_error("Incomplete camera");
                a.yaw=bearing(aim-a.pos);
            }
            vector<FloorPlan> chambers;
            FloorPlan cell=plan;
            Vec fixture;
            while(cells>>cell.centre.x){
                if(!(cells>>cell.centre.z>>cell.width>>cell.depth>>fixture.x>>fixture.z))
                    throw std::runtime_error("Incomplete chamber dimensions");
                cell.fixture=fixture;
                chambers.push_back(cell);
            }
            const string tag=id+(floor==-2?"-front":street?"-sealed":annex?"-upper":"-inside");
            auto ref=std::find_if(map.views.begin(),map.views.end(),[&](const auto &v){return tag==v.tag;});
            if(street&&!directed){
                a=exterior(plan,door,bits,scene);
            }else if(!directed&&ref!=map.views.end()){
                a={ref->point,ref->yaw,ref->pitch};
            }else if(!directed){
                if(annex)throw std::runtime_error("Missing stair landing");
                // Start at the same point inside the front door on each pass.
                a.pos=door+plan.in*1.14f;
                Vec aim=plan.centre+plan.in*(std::min(5.2f,plan.depth*.7f)-plan.depth*.5f);
                a.yaw=bearing(aim-a.pos);
                a.pitch=-.113f;
            }
            // A street address can be subdivided behind the shopfront. Each
            // chamber gets its own standing point even if no other room sees it.
            if(!chambers.empty())plan=chambers.front();
            if(plan.fixture&&!directed){
                Vec delta=*plan.fixture-a.pos;
                if(plan.seeFixture(a.pos,bits)){
                    // Retain the original view if it already frames the trade.
                    float turn=std::remainder(bearing(delta)-a.yaw,2*pi);
                    a.yaw+=turn-clamp(turn,-.47f,.47f);
                }else a=compose(plan,bits,scene,a,false);
            }
            if(street){
                if(blocked(a.pos,bits,.42f)||sheltered(a.pos,bits)||
                   !unoccluded(scene,a.pos,front(a.yaw),elevation(a.pos,bits)+1.62f,.78f))
                    throw std::runtime_error("Invalid street camera");
            }else if(annex){
                // Upper and lower floors live in the separate in-game strip.
                // Locate this one from its linked stair, never from the pin.
                const auto roof=std::find_if(map.cover.begin(),map.cover.end(),[&](const auto &r){
                    FloorPlan other{r,{-r.c,-r.s},r.w,r.d};
                    return other.contains(a.pos);
                });
                if(roof==map.cover.end())throw std::runtime_error("Missing floor");
                plan={*roof,{-roof->c,-roof->s},roof->w,roof->d};
                a=compose(plan,bits,scene,a,false);
            }else if(!plan.stand(a.pos,bits) ||
                       !plan.contains(a.pos+front(a.yaw)*1.85f) ||
                       !unoccluded(scene,a.pos,front(a.yaw),elevation(a.pos,bits)+1.62f,1.55f)){
                if(directed)throw std::runtime_error("Directed shot is blocked");
                a=compose(plan,bits,scene,a,false);
            }
            auto shoot=[&](const string &name,const Pose &view){
                if(!street && !plan.stand(view.pos,bits))throw std::runtime_error("Invalid standing point");
                app.goTo(view.pos,view.yaw,view.pitch,"");
                if(dist(app.me().pos,view.pos)>.001f)throw std::runtime_error("Walk rejected camera");
                photograph(name);
                log<<name<<'\t'<<view.pos.x<<'\t'<<view.pos.z<<'\t'<<view.yaw<<'\t'
                   <<view.pitch<<'\t'<<app.me().eye(bits)<<'\n';
            };
            shoot(tag,a);
            if(!street){
                if(chambers.size()>1)plan=chambers[1];
                else plan.fixture.reset(); // The entry shot already frames this exhibit.
                shoot(id+(annex?"-upperback":"-reverse"),compose(plan,bits,scene,a,true));
                for(size_t n=2;n<chambers.size();n++){
                    plan=chambers[n];
                    shoot(id+"-room-"+std::to_string(n+1),compose(plan,bits,scene,a,true));
                }
            }
        }catch(const std::exception &err){
            throw std::runtime_error("Interior "+id+": "+err.what());
        }
    }
    if(!plans.eof() || !log)throw std::runtime_error("Interior camera I/O error");
}
} // namespace dc::interiors
