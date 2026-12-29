#pragma once
#include "gear.hpp"
#include <iterator>

namespace dc::bestiary {
struct Entry {
    HorrorKind kind;
    const char *subject, *threat, *source;
    const char *paragraphs[3];
    const char *warning;
    int plate;
};
// First four entries follow the same order as the Hollow recording reels.
// The game and the campaign site both read these descriptions.
inline constexpr Entry reports[]={
    {HorrorKind::Rasp,"Rasp","Close pursuit","HOLLOW   /   SPINDLE WORKS",
     {"The first Rasp crawled under a running press at Spindle Works. The night shift mistook the sound of its teeth for a bearing on its way out.",
      "A ring of red eyes surrounds the opening in its body. The long front legs fold flat just before it charges.",
      "Once the rush starts, it carries on in a straight line. The shelving in a narrow aisle leaves little room to dodge."},
     "Listen for the teeth clicking faster. Step out of the aisle or shut a door between you.",15},
    {HorrorKind::Venin,"Venin","Poison","HOLLOW   /   COLD BUNKER",
     {"The clinic keeps a pair of green sacs in the cold store. Mara used the first fluid drawn from them to make antiserum.",
      "On a living Venin the sacs swell in turns. A long hiss breaks into a handful of short spits as the pressure builds.",
      "The venom keeps draining your strength after you lose the creature. A clean bandage will do nothing for it."},
     "Move across its line of sight when the hiss breaks. Antiserum clears the venom.",15},
    {HorrorKind::Halo,"Halo","Energy discharge","HOLLOW   /   DRAIN WORKS",
     {"The first photographs came from a fault survey at Drain Works. The violet arc on the film appeared in every shot, a little closer to the crew each time.",
      "A Halo carries a loop of current between its upper lashes. The pitch climbs as the loop draws tight.",
      "It can throw a bolt across the length of a pump hall. A hit takes much of the breath you need to get away."},
     "Put solid cover between you and the crown before the rising note cuts out.",15},
    {HorrorKind::Canker,"Canker","Bile and spatter","HOLLOW   /   RED SLUICE",
     {"When the west drain backed up, the sluice crew pulled a chain of ivory bladders out of the grate. A full-grown Canker was feeding at the other end.",
      "Look for pale growths around the eyes and a heavy throat hanging below the teeth. The throat contracts three times before it spits.",
      "Bile falls in an arc. The splash can catch a whole crew and the pool slows anyone who crosses it."},
     "Move on the third swallow. Leave room to go around the slick.",15},
    {HorrorKind::Choir,"The Choir","Pressure waves and a close grab","FIRST RECORDED   /   RELAY 09",
     {"Six singers came in to record the midnight service at Relay 09. The engineer logged seven separate voices on the master tape.",
      "Seven pale faces rest above one collar. The eyes stay closed until it hears something it wants. Then all seven mouths open.",
      "The first chord breaks capillaries in the ear. Hollows come running. The Choir reaches with both arms and sings against the face."},
     "It takes a few seconds to catch its breath after a rush.",9},
    {HorrorKind::Count,"The Undertide","Submerged ambush","WATER BREACH   /   FLOOD CHANNELS",
     {"Reed Ferry crews used to test the depth with an iron pole. They gave it up when something started climbing the poles.",
      "The Undertide wears a diving shell with a cluster of green eyes behind the glass. Pink feelers knot beneath the faceplate.",
      "A heavy step wakes it. The shock takes your legs. Then it jumps. You hear the claws hit the bank just before the teeth close."},
     "Reach the bank before the rings close. Keep moving. The second circle can follow you onto dry ground.",10},
    {HorrorKind::Operator,"Night Operator","Eye contact and a live cable","NORTH RELAY   /   TEST CIRCUIT",
     {"Twelve televisions in a shop window show the same face at different ages. The red headphones are identical on every screen.",
      "Some calls leave a dial tone in the room after the receiver goes down. Listen for a second pair of boots.",
      "The picture steadies when he finds a face. The shock pitches you forward. A loop of flex goes out low, even if he loses the picture."},
     "Look away. Get off the line he picked. The cord has weight behind it.",18},
    {HorrorKind::Listener,"The Listener","Sound pursuit and pressure","FERRY SHED   /   HARBOUR BAND",
     {"Launch Six went down under the ice. That spring a deckhand heard its call sign coming down the towpath in his own voice.",
      "Three horns have grown through a patrol coat. The largest turns towards a sound. The other two try it back.",
      "It takes two good footfalls to give it a bearing. A voice or a shot will do it in one. The red eye opens wide before the horn lets go."},
     "Put solid cover between you and the horn. Leave it something to listen to.",11},
    {HorrorKind::Hart,"Relay Hart","Antler strike and alarm","PINE LODGE   /   FORESTRY BAND",
     {"The ranger strung a line of bells between the lodge and the road. By morning the whole line was moving uphill.",
      "Aerials branch off the rack. The strip hanging from its jaw carries the flood warning of November 1980, right down to the catch in the announcer's throat.",
      "It bows at the sound of running. The warning brings the local pack. Then the Hart clears half the road in one bound."},
     "Walk the tree line. When the skull dips, cut across its path.",12},
    {HorrorKind::Porter,"Lost Property Man","Sweep and crush","EXCHANGE   /   LEFT LUGGAGE",
     {"Every night after the last tram, a porter used to take the unclaimed bags off the platform. He kept the claim checks in his cap.",
      "The cap came back by itself. The bags still make their rounds. A row of eyes opens along the seam of the largest one.",
      "He often lets a traveller pass. Touch the wrong bag and the paving lifts. First the left arm comes across. Then the right. Then both fists come down."},
     "Watch the shoulders. When he leaves the ground, get clear of the landing.",13},
    {HorrorKind::Bell,"Night Bell","Twin ground shocks","TIDE CHAPEL   /   CHURCH PATH",
     {"The bell cracked at a funeral in 1980. The sexton took it down and set it on two railway sleepers. By evening the sleepers were bare.",
      "A white face hangs upside down below the bronze. The eyes stay on you while the rest of it swings.",
      "Two strokes, close together. The first shakes the boards under your boots. The second catches people getting back on their feet."},
     "Watch the boards. The shock runs along the ground until it meets a wall.",14},
    {HorrorKind::Moth,"Transformer Moth","Streetlight patrol and diving strike","DRAIN WORKS   /   SUBSTATION",
     {"A fitter opened a sealed bulb and shook a teaspoon of scales into his palm. The log shows him drawing a fresh bulb every eleven minutes.",
      "Four pink lamps hang in the wings. They tilt together when a circuit closes. The smaller light between its hands stays level.",
      "It circles one streetlight until it sees you. Then it climbs. The lamps go out as it dives, and your night glass goes with them."},
     "Run under a different streetlight. While it circles the new lamp, get out of sight.",16},
    {HorrorKind::Collector,"Toll Collector","Interception and paired blows","REED FERRY   /   FARE OFFICE",
     {"Two passengers made the last crossing on a single ticket. The clerk punched it twice. Both men arrived with a neat hole in the same sleeve.",
      "A green lantern swings below a peaked cap. The coat and the hand inside it are wet. The bandages under the cap are dry.",
      "He raises a ticket at a runner. Keep moving and he covers the distance in a few strides. The first blow opens the guard for the second."},
     "Stand still while he looks you over. Give him room when he lowers the ticket.",17},
    {HorrorKind::Negative,"The Negative","Exposure and hooked claws","BONDED STORE   /   SURVEY DETAIL",
     {"The surveyors left five shadows on a loading door. The man carrying the camera counted six on his way out.",
      "Four legs carry the ribs. Two hooked blades reach out in front. A flower of speckled petals opens around a slit of pink glass.",
      "A shutter ticks. The patch it took a reading from burns through a moment later. Get close and the hooks beneath the lens unfold."},
     "Kill the torch. Move off the mark. The glass opens widest just before the cut.",19},
    {HorrorKind::Kiln,"Kiln Ox","Blood pursuit and furnace vent","SPINDLE WORKS   /   NUMBER FOUR",
     {"The works ran out of coke on the second day. Number Four kept burning. On the third day the foreman had to move the first aid station.",
      "Three stacks work in turns. A paper tag still hangs off one of them. The skull beneath the plates has no eyes.",
      "It follows blood and heavy fire. The knuckles take the weight before a charge. On landing the ribs open to let the heat out."},
     "Bind the wound. Lead it through standing water. Watch for the open ribs.",20}
};
inline constexpr int count=int(std::size(reports));
static_assert([]{
    std::array<bool,huntKinds> seen{};
    for(const auto &entry:reports)if(entry.kind!=HorrorKind::Count)seen[int(entry.kind)]=true;
    for(bool found:seen)if(!found)return false;
    return count==huntKinds+1;
}(),"Every killable species must have a guide entry");
} // namespace dc::bestiary
