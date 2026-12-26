#pragma once

#include "gear.hpp"

namespace dc::relay {
// A desk full of contradictory evidence. No new progress bits or second save.
// The site packer reads the public leaves from this same editorial source.
struct Leaf {
    int plate;
    const char *title, *source, *a, *b, *c;
};
inline constexpr Leaf records[] = {
    {18, "The first ring", "NORTH RELAY   /   17 NOV 1980",
     "At 02:10 the night operator at North Relay took a call from himself.",
     "\"Get everyone off the ground floor. You've got eight minutes.\"",
     "He spent seven of them ringing doorbells. At 02:18 the street split open. A tram came through at full speed, every window black with people. They were all looking back."},
    {10, "The Rip", "KESTREL INQUIRY   /   WITNESS 06",
     "I was up on the lodge roof. Through the rip in the street I could see Kestrel in broad daylight. The washing was out on our line.",
     "Then the houses opened up. Horrors came pouring out above the shops. The first one overtook the tram.",
     "The sea came last. By 03:18 we'd barricaded the labs. We gave them every drop of diesel we had. We thought the scientists could save us."},
    {28, "First light", "HESH TAN   /   PERIHELION TAPES",
     "One probe fired a beam into a solar flare. The other was there to count the particles. Both went dead. Then the street opened.",
     "Weeks later we found the pulse pattern in a piece of glass. Five pairs and a gap.",
     "We'd made grains heavy enough to pull in matter from other worlds. The black hole swallowed the Sun. It's still throwing those grains at us."},
    {28, "Dead current", "HESH TAN   /   SPINDLE WORKS",
     "Cut a wire down here and both ends stay live. That's dead current. We ran the maternity ward on it.",
     "The first Lumen shot closed a tear for eight seconds. The Authority filed it as a misfire. There's a tape of the pulse out there. Half the raiders in Kestrel want it.",
     "Before you shut the last tear, get down to the pump house. Listen to what's keeping us dry."},
    {30, "The dry line", "MUNICIPAL HEARING   /   EXHIBIT B",
     "First night I watched a tram conductor hold the lab door open for a hundred families. Same man locked the scientists in.",
     "The militia took their papers. Chained them to the benches. Everything they built from then on had to be a weapon.",
     "By the second winter they called themselves the Flood Authority. They charged us rent by the stair."},
    {29, "Second Voice", "TIDE CHAPEL   /   FOUND ON A PEW",
     "The day the lab confessed, I took down my daughter's science prizes. I brought her chair to the chapel.",
     "The first voice from that chair told me what I wanted to hear. The second told me where to dig.",
     "The Authority calls them Horrors. We call them the Throughborn. We built them a church."},
    {31, "Black wax", "RUE   /   WIRE RUNNERS",
     "Pink wax means there's money for a reply. Black means the sender is dead. Either way you finish the walk.",
     "I carried my own death notice from Reed Ferry to the Exchange. It had tomorrow's date on it and the name of the boy I'd been sleeping with.",
     "I went home a different way. That's the first seal I broke."},
    {0, "Last night", "MARA   /   17 NOV 1991",
     "I was nine when my brother put me on the roof. Before he went back down he tied the belt of my dressing gown round the aerial.",
     "Mum kept him on the night rota. When I took over I left him there. Eleven years and yesterday I nearly took his name off.",
     "At 02:10 the receiver clicked. Eli sounded out of breath. He asked why I'd left him on hold."},
    {0, "Seven knocks", "MARA   /   DEAD AIR",
     "Thanks for bringing the tape back. I played it through the good ear. That's our old lift in the background. It used to shudder between four and five.",
     "Then seven knocks, and me at nine years old, upstairs, saying I can't get the belt undone.",
     "I never told anyone that. Here, put your thumb on the reel. Feel that? Somebody's trying to wind it back."},
    {1, "The impression", "VALE   /   MILK TEETH",
     "Those white buds on the copper are milk teeth. One had a silver filling. I took it to the man who does the dental work down at Spindle.",
     "He knew the bite. Little girl in the workers' flats. He still had the plaster cast. The tooth slipped into it like a key.",
     "I asked him when he put the silver in. He turned the page in his appointment book and put his finger on next Tuesday."},
    {2, "Overtime", "ION   /   NIGHT SHIFT",
     "The black box recorded sixty people punching in at Spindle. Fifty-nine of them drew a flood pension for dying at work in '80.",
     "Number sixty was the Inspector. Look at the two cards. She's clocking out of Spindle in '80 and into the precinct in 1985 on the same stroke of the clock.",
     "I know that stamp. I watched her come down the steps with it the morning she signed my death warrant."},
    {9, "The empty chair", "MARA   /   SALT HYMN",
     "The idol is hollow. Little slips of paper inside, rolled tight as pins. Everyone at the chapel got to name one person to bring back.",
     "There's a second name on the back of every slip. Mine has Eli on the front, in my mother's handwriting.",
     "On the back, in the same hand, it says Mara. I was nine. What did they tell her would happen to me?"},
    {2, "The return wire", "ION   /   UNDERCURRENT",
     "Your coil was wound in 1979. They put it under the marsh to warn the city if the tide got too high. Strictly one way.",
     "Plugged it into my desk and spoke the date. The answer was on a tape I made last week. Just my own voice reading out today's date.",
     "I've unplugged the desk. I'm writing this at the kitchen table. Would you mind coming over?"},
#ifdef DC_FULL_DISTRICTS
    {1, "Corrections", "VALE   /   EARLY EDITION",
     "The voice on the cassette gives my name twice. First time it's an obituary. Second time it's a correction.",
     "There's a long silence where the date ought to be. In the background you can hear me counting change for you at the counter.",
     "I put the coins back in the drawer one at a time. On the tape you can hear them going in backwards."},
#ifdef DC_HIGHCROSS
    {2, "Nine minutes", "ION   /   LAST TRAIN",
     "I put the board back in the reader. Twenty-three tickets punched between the ferry and the station. Every one of them at 02:10.",
     "The driver came round to see it. Asked if I could get a print of the last punch. His wife took that boat.",
     "We had to wait for the paper to come through. He stood there with his hat in both hands."},
    {0, "A thumbprint", "MARA   /   RETURN POST",
     "Mum used to set things in resin. The baby's first tooth. A curl of hair. She made a pair of cuff links for Dad with our fingerprints in them.",
     "I thought one of them had fallen out of the parcel. I could see the mark of a little thumb.",
     "Then I turned the stone over. The thumb moved across the glass."},
#ifdef DC_BLACKPINE
    {2, "Heat 061", "ION   /   COLD POUR",
     "The recorder keeps a strip of the furnace current for each pour. You can tell where a man leans on the stop. Straight down to zero.",
     "On the last strip there's a second line. Five pairs, a gap, five more. The steel was still taking a charge three days after the stop.",
     "Sixty names came over from Spindle. I checked the box for the man on the stop. Sixty-one."},
    {1, "The sight test", "VALE   /   DEAD CENTRE",
     "When I lined your Prism up with one from the crate, I could see the far end of the range at Blackpine. There were two men changing the paper.",
     "One was my old man. I knew him by the way he held the nails in his mouth.",
     "He bent down and wrote something across the bottom of the target. Would I please come and take him off shift."},
    {18, "One minute left", "NORTH RELAY   /   OUTGOING",
     "Ion lined the ten records up by the hum on the wire. Underneath it all you can hear the switchboard opening a line to 17 November 1980.",
#else
    {18, "One minute left", "NORTH RELAY   /   OUTGOING",
     "Ion lined the eight records up by the hum on the wire. Underneath it all you can hear the switchboard opening a line to 17 November 1980.",
#endif
#else
    {18, "One minute left", "NORTH RELAY   /   OUTGOING",
     "Ion lined the six records up by the hum on the wire. Underneath it all you can hear the switchboard opening a line to 17 November 1980.",
#endif
#else
    {18, "One minute left", "NORTH RELAY   /   OUTGOING",
     "Ion lined the five records up by the hum on the wire. Underneath it all you can hear the switchboard opening a line to 17 November 1980.",
#endif
     "Eli's last minute is still running. You can hear him dial the relay. Then a chair scrapes across the floor of Mara's surgery, here, tonight.",
     "The warning at the start of the tape is in his voice. The breath he takes before it is yours."}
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
