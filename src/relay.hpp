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
    {18, "The first ring", "NORTH RELAY   /   17 NOV 1986",
     "At 02:10 the night operator at North Relay took a call from himself.",
     "\"Get everyone off the ground floor. You've got eight minutes.\"",
     "He spent seven of them ringing doorbells. At 02:18 the street split open. A tram came through at full speed, every window black with people. They were all looking back."},
    {10, "The Rip", "KESTREL INQUIRY   /   WITNESS 06",
     "I was up on the lodge roof. Through the rip in the street I could see Kestrel in broad daylight. The washing was out on our line.",
     "Something walked across the sky down there. Took it a good half minute to get one foot over the gasworks. Then the whole sky stood on end and the sea came through.",
     "I watched the first Horrors come up the bank on their hands. For a while I thought they were people trying to get out."},
    {28, "Dead current", "HESH TAN   /   SPINDLE WORKS",
     "Cut a wire in the old quarter and sometimes both ends stay live. Vale's father called it dead current. We ran the maternity ward on it when the diesel gave out.",
     "The first winter we lost a hundred men a week to the Horrors. Eighteen months later we had pulse frames, night glass and a copper hand that could feel heat.",
     "They want us to shut the Rip. I'll tell you what I told them. Go down to the pump house and listen to what's keeping this city above water."},
    {30, "The dry line", "MUNICIPAL HEARING   /   EXHIBIT B",
     "First week, the fire crews painted a blue line on every stairwell. Sleep above the line and the water can't get you.",
     "Second winter, the crews had uniforms and a new name. The Flood Authority charged rent by the stair. My kitchen was legal. My bedroom was outside the city.",
     "When they came to take my daughter I gave her my fireman's axe. That was the first night they lost a stairwell."},
    {29, "Second Voice", "TIDE CHAPEL   /   FOUND ON A PEW",
     "Bring a chair for yourself and one for the person you miss. If the empty chair speaks, listen to the end. The first voice can only say what you remember.",
     "The second voice knows where the body lies. In the first winter it led us to thirty-six of our children. The Authority calls them Horrors.",
     "We call them the Throughborn. We built them a church."},
    {31, "Black wax", "RUE   /   WIRE RUNNERS",
     "Pink wax means there's money for a reply. Black means the sender is dead. Either way you finish the walk.",
     "I carried my own death notice from Reed Ferry to the Exchange. It had tomorrow's date on it and the name of the boy I'd been sleeping with.",
     "I went home a different way. That's the first seal I broke."},
    {0, "Last night", "MARA   /   17 NOV 2027",
     "I was nine when my brother put me on the roof. Before he went back down he tied the belt of my dressing gown round the aerial.",
     "Forty-one years I've kept him on the night rota. The other nurses humour me. Yesterday I nearly took his name off.",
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
     "The black box recorded sixty people punching in at Spindle. Fifty-nine of them drew a flood pension for dying at work in '86.",
     "Number sixty was the Inspector. Look at the two cards. She's clocking out of Spindle in '86 and into the precinct in 2005 on the same stroke of the clock.",
     "I know that stamp. I watched her come down the steps with it the morning she signed my death warrant."},
    {9, "The empty chair", "MARA   /   SALT HYMN",
     "The idol is hollow. Little slips of paper inside, rolled tight as pins. Everyone at the chapel got to name one person to bring back.",
     "There's a second name on the back of every slip. Mine has Eli on the front, in my mother's handwriting.",
     "On the back, in the same hand, it says Mara. I was nine. What did they tell her would happen to me?"},
    {2, "The return wire", "ION   /   UNDERCURRENT",
     "Your coil was wound in 1985. They put it under the marsh to warn the city if the tide got too high. Strictly one way.",
     "Plugged it into my desk and spoke the date. The answer was on a tape I made last week. Just my own voice reading out today's date.",
     "I've unplugged the desk. I'm writing this at the kitchen table. Would you mind coming over?"},
#ifdef DC_FULL_DISTRICTS
    {1, "Corrections", "VALE   /   EARLY EDITION",
     "The voice on the cassette gives my name twice. First time it's an obituary. Second time it's a correction.",
     "There's a long silence where the date ought to be. In the background you can hear me counting change for you at the counter.",
     "I put the coins back in the drawer one at a time. On the tape you can hear them going in backwards."},
    {18, "One minute left", "NORTH RELAY   /   OUTGOING",
     "Ion lined the six records up by the hum on the wire. Underneath it all you can hear the switchboard opening a line to 17 November 1986.",
#else
    {18, "One minute left", "NORTH RELAY   /   OUTGOING",
     "Ion lined the five records up by the hum on the wire. Underneath it all you can hear the switchboard opening a line to 17 November 1986.",
#endif
     "Eli's last minute is still running. You can hear him dial the relay. Then a chair scrapes across the floor of Mara's surgery, here, tonight.",
     "The warning at the start of the tape is in his voice. The breath he takes before it is yours."}
};
constexpr int openLeaves=7, total=int(std::size(records)), last=total-1;
static_assert(last==openLeaves+jobCount);
constexpr bool available(int leaf,int done) {
    return leaf>=0 && leaf<total && (leaf<openLeaves ||
        (leaf==last ? (done & jobMask)==jobMask : (done & (1<<(leaf-openLeaves)))!=0));
}
} // namespace dc::relay
