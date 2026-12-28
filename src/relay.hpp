#pragma once

#include "gear.hpp"

namespace dc::relay {
// The public chronology and the final recovery use TIMELINE.md. Side jobs never seal a story record.
// The site packer reads the public leaves from this same editorial source.
struct Leaf {
    int plate;
    const char *title, *source, *a, *b, *c;
};
constexpr Leaf receipt(int j,int plate,const char *evidence) {
    return {plate,jobs[j].name,traders[jobs[j].vendor],evidence,"",""};
}
inline constexpr Leaf records[] = {
    {28, "Solar collapse", "22 NOV 1980   /   02:18",
     "A particle accelerator in solar orbit comes online during a worldwide broadcast. The first readings indicate success. Then all transmissions cease.",
     "The collisions create superheavy particles that draw matter from a parallel universe.",
     "At 02:18 the Sun collapses into an exotic black hole. It begins ejecting superheavy particles."},
    {2, "The black sun", "22 NOV 1980   /   02:26",
     "About eight minutes after the collapse, its light reaches Earth.",
     "Astronomers confirm the destruction of the Sun. The connection to the experiment is immediately apparent.",
     "The accretion disc still supplies light and heat. Panic spreads worldwide. Governments declare states of emergency."},
    {24, "Grid failure", "23-25 NOV 1980",
     "A geomagnetic storm strikes Earth. Auroras spread across the globe. Satellites fail and entire countries lose power.",
     "Food and fuel run out. Governments impose martial law as millions try to flee the cities.",
     "Public anger turns against the scientists. Armed militias emerge and scientific facilities are fortified."},
    {10, "The Rip", "26 NOV 1980   /   02:18",
     "Exactly four days after the collapse, the first superheavy particles reach Earth. Violet streaks burn through the atmosphere.",
     "On impact, the particles tear open rifts to a parallel universe. Horrors pour through. Seawater floods entire cities.",
     "The military and emergency services are overwhelmed. Fortified laboratories and military facilities become the last refuges."},
    {1, "Dead current", "WINTER 1980   /   THE RIFTS",
     "Survivors discover that the rifts generate a continuous electrical current.",
     "Both ends of a severed cable stay live. Survivors call it dead current.",
     "They use it to power settlements, hospitals and pumping stations."},
    {4, "Flood Authority", "1980-1982   /   THE LABORATORIES",
     "Religious cults worship the Horrors and interpret the catastrophe as divine intervention.",
     "The militias guarding the laboratories take control of the research. They imprison scientists and force them to develop weapons against the Horrors.",
     "The militias consolidate their power under the name Flood Authority."},
    {28, "The misfire", "1982   /   WEAPONS TEST",
     "An experimental discharge temporarily neutralises the effects of the superheavy particles.",
     "A rift closes for eight seconds, then reopens. Permanent closure may be possible.",
     "The Flood Authority classifies the test as a MISFIRE and suppresses the research. A recording of the discharge is smuggled out."},
    {3, "The raiders", "26 NOV 1991   /   ELEVEN YEARS LATER",
     "Survivors live among flooded cities, abandoned industrial districts and fortified settlements.",
     "The black hole continues ejecting superheavy particles. Strikes are becoming more frequent and new rifts open across Earth.",
     "Independent raiders enter dangerous districts to recover supplies, equipment and lost technology."},
#ifdef DC_FULL_DISTRICTS
    receipt(Mara1,0,"The blood bank relies on power from the rifts."),
    receipt(Vale1,1,"Both ends of a severed cable still carry current."),
    receipt(Ion1,2,"The intervals between particle strikes are getting shorter."),
    receipt(Mara2,0,"Hospitals and pumping stations draw from the same source."),
    receipt(Vale2,1,"The furnace was cold during the reading."),
    receipt(Ion2,2,"The scales recorder confirms the signal clock."),
    receipt(Mara3,0,"The laboratory guards imprisoned the scientists."),
    receipt(Vale3,1,"The optical standard matches the test equipment."),
    receipt(Ion3,2,"The guards controlled the research under the name Flood Authority."),
    receipt(Mara4,0,"A recording left the laboratory in 1982."),
    receipt(Vale4,1,"The Flood Authority classified the discharge as a MISFIRE."),
    receipt(Ion4,2,"The recording confirms it. The rift closed for eight seconds, then reopened."),
    receipt(Mara5,0,"Medical supplies are in place for the recovery team."),
    receipt(Vale5,1,"The pump motor is ready for the flooded approach."),
    receipt(Ion5,2,"The recovery team is on the air."),
#else
    receipt(0,0,"Recording recovered."),receipt(1,1,"Sample recovered."),
    receipt(2,2,"Recorder recovered."),receipt(3,0,"Inspection complete."),
    receipt(4,2,"Coil recovered."),
#endif
    {19, "Extraction", "26 NOV 1991   /   RESEARCH FACILITY",
     "A team of raiders enters a flooded research facility and locates the missing research.",
     "A fresh violet streak crosses the sky. A new rift opens.",
     "A Horror emerges and blocks the only extraction route."}
};
constexpr int total=int(std::size(records)), last=total-1;
constexpr int openLeaves=8;
constexpr int rowStep=(631-125-36)/total;
constexpr int rowTop(int i){return 125+i*rowStep+(i>=openLeaves?36:0);}
static_assert(last==openLeaves+storyCount);
constexpr bool available(int leaf,int done) {
    return leaf>=0 && leaf<total && (leaf<openLeaves ||
        (leaf==last ? (done & storyMask)==storyMask : (done & (1<<(leaf-openLeaves)))!=0));
}
} // namespace dc::relay
