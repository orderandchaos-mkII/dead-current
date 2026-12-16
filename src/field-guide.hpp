#pragma once
#include <iterator>

namespace dc::bestiary {
struct Entry {
    const char *subject, *threat, *source;
    const char *paragraphs[3];
    const char *warning;
    int plate;
};
// First four entries follow the same order as the Hollow recording reels.
// The game and the campaign site both read these descriptions.
inline constexpr Entry reports[]={
    {"Rasp","Close pursuit","HOLLOW   /   SPINDLE WORKS",
     {"The first Rasp crawled under a running press at Spindle Works. The night shift mistook the sound of its teeth for a bearing on its way out.",
      "A ring of red eyes surrounds the opening in its body. The long front legs fold flat just before it charges.",
      "Once the rush starts, it carries on in a straight line. The shelving in a narrow aisle leaves little room to dodge."},
     "Listen for the teeth clicking faster. Step out of the aisle or shut a door between you.",15},
    {"Venin","Poison","HOLLOW   /   COLD BUNKER",
     {"The clinic keeps a pair of green sacs in the cold store. Mara used the first fluid drawn from them to make antiserum.",
      "On a living Venin the sacs swell in turns. A long hiss breaks into a handful of short spits as the pressure builds.",
      "The venom keeps draining your strength after you lose the creature. A clean bandage will do nothing for it."},
     "Move across its line of sight when the hiss breaks. Antiserum clears the venom.",15},
    {"Halo","Energy discharge","HOLLOW   /   DRAIN WORKS",
     {"The first photographs came from a fault survey at Drain Works. The violet arc on the film appeared in every shot, a little closer to the crew each time.",
      "A Halo carries a loop of current between its upper lashes. The pitch climbs as the loop draws tight.",
      "It can throw a bolt across the length of a pump hall. A hit takes much of the breath you need to get away."},
     "Put solid cover between you and the crown before the rising note cuts out.",15},
    {"Canker","Bile and spatter","HOLLOW   /   RED SLUICE",
     {"When the west drain backed up, the sluice crew pulled a chain of ivory bladders out of the grate. A full-grown Canker was feeding at the other end.",
      "Look for pale growths around the eyes and a heavy throat hanging below the teeth. The throat contracts three times before it spits.",
      "Bile falls in an arc. The splash can catch a whole crew and the pool slows anyone who crosses it."},
     "Move on the third swallow. Leave room to go around the slick.",15},
    {"The Choir","Summons nearby Hollows","RELAY APPARITION   /   RELAY 09",
     {"Six singers came in to record the midnight service at Relay 09. The engineer logged seven separate voices on the master tape.",
      "The Choir has a single body in a belted coat. Seven pale masks rise from its collar on long black stems. Each mouth holds a different note.",
      "Lifting the relay recording wakes the Choir. The chord carries through the walls and draws nearby Hollows to the entrance."},
     "Pick a second way out before you lift the tape. The first note gives the doorway away.",9},
    {"The Undertide","Submerged ambush","WATER BREACH   /   FLOOD CHANNELS",
     {"Reed Ferry crews used to test the depth with an iron pole. They gave it up when something started climbing the poles.",
      "The Undertide wears a diving shell with a cluster of green eyes behind the glass. Long pink feelers trail below the faceplate.",
      "A heavy step wakes it. The first shock takes your legs. Then the feelers lash out. Given room to leap, it draws a raider into its teeth and spits them clear."},
     "Reach the bank before the rings close. Keep moving. The second circle can follow you onto dry ground.",10}
};
inline constexpr int count=int(std::size(reports));
} // namespace dc::bestiary
