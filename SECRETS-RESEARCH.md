# Dead Current · Finding the way out

**Design note, 17 December 2026.** A new runner should be able to say “I passed that place earlier” after hearing the name of an exit. Somebody who stopped to listen should have a second idea about how to leave. The optional encounters can stay mysterious. A player who ignores them must still have two ways home.

## What players actually discovered

| Evidence | What it tells us | What we used |
|---|---|---|
| [First reports of a hidden Tarkov extract](https://www.reddit.com/r/EscapefromTarkov/comments/1hni1jw/discussion_i_found_a_hidden_extract/) | In the December 2024 discussion, players brought different parts of the answer. One described a fence gap by two wrecks. Another had a note. A reply walked someone through a different approach using a ramp, forklift and desk. These are reports from players, with the uncertainties of an early thread. | A name has to survive a spoken retelling. Look for the two projectors and read the name on the beam above them. The controls face both approaches so a runner can recognise the same exit from either side. |
| [Prima's route guide](https://primagames.com/tips/all-secret-exfil-locations-in-escape-from-tarkov) and the [Factory plan listing](https://escapefromtarkov.fandom.com/wiki/Factory_plan_map) | Finding an exit in a guide and meeting its conditions in a particular raid are separate problems. Tarkov also has physical plans as items. | The district selector shows artwork and jobs. The only paper a player can open is a local drawing they have actually been given or uncovered. A drawing doesn't confer access. |
| [Contemporary Japanese log of the 2024 Mystery event](https://ministryoftarkovinfo.com/12043) and [quest chronology](https://tarkov.help/en/article/tarkov-mystery-event) | A piece of information in published footage led people to try commands and share results. The quest guide records the sequence much more neatly than the discovery log. | Give the same physical detail to a trader, an artist and a sound designer. A player can hear a story in the safehouse and later recognise its detail in a room. Nothing here requires leaving the game to enter an answer. |
| [Community documentation of Cultist Circle recipes](https://tarkovtracker.org/resources/cultistcircle) | Players publish combinations and compare returns. A community calculator can also lag behind a changed game. | Distinguish the chance of encountering something from the reliability of an action once it is available. A signal should still mean the same thing on the next visit. |

These sources illustrate different routes to discovery. They cannot establish who first solved every secret, what proportion used guides or the current probability of a particular event.

## Make the place do the work

[Research on choosing landmarks](https://link.springer.com/article/10.1007/s10339-021-01012-x) finds broad agreement on the importance of landmarks along a route and at points of decision. This is general wayfinding evidence. Our application is to put the large shape at the turn and a small, related detail at the place where the action works.

- At a distance, use the skyline, a thing suspended in the air, or a break in a continuous fence. In fog, silhouette matters before colour.
- On approach, repeat a detail a person can sketch. The illuminated edge of the pad marks where a runner can start charging. The red ring inside it marks the danger zone.
- At arm’s length, show a physical change. The meters climb as the [portal forms](captures/routes/highcross-charging.webp). A runner who steps off the pad sees it collapse. When the [portal opens](captures/routes/highcross-leaving.webp), the runner can jump through from either side.
- Let **O** show the time and **O O** show names and closing times. Keep **M** unbound. The clock takes over for the last two minutes. The HUD supplies no route, heading to an exit or distance.

[Smith and Worch's environmental storytelling talk](https://www.gdcvault.com/play/1012647/what-happened-here-environmental) treats a room as evidence the player can interpret. [The Outer Wilds design talk](https://www.gdcvault.com/play/1027368/Independent-Games-Summit-Sparking-Curiosity) describes exploration motivated by curiosity. [The Tunic team interview](https://www.gamedeveloper.com/design/designing-content-for-no-one-an-interview-with-the-team-behind-tunic) describes the pleasure of deciphering something fragmentary. In this game that leaves room for one field drawing, one terse line and an address that only makes sense after you have seen the place.

## The receiver

Most calls should be worth hearing even if nothing else happens. A mother leaves instructions for a child. Someone rehearses a plea. A switchboard connects a room to itself. A shift supervisor expects an answer from a worker who died years ago. Let an apparently ordinary call be the one that changes the district.

The game draws without replacement from a district-aware deck. There are 44 spoken takes and six sound-only calls, with three receivers per district. **F** picks up or hangs up. The person holding the phone gets a narrow, close sound and someone nearby can overhear a quieter version. A listener arriving late hears the current part of the call. A return ring has a different cadence. Local light pulses follow the same beats as the bell where a lamp is present.

The implementation separates the call from any remote action. [The tests](tests/choir.cpp) cover contention for the handset, walking away, reconnecting, a second receiver, distant changes, elapsed audio and the possibility of a visitor. Keep the answers out of the player-facing catalogue, tooltips and dialogue.

## The silence before the Choir

[Mike Flanagan on staging a scare](https://bloody-disgusting.com/editorials/3387083/hush-director-mike-flanagan-explains-create-authentic-scares-horror-movie/) emphasises waiting and imagination. [Kiyoshi Kurosawa at the Tokyo International Film Festival](https://2024.tiff-jp.net/news/en/?p=19549) describes how much attention he gives sound design. [Takashi Shimizu's interview about Ju-On](https://new.hollywoodgothique.com/holding-a-grudge-takashi-shimizu-discusses-ju-on/) identifies the human voice behind a familiar disturbing sound. Here the sounds are original. The first little catch in the throat and the huge sustained note should feel like the same thing at two distances.

1. **Before the turn**, leave the room tone intact. A dead line and the sound of a receiver going back on the hook are sufficient. The player still chooses where to look.
2. **At recognition**, give the pale faces a moment of stillness. Once the encounter registers the turn, the first voice waits 17 simulation ticks, about 0.28 seconds. The pose changes ahead of the reach. A listener who refuses to turn cannot keep the encounter frozen forever.
3. **During pursuit**, voices start over the tail of the preceding voice. Detuned overtones, a much higher part and short sobs keep the sound unsettled. Use the position of the moving body. Its rush commits to a direction. A miss or a closed gate buys time.
4. **After the throw**, leave a genuine interval to run. Fatigue has a sound and a different silhouette. A listener should be able to make a decision with the singer out of frame.

## Evidence still needed

In a blind session, record which two landmarks a player remembers, where they first saw the possible crossing, whether they could name it before arriving, and where they stood when they expected extraction to start. Repeat the approach from the other side and in a blackout. Ask about the sound of the last call before discussing its result. A wrong but testable theory is useful. A player who noticed nothing needs better evidence.

[Landmark photographs](captures/Thresholds.webp) · [Recovered sketches](captures/Papers.webp) · [Clock](captures/Raid-Clock.webp) · [Choir study](captures/choir.webp) · [Route research](RAID-DESIGN.md)
