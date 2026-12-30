#pragma once
#include "district-instances.hpp"

namespace dc {
// Conservative visibility for the eye only. All occluders come from
// pairs of triangles in the final shipped mesh. A swing door, a shutter
// or a pane can never close a hole in this set.
struct DistrictVisibility {
    using Box=DistrictRanges::Box;
    using Frustum=DistrictRanges::Frustum;
    struct Panel {
        V3 a,b,c,d;
        bool vertical() const {return a.y!=c.y;}
    };
    struct Cell {std::vector<Panel> panels;bool visible=false;};
    std::vector<Cell> cells;
    void reset(size_t n);
    void scan(size_t cell,const uint8_t *bytes,int count,V3 origin);

    // A facade is a plane of solid wall pieces with the complement of
    // their union left open. This includes unmarked cutaways, stairs,
    // intact glass and the full travel of every moving door.
    struct Rect {float left,right,bottom,top;};
    struct Facade {
        int cell;
        V3 axis;
        float plane;
        Rect limits;
        std::vector<Rect> openings;
        bool hides(V3 eye,const Box &bounds) const;
    };
    struct Room {
        Box box{};
        std::vector<int> sides;
        bool occupied=false;
        int state=0;
    };
    std::vector<Facade> facades;
    std::vector<Room> rooms;
    void buildRooms(const DistrictInstances &props);

    // A coarse depth pyramid built from the current camera, independent
    // of resolution and previous frames. Each sample certifies a whole
    // pixel footprint. Uncovered samples and uncertain projections pass.
    struct Depth {
        static constexpr int width=96,height=56,tile=8;
        std::array<float,width*height> pixels;
        std::array<float,width*height/(tile*tile)> farthest;
        V3 eye,x,y,z;
        int covered=0;
        void clear(const Frustum &view);
        void raster(const Panel &panel);
        void reduce();
        bool hides(const Box &bounds) const;
    } depth;
    struct Stats {int panels=0,hidden=0,portals=0,rooms=0;} stats;
    bool portals=true,hierarchical=true,adaptive=true,ready=false;
    V3 eye{};
    void begin(const Frustum &view);
    void visit(size_t index,float distance=0);
    void end();
    bool hidden(const Box &bounds);
    bool hidden(const DistrictInstances::Copy &copy);
    bool hidden(const DistrictInstances::Patch &patch) {return hidden(patch.box);}
};
} // namespace dc
