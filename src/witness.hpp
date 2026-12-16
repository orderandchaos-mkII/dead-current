#pragma once
#include <iterator>

namespace dc::witness {
struct Account {
    const char *subject, *title, *source;
    const char *paragraphs[3];
    const char *warning;
    int plate;
};
inline constexpr Account reports[]={
    {"Rasp","Every third step","NIGHT CLEANER   /   SPINDLE WORKS",
     {"I've had a limp since I was seventeen. Last night something followed me home from Spindle, dragging its left foot every third step. I stopped under the railway bridge. It took two more steps and stopped too.",
      "I sat up till dawn with the hall light on. This morning I got up to make coffee. Halfway across the kitchen I realised I was walking fine.",
      "Upstairs, something was still limping."},
     "The clicking gets faster before it rushes. A shut door buys you time.",15},
    {"Venin","The other lung","LAUNDRY ATTENDANT   /   COLD BUNKER",
     {"I'm the one who washed the coats from the cold store. There were six on the rail, still dripping green at the cuffs. The last one kept puffing out at the chest.",
      "I pulled the zip down. There was a pair of lungs inside, pink and clean as anything. Each time I breathed in, they breathed out. I held my breath till the room went grey.",
      "That was two hours ago. I can still feel somebody else doing the breathing. The girl on nights has just come in to put the wash on."},
     "The hiss breaks into short spits. Venom stays in your system until you use antiserum.",15},
    {"Halo","Afterimage","SUBSTATION CREW   /   DRAIN WORKS",
     {"I saw the ring of light at the end of the service tunnel. Stared straight at it. For the rest of my shift, every time I shut my eyes I could see the tunnel burned in red on the backs of my lids.",
      "On the bus home I noticed I could read the number on the door at the far end. At supper I could see the scratches round the lock.",
      "I've taped my eyes open. My wife is sitting up with me. She says she can hear the handle turning."},
     "The crown brightens as the pitch rises. Get behind solid cover before the flash.",15},
    {"Canker","Third swallow","TENANT   /   RED SLUICE",
     {"The bath upstairs has been draining since Monday. The landlord gave me the key this afternoon. The flat was stripped right down to the boards. Four little rust marks where the feet of the bath had been.",
      "I got down on my hands and knees. There was a long wet gulp, then another. Through the gap in the boards I could see my own kitchen light shining on something pink.",
      "The third time it swallowed, the floor went soft under my hands. I left the key in the door. If you live below me, get out."},
     "Three wet swallows, then the spray. Leave the patch where it lands.",15},
    {"The Choir","Room tone","SOUND ENGINEER   /   RELAY 09",
     {"I used to cut the tapes for the midnight service. At the end of every take I'd ask for thirty seconds of quiet. Just the sound of the room, in case I had to patch a gap.",
      "The choir had six girls in it. There's a seventh on that strip of silence. I took the tape home and played it slow enough to hear the words. She's telling the others exactly when to breathe.",
      "I took the batteries out. For a while I could still hear her counting. I've been sitting here with my mouth open waiting for her to say three."},
     "The relay recording can wake it. Listen for the voices overhead.",9},
    {"The Undertide","The shallow end","FERRY DECKHAND   /   FLOOD CHANNEL",
     {"I lost my wedding ring in six inches of water. I could see it lying on a white tile. When I bent down to pick it up, my hand went in up to the wrist, then the elbow. I lay flat on the landing and put my whole arm in.",
      "A hand took mine. I knew the crooked little finger. I'd shut it in the car door when we were kids, ten years before I married him.",
      "He slipped the ring back on my finger. I've been down there every night since. Tonight he held on."},
     "Heavy steps disturb the water. Move out of the rings before they close.",10}
};
constexpr int count=int(std::size(reports));
} // namespace dc::witness
