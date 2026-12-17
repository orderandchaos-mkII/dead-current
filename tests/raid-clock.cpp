#include "raid-clock.hpp"
#include <cstdio>
#include <stdexcept>
#include <iostream>

using namespace dc;
#define CHECK(e) do { if(!(e)) throw std::runtime_error(#e); } while(false)
int main() {
    constexpr int r=RaidClock::rate, start=limit-120*r;
    CHECK(RaidClock(-1).text()=="08:00");
    CHECK(RaidClock(0).text()=="08:00");
    CHECK(RaidClock(start-1).text()=="02:01");
    CHECK(!RaidClock(start-1).urgent());
    CHECK(RaidClock(start).text()=="02:00");
    CHECK(RaidClock(start).warning());
    CHECK(RaidClock(start+1).text()=="02:00");
    CHECK(RaidClock(start+r).text()=="01:59");
    CHECK(RaidClock(start+5*r-1).warning());
    CHECK(!RaidClock(start+5*r).warning());
    CHECK(RaidClock(start+5*r).urgent());
    CHECK(!RaidClock(limit-30*r-1).finalSeconds());
    CHECK(RaidClock(limit-30*r).finalSeconds());
    CHECK(RaidClock(limit-1).text()=="00:01");
    CHECK(RaidClock(limit+9).text()=="00:00");
    CHECK(!RaidClock(limit).urgent());
    CHECK(!RaidClock(limit).warning());
    for (int t=0;t<=limit;++t) {
        const RaidClock c(t);
        int left=(limit-t+r-1)/r;
        char s[16];
        std::snprintf(s,sizeof(s),"%02d:%02d",left/60,left%60);
        CHECK(c.text()==s);
    }
    // Irregular snapshots, repeated frames, and a fresh raid after debrief.
    for(int step:{1,2,7,13,31,83}) {
        int cues=0;
        RaidClock previous(limit);
        for (int t=0;t<=limit;t+=step) {
            RaidClock current(t);
            cues+=current.crossed(previous);
            CHECK(!current.crossed(current));
            previous=current;
        }
        CHECK(cues==1);
    }
    std::cout<<"All raid ticks, threshold, skipped snapshots and expiry passed.\n";
}
