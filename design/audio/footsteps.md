# What does the boot actually sound like?

**Dead Current · Footstep listening study · 23 December 2026**

**Release update.** The comparisons below refer to the previous build, `6f86001`. The game now uses the twenty walking takes from the sketches, with four more movements built from their separate layers. Hear [all five surfaces and movements](../../captures/audio/steps.wav) and [a moving walker and the floor above](../../captures/audio/footsteps-spatial.wav). The [runtime notes](../../art/audio/README.md#footsteps) explain the routing and the stereo test. The original A/B/C listening room remains a local research file.

Start with **metal**. Close your eyes and count the events in one step. In the shipped walk I hear a knock, another scrape and a bright puff. On a real plate I mostly hear one blunt knock. Occasionally something else in the structure moves. That little surprise tells me more about the floor than a constant ring.

I would keep the weight of the boot, give hard surfaces a much shorter scrape, and vary what happens when the foot lifts. Wet ground deserves its own treatment. A heavy boot leaving a puddle really can make more sound than it made going in.

## Listen in order

The local study folder is `captures/local/footstep-study/`. Open `index.html` in a browser. It works offline. **A** plays our shipped walk, **B** plays real recordings and **C** plays a new design sketch. Loop all four steps or press 1–4 to stay on one. Press 0 to return to the sequence. Choose a layer on A to hear it alone. **Omit** lets you judge what removing it does to the whole step. Solos are brought up to listening level.

The 13-second `footfalls.wav` or `footfalls.mp3` gives the short version. Every group plays two shipped steps followed by two sketch steps. The five groups start at 0.0 s for metal, 2.6 s for road, 5.2 s for timber, 7.8 s for earth and 10.4 s for water. Each pair is matched to −29.4 LUFS with the same 480 ms spacing.

## What the reference games sound like

Start the source videos quietly. A loud bang follows the first Tarkov passage around 02:04. Gunfire follows the Hunt passage around 26:16. These figures come from the published gameplay mixes. The source videos contain gear, environmental sound and recording compression. The underlying game sessions, isolated samples and headset settings are unknown.

| Listen here | What reaches the ear | Impacts | Strongest frequency | Energy span | Tail level |
| --- | --- | ---: | ---: | ---: | ---: |
| [Tarkov indoors, 01:55–02:02](https://rutube.ru/video/025cb54b4e90923545b727b0c58dd170/?t=115) · еСп ! Игры, 2024 | Round, low knock. Much quieter ticks and cloth remain in the gaps. | 11 | 173 Hz | 36 ms | −22.0 dB |
| [Tarkov warehouse, 59:20–59:22](https://rutube.ru/video/59ef9bdcc094aa0079ee832b8f921cd1/?t=3560) · NEON DEMON, 2026 | A firmer, higher tap at a rapid pace. A very brief edge gives the boot definition against the wind. | 8 | 272 Hz | 37 ms | −20.2 dB |
| [Tarkov snow, 02:12–02:20](https://rutube.ru/video/025cb54b4e90923545b727b0c58dd170/?t=132) · еСп ! Игры, 2024 | A scatter of fine brittle cracks. Wind fills in the gaps, so the measured tail includes a substantial background. | 10 | 284 Hz | 208 ms | −3.5 dB |
| [Hunt outdoors, 26:11.8–26:16.1](https://rutube.ru/video/9ee995b1aed27da22961a0fd67f9df78/?t=1571) · Angel, 2026 | A low centre with a short crunch wrapped around it. Small pieces sound like they move at different times. | 10 | 109 Hz | 137 ms | −6.7 dB |

The measurements describe these four passages only. The two indoor floor finishes are hard to see. The snow is visible. The [Tarkov team has changed snow levels](https://t.me/s/escapefromtarkovEN/4680), another reason to keep the date with the example.

**The useful difference is how quickly the hard hit gets out of the way.** Using the identical 240 ms analysis window, our walking tails sit at −6.6 dB on metal, −8.7 dB on road and −8.5 dB on timber. Our running takes come in at −8.3, −9.2 and −13.0 dB respectively. In the two Tarkov indoor passages the RMS amplitude falls to about a tenth of the hit. On our metal walk almost half remains.

Changing the time and changing the tone do different jobs. [Fontana and colleagues](https://air.uniud.it/handle/11390/869820) tested listeners with the timing and frequency content of different floors recombined. Both contributed to recognition. [Turchet’s work on foot–floor interactions](https://www.lucaturchet.it/PUBLIC_DOWNLOADS/publications/journals/Footstep_sounds_synthesis.pdf) gives useful physical distinctions between a rigid support, moving grains and displaced liquid.

## Five things to hear in our bank

These are four-take medians of the first **365 ms** of each dry walk. The longer window captures a full roll and lift. Compare like windows. The gameplay figures above deliberately use shorter windows to exclude the next foot.

| Surface | Strongest frequency | 40–180 Hz | 2.5–10 kHz | Half the energy by | Energy after 120 ms | Energy span |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Metal | 119 Hz | 27.8% | 14.7% | 74 ms | 25.6% | 194 ms |
| Road | 130 Hz | 30.4% | 14.0% | 67 ms | 21.0% | 156 ms |
| Timber | 120 Hz | 59.5% | 1.5% | 35 ms | 6.0% | 121 ms |
| Earth | 126 Hz | 25.4% | 8.3% | 106 ms | 45.3% | 228 ms |
| Water | 100 Hz | 19.5% | 12.0% | 129 ms | 51.4% | 233 ms |

### Metal · Try omitting the rattle first

The two [metal](https://freesound.org/people/alec_mackay/sounds/463665/) [recordings](https://freesound.org/people/alec_mackay/sounds/463666/) by alec_mackay concentrate around 234–237 Hz. Their median spans are 72 and 98 ms. In the first set, take four has a delayed clack. The other contacts let the plate settle.

Our floor generates five pitched rings on each contact, two short rattles per walking step and another bright scrape on release. Removing just the rattles leaves the measured tail at −6.6 dB to one decimal place. Removing the lift gets it to −8.8 dB. Weight transfer still contributes. **Shorten the overlapping scrape first.** Reserve the extra clack for a loose panel or a heavy landing.

### Road · Follow the rubber, then listen for grit

In [Frigus_XIII’s road recording](https://freesound.org/people/Frigus_XIII/sounds/456428/) half the energy arrives by 15 ms. The low tap is followed by small, much quieter scuffs. The top band carries 2.1%. The full span is still 202 ms because the quiet road and clothing sounds continue. A long duration alone does not make a step sound wrong.

In our isolated **floor** layers, road and metal put 27.33% and 27.35% respectively into that top band. They also share a similar brushed finish. Use the brief flex of the rubber as the common sound. Let the road add isolated grit and the plate answer with a short pitched knock. [Nox_Sound’s tile steps](https://freesound.org/people/Nox_Sound/sounds/555868/) give a useful second hard-floor example with a more pronounced shuffle.

### Timber · The boot and the board are doubling the bass

Both the sole and the floor peak near 120 Hz in our timber mix. The result resembles a small drum. Compare [solid wood](https://freesound.org/people/alec_mackay/sounds/463638/) and [wooden planks](https://freesound.org/people/Fission9/sounds/521589/). The strongest bins sit near 202 and 236 Hz and only 12–13% of the energy sits in the bass band. One has a soft double contact, the other is a short dry tap. Keep weight in the boot. Move the board’s main knock higher and let only occasional boards flex or creak.

### Earth · Let each break happen at a different time

In the Hunt passage and our earth walk, the top band shares are close on the 240 ms window, 9.0% and 9.4%. The spans differ by 41 ms. On two of our four takes the isolated earth lift carries about twice the first strike’s energy. That makes a second crunch feel inevitable.

Switch between [grass](https://freesound.org/people/Nox_Sound/sounds/556042/) and [gravel](https://freesound.org/people/Nox_Sound/sounds/556002/) from Nox_Sound. Grass gives a soft compression with a few fibres breaking. Gravel shifts in small groups, with much less bass in this recording. Retain the initial weight and vary the number, timing and sharpness of the small breaks. Save the twig snap for a genuinely brittle patch.

### Water · A wet road and a puddle need different sounds

Our water **lift** carries 2.9–4.9 dB more energy than the first floor strike across all four takes. It often sounds like the event is happening backwards. In [slow](https://freesound.org/people/YleArkisto/sounds/334253/) and [brisk](https://freesound.org/people/YleArkisto/sounds/334254/) wet gravel from YleArkisto, a firm boot is still audible below the loose grains and water. The top band carries about 11–13%. In [omnisounddesign’s muddy puddles](https://freesound.org/people/omnisounddesign/sounds/336845/), spray dominates at about 55%. [Nox_Sound’s mud](https://freesound.org/people/Nox_Sound/sounds/548384/) has a much shorter sticky release.

Use a damp scuff on a wet road, a low slap and scattered droplets in shallow standing water, and a longer suction sound in mud. Keep the material under the water audible. The [Battlefield 4 sound study](https://www.researchgate.net/publication/286640535_The_reality_paradox_Authenticity_fidelity_and_the_real_in_Battlefield_4) describes distinct wet and dry tarmac alongside separate clothing and speed-dependent blends.

## Priorities identified in the original comparison

1. **Check the floor assignment.** In the shipped meshes, 159 distinct unblocked interior plank centres passed the ground-height check. The game selected earth at 134 and metal at 25. None selected timber. Switchyard accounted for 10, Breakwater 8 and Meridian 141. A good wood recording will never help those spots until the floor selection changes. Keep the sound choice separate from AI hearing and the water hazard, which also read the step event.
2. **Replace the shared hard-surface wash.** The sketches layer newly generated Foley with edited Dead Current stems. Their metal, road and timber tails measure −18.5, −22.4 and −21.8 dB in the same short-window test. I would keep that separation and audition a little more plate decay. The metal sketch spans 41 ms in the long window, shorter than both recorded plates. It is a deliberately dry test.
3. **Record a matched walk across the actual materials.** Use the same boots and microphone positions. Capture a close track for contact detail and a chest-height track for the player’s perspective. Repeat light steps, normal walking, running, stopping and turning. Record clothing, kit and room tone separately. [DICE’s Andreas Almström](https://speakhertz.com/8626/interview-dice-lead-sound-designer-andreas-almstrom) describes outdoor body-mounted recording. [Riot](https://playvalorant.com/en-us/news/dev/how-the-valorant-arsenal-was-built/) used the same Foley stage to keep different interactions on a surface consistent.
4. **Test a second walker in the gaps.** [Embark](https://www.reachthefinals.com/patchnotes/12-00) describes balancing surfaces and giving enemy steps priority. For a first bench check I measured the residue in 180 Hz–2.5 kHz, using a 50 ms window centred 120 ms after each hit. On metal the shipped residue was 6.7 dB below the hit and the sketch was 19.1 dB below it. A second cue 12 dB down would land 5.3 dB below the old residue and 7.1 dB above the new one. This is a level comparison. A blind in-game listening test is still needed to judge detection through rain and rooms.

## How the numbers were obtained

- **Build.** Dead Current `6f86001`. The first 100 clips in `docs/play/data/soundbank.dcb` cover five surfaces, five gaits and four takes. The study focuses on the 20 normal walking takes. Their boot, ground and clothing stems in `art/audio/Live` add back to the bank within 16-bit rounding. Replaying [the generator](../../src/footsteps.cpp) with the original random sequence, trim and shared compression separated the floor strike, roll, release and rattle. Extra scuffs and the twig stay in the full floor mix.
- **Signal.** Mono at 48 kHz. The energy span runs from the 5th to the 95th percentile of cumulative squared amplitude. Band shares use integrated squared FFT magnitude, after mean removal, divided by the total from 40 Hz to 10 kHz. The strongest frequency is the largest bin in that range. It can be a resonance or noise peak. It does not establish a musical pitch. The four frequency buttons display mean shares. Table entries are separate medians. The spectrogram uses a 1,024-sample Hann window and a log frequency scale.
- **Timing.** For gameplay, selected isolated impacts were checked against the sound and video. Each 240 ms cut starts 55 ms before the impact marker. The tail compares mean square level from +85 to +155 ms with −25 to +25 ms. Moving every marker by ±5 ms kept both indoor medians at least 20 dB down. The gameplay CSV keeps marker times. Dry bank and sketch controls use a short-term peak with silence padded before the clip where needed. Aligning to the loudest peak can pick the splash instead of the heel on water. For that reason use the isolated strike and lift for the water diagnosis.
- **Field recordings.** Four cuts per recording, 365 ms each, with edge fades and one gain per sequence. They are small listening examples. Different shoes, rooms, microphones, edits and MP3 encoding all matter. A concrete-floor take with prominent background rumble was excluded. The listener contains the full titles, attribution, source links, licences and cut points. YleArkisto and omnisounddesign excerpts use [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The other field excerpts use [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). The sketches and comparison reel contain only generated Foley and Dead Current audio. No game footage or audio from the comparison games is included.
- **Map sample.** I used centres of horizontal 3 m squares with [timber material 71](../../tools/editor/public/js/catalogue.js) in the three shipped district meshes. Each centre had to be inside a defined interior, unblocked at player radius and within 10 cm of ground elevation. I evaluated [the actual step surface](../../src/puddles.hpp) at time zero with default district state. This counts sampled points. It says nothing about the fraction of player traffic crossing them. See [ground selection](../../src/game.hpp), [step events](../../src/events.cpp) and [the simulation](../../src/game.cpp).

The local files `measurements.csv` and `gameplay-measurements.csv` preserve the individual takes. The latter contains 39 gameplay selections, 20 shipped walks and 20 sketches. When reviewing a change, keep the original recording as a reference and repeat the comparison at the same level.
