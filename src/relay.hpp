#pragma once

#include "gear.hpp"

namespace dc::relay {
// The public chronology and the final recovery use TIMELINE.md. Keep job slots in save order.
// The site packer reads the public leaves from this same editorial source.
struct Leaf {
    int plate;
    const char *title, *source, *a, *b, *c;
};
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
    {0, "The recording", "MARA   /   DEAD AIR",
     "The recording has been recovered.",
     "The Flood Authority suppressed the results of a weapons test in 1982.",
     "Evidence of the experiment that closed a rift has resurfaced."},
    {1, "The impression", "VALE   /   MILK TEETH",
     "Those white buds on the copper are milk teeth. One had a silver filling. I took it to the man who does the dental work down at Spindle.",
     "He knew the bite. Little girl in the workers' flats. He still had the plaster cast. The tooth slipped into it like a key.",
     "I asked him when he put the silver in. He turned the page in his appointment book and put his finger on next Tuesday."},
    {2, "Overtime", "ION   /   NIGHT SHIFT",
     "The black box recorded sixty people punching in at the timber scales. Fifty-nine of them drew a flood pension for dying at work in '80.",
     "Number sixty was the Inspector. Look at the two cards. She's clocking out of Blackpine in '80 and into the precinct in 1985 on the same stroke of the clock.",
     "I know that stamp. I watched her come down the steps with it the morning she signed my death warrant."},
    {9, "Salt hymn", "MARA   /   SALT HYMN",
     "The salt idol has been recovered.",
     "After the Rip, religious cults began to worship the Horrors.",
     "They interpreted the catastrophe as divine intervention."},
    {2, "The return wire", "ION   /   UNDERCURRENT",
     "Your coil was wound in 1979. They put it under the marsh to warn the city if the tide got too high. Strictly one way.",
     "Plugged it into my desk and spoke the date. The answer was on a tape I made last week. Just my own voice reading out today's date.",
     "I've unplugged the desk. I'm writing this at the kitchen table. Would you mind coming over?"},
#ifdef DC_FULL_DISTRICTS
    {1, "Corrections", "VALE   /   EARLY EDITION",
     "The voice on the cassette gives my name twice. First time it's an obituary. Second time it's a correction.",
     "There's a long silence where the date ought to be. In the background you can hear me counting change for you at the counter.",
     "I put the coins back in the drawer one at a time. On the tape you can hear them going in backwards."},
    {2, "Nine minutes", "ION   /   LAST TRAIN",
     "I put the board back in the reader. Twenty-three tickets punched between the ferry and the station. All at the same time.",
     "The driver came round to see it. Asked if I could get a print of the last punch. His wife took that boat.",
     "We had to wait for the paper to come through. He stood there with his hat in both hands."},
    {0, "A thumbprint", "MARA   /   RETURN POST",
     "The amber was in the unclaimed mail at the Parcel Exchange.",
     "There was a thumbprint under the surface.",
     "Then I turned the stone over. The thumb moved across the glass."},
    {2, "Heat 061", "ION   /   COLD POUR",
     "The recorder keeps a strip of the furnace current for each pour. You can tell where a man leans on the stop. Straight down to zero.",
     "On the last strip there's a second line. The steel was still taking a charge three days after the stop.",
     "Sixty names came over from Spindle. I checked the box for the man on the stop. Sixty-one."},
    {1, "The sight test", "VALE   /   DEAD CENTRE",
     "When I lined your Prism up with one from the crate, I could see the far end of the range at Blackpine. There were two men changing the paper.",
     "One was my old man. I knew him by the way he held the nails in his mouth.",
     "He bent down and wrote something across the bottom of the target. Would I please come and take him off shift."},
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
static_assert(last==openLeaves+jobCount);
constexpr bool available(int leaf,int done) {
    return leaf>=0 && leaf<total && (leaf<openLeaves ||
        (leaf==last ? (done & jobMask)==jobMask : (done & (1<<(leaf-openLeaves)))!=0));
}
} // namespace dc::relay
