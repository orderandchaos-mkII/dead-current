#pragma once
#include "game.hpp"
#include "vec3.hpp"

namespace dc {
struct Renderer;
struct Vertex;

// A local survey of the rendered district. The underlying grade remains
// analytic. Store just the raised courses, caps and low obstructions above
// it in units of the map's vertex grid. The cache lives with the district.
struct BreachSurface {
    static constexpr int scale=16, directions=128;
    Vec anchor{},centre{},requested{};
    vector<Vec> seats;
    int area=-1,side=0;
    vector<int8_t> course;
    std::array<float,directions> extent{};
    WorldState previous{};
    bool ready=false;
    float nearest=0;
    void survey(const Renderer &renderer,Vec anchor,int area,float radius);
    void prepare(float reach);
    void fit(Vec origin,WorldState bits);
    float height(Vec p) const;
    // Direction need not be normalised. Keep fragments behind the same
    // boundary as the disc, even when its first edge is out of sight.
    float limit(Vec direction,float margin=.0f) const;
    Vec trim(Vec p,float margin=.0f) const;
    V3 at(Vec p,float lift=0) const {return {p.x,height(p)+lift,p.z};}
    void facet(Renderer &out,const Vertex &a,const Vertex &b,const Vertex &c) const;
  private:
    int cell(Vec p) const;
};
} // namespace dc
