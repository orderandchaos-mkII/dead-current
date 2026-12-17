#pragma once
#include "ragdoll.hpp"

namespace dc {
// A rigid rib cage and up to six two-link appendages. The artist's actual
// animated sockets at the fatal contact provide the bind pose. Depending
// on the species, a pair may be hands, forehooves or wing spars.
struct VisitorFall {
    using Point=Ragdoll::Point;
    static constexpr int core=10, limbs=6, count=core+2*limbs;
    using Pose=array<Point,count>;
    struct Chain {
        Point socket{},bend{},tip{};
        float knuckle=.098f, pad=.108f;
    };
    struct Rig {
        array<Chain,limbs> links{};
        // Anchor the head and any load travelling with the rib cage at
        // the animated pose, including a dive or a lowered rack.
        Point head{},load{},carrier{};
        float support=0;
    };
    struct Frame {
        Point center,x,y,z;
        Point vector(Point d) const {return x*d.x+y*d.y+z*d.z;}
        Point place(Point p) const {return center+vector(p);}
    };
    Actor animal{};
    float seconds=0;
    void start(Renderer &r,const Actor &actor,Vec push,unsigned seed,
               WorldState bits,float elapsed,FallImpulse hit);
    void bind(const Rig &chains,Vec push,unsigned seed,WorldState bits,FallImpulse hit);
    Frame frame() const;
    void advance(float dt,WorldState bits);
    int touched(const Strike &s,float &nearest) const;
    void jolt(int index,Point speed);
    bool asleep() const {return sleeping;}
    Point center() const;
    const Pose &pose() const {return points;}
    Point pivot{};
  private:
    Pose rest{},points{},previous{};
    array<float,count> radius{},length{};
    array<Point,limbs> sockets{};
    Point axis{};
    float tipRate=0;
    WorldState terrain{};
    float remainder=0;
    int still=0,age=0,sweep=0;
    bool sleeping=true;
    void step();
};
} // namespace dc
