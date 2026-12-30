#pragma once
#include "render.hpp"
#include "render-trace.hpp"
#include <chrono>
#include <fstream>

namespace survey {
// The deterministic replay owns a single hidden context. Read elapsed
// queries after its existing end-of-frame fence, outside the timed region.
struct Timings {
    using Clock=std::chrono::steady_clock;
    using Time=Clock::time_point;
    enum Mode { Cpu, Gpu, Sync, Film };
    Timings(int width,int height);
    ~Timings();
    Timings(const Timings &)=delete;
    Timings &operator=(const Timings &)=delete;
    void weather(dc::Game &game);
    void begin(int frame,Time start);
    void mark(dc::trace::Phase next);
    void screen(const dc::Renderer &r);
    void submitted();
    void completed();
    void write(const char *view,double total,int shots);

    Mode mode=Cpu;
    std::array<int,4> tiles{};
private:
    static constexpr int phases=dc::trace::Count;
    static constexpr int maxQueries=phases+32;
    int w,h,frame=0,stride=1,n=0;
    bool sampling=false,solid=false;
    dc::trace::Phase phase=dc::trace::Count;
    double update=0,wait=0;
    Time since{},finished{};
    std::array<double,phases> cpu{},gpu{};
    std::array<GLuint,maxQueries> queries{};
    std::array<int,maxQueries> owners{};
    std::ofstream out;
    std::vector<uint8_t> reference,result;
    void film(const dc::Renderer &r);
};
}
