# What just fired?

**Dead Current · gun sound research and listening plan · December 2026**
[Recording, distance and the extraction games](perspective.md) · [The science fiction shooters](fiction.md) · [Production brief](../../PROJECT-BRIEF.md) · [Weapons](../../ARMOURY.md)

The target is **weight in the hands, identity across the street and a room you can hear**. The shot inside Venn Television should knock the fluorescent hum out of your attention for a moment. Halfway down the road you should hear a sharp double knock and a pitched aftersound coming through a shutter. You might recognise the rifle. You certainly shouldn't hear a brass case tick against lino from there.

## Listen with a job in mind

These are listening directions and design judgments. The linked interviews, articles, presentations and patch notes support particular methods or intentions. We have no access to the original project sessions or proprietary sound banks. The numbers and experiments proposed below are ours. We can learn from someone else's restraint as much as from their biggest explosion.

| Listen to | What to listen for | Borrow for this project |
| --- | --- | --- |
| [Insurgency, Arma, Six Days](#military-shooters) | Exposed, loud, fragile. How quickly can I tell inside from outside, and whether that shot came my way? | A short, hard first arrival. Lose the hand noise with distance. Separate the passing round and the strike. |
| [Battlefield and Modern Warfare](#the-sound-of-many-shooters) | The immediate hit in your chest, then a landscape answering it. Does it still happen with six people firing? | Small, recognisable cores, shared environmental responses and mix priorities. |
| [ARC Raiders](perspective.md#arc-raiders--what-survives-the-journey) | Worn mechanical objects in an enormous space. Can I distinguish machinery hunting me from other players fighting it? | Separate near, intermediate and distant performances. Give enemies audible states. |
| [Marathon and Tarkov](perspective.md) | Tension as someone nearby commits to a long action. How far away does that fight sound? | Treat the audible radius as encounter design. Recheck doors, changes of storey and busy rooms every time the mix changes. |
| [Hunt](perspective.md#two-useful-comparisons) | Learning an opponent's loadout from a pattern of sound. | Keep near and far recognisable. Test whether spectacle corrupts range judgments. |
| [Unreal Tournament](fiction.md#unreal-tournament) | A very different attack on the same instrument. Can I identify it blind? | Give the shooter and bystanders separate perspectives. Keep a common accent through alternate states. |
| [DOOM](fiction.md#doom) | Physical violence, short decisive punctuation and information about when I can act again. | Leave space for the pump returning, a last round and a charge ready. |
| [Borderlands](fiction.md#borderlands) | Outrageous configurations still have family resemblance. | Preserve frame identity. Give audible parts responsibility for specific moments. |
| [Halo and Destiny](fiction.md#halo-and-destiny) | Count individual rounds in a burst. Spot an empowered shot before looking at the HUD. | Shape the duration of the peak. Give each fitted coil a recognisable sound. |
| [Deathloop](https://www.asoundeffect.com/deathloop-sound/) | Analog technology with personality. The designer describes switches, springs and a metal accent on the report. | Relay catches, Bakelite, motor spindown and cassette transport. Let the technology date the sound. |

## Military shooters

**Insurgency: Sandstorm.** The developer's account sets an unusually high bar for the information available without looking. Listen for stance, surface, construction, where a combatant is and which way they are facing. The same article also describes decisions to depart from strict realism. In Dead Current a guard pulling a magazine around the corner should create both an opportunity to push and uncertainty over who else is covering the door. [Developer column on Xbox Wire](https://news.xbox.com/en-us/2021/09/13/creating-immersion-and-intensity-in-insurgency-sandstorm/amp/)

**Arma 3.** Bohemia documents a dynamic layer of recorded reflections, distance-dependent high-frequency loss, interior attenuation and supersonic cracks. The team also records defects in that iteration. An abrupt change in response entering a building, or a convincing-sounding stereo echo hard on one side, can tell the player the wrong thing. Smooth the *acoustic* transition while preserving precise weapon timing. Check the sound from both ends of a portal and when facing away. [Shots Fired](https://dev.arma3.com/post/oprep-shots-fired) and [Audio Roadmap Update](https://dev.arma3.com/post/oprep-audio-roadmap-update)

**Six Days in Fallujah.** The team describes a game where a reload in the adjoining room, a physical object disturbed elsewhere and a change in the wind around a corner are all information. Reflection spacing conveys room size. The important test is whether the listener can act on that evidence. Compare adjacent stockrooms separated by a wall with the very same positions linked by a short open corridor. [Audio design field report](https://www.sixdays.com/news/sitrep-audio-design)

## The sound of many shooters

**Battlefield.** Stefan Strandberg explains the tension between a unique weapon and the common acoustic character of a place. DICE shared parts of the response between guns, varied them by surroundings and used a high dynamic range mix to manage the competition. This is useful for a small machine. One environmental reflection system can serve forty variants of the same rifle. If every weapon carries its own full-volume waterfall of echoes the last shot of an exchange tells you very little. [Bad Company 2 interview](https://designingsound.org/2010/03/29/battlefield-bad-company-2-exclusive-interview-with-audio-director-stefan-strandberg/) and [Battlefield 3 follow-up](https://designingsound.org/2011/04/15/an-interview-with-stefan-strandberg-audio-director-on-battlefield-3/)

**Modern Warfare (2019).** The team captured many perspectives including hip and aimed, treated a case in flight as an object and combined delay and reverb processing with contextual environmental material. The unusual lesson is how much of the apparent force comes from things *after* ignition. Compare the click of an action finishing in an exposed firing line to the same action in a tiled store. [Activision recording account](https://blog.activision.com/call-of-duty/2019-07/Modern-Warfare-Initial-Intel-Creating-an-Orchestra-of-Incredible-Audio-Effects-Weapon-Sounds-in-Call-of-Duty-Modern-Warfare) and [production interview](https://www.asoundeffect.com/call-of-duty-modern-warfare-sound/)

## A studio recipe

Start with [Mark Kilborn's DAW demonstration](https://blog.prosoundeffects.com/how-to-sound-design-first-person-shooter-gunshot-sound-effects-with-mark-kilborn?hs_amp=true). It separates body, transient, bass, mechanism and tail. [Chuck Russom's recording interview](https://gamesounddesign.com/Chuck-Russom-Interview.html) is particularly good on choosing a location by taking test material back to the studio, capturing more than one perspective and keeping enough variation. For this project use original synthesis, ordinary object performances or cleared source libraries. The reference games are listening material.

Suggested starting windows for a 48 kHz session below. These are mix experiments. Shape them to the cadence. Lasting longer than the next trigger is fine for the hiss of a room and usually terrible for a full-level peak.

| Region after contact | One job | How to make it and what to listen for |
| --- | --- | --- |
| 0–6 ms | Locate the instant | A short noise shear with a harder edge for the chamber. Align the important onset before adding anything else. Check polarity and mono. A loose double hit reads like two guns. |
| 3–55 ms | Carry the weight | A descending low-mid thump and a band of rough noise. Offset their peaks slightly. Trim the loud plateau until adjacent shots separate. |
| 8–110 ms | Physical scale | A short damped low note, kept centred. Give it an audible harmonic in the low mids for small speakers. Match levels before trusting the version with more bass. |
| 12–140 ms | Identify the machine | One pitched coil shape per family with a recorded or synthetic clack tucked into its decay. Make the mechanism move in relation to the shot. Retain a short tick even when the muzzle is muffled. |
| 20–350 ms | Identify the space | Directional first returns from hard faces and a quieter, denser decay. Avoid printing the same wall into every dry shot. Lose fine detail and width as the listener moves away. |
| Later in the cycle | Expose state | Use the actual eject, pump, slide, bolt and floor-contact instants. A short cloth rub can reveal the start of a reload. The latch announces commitment. Cancel future cues on interruption. |

### A session that works in Live or in code

1. Capture isolated actions in a quiet room. For the TV shop try a tape deck's spring-loaded eject, a stiff travel case, a relay, a small drawer on tired runners, a desk lamp, a coin dropped on a rolled sheet and cloth dragged over vinyl. Keep quiet performances. Record a few seconds of room tone from the same position. Note the performance, room and microphone perspective in the filename.
2. Cut the individual gestures. Keep the little pressure noise before the latch *inside the reload*, while the first sample of a triggered shot must be immediate. Trim DC, use short fades on exposed edits, preserve an unprocessed master and audition in context before denoising. Separate sharp release, weight, rub, stop and ring.
3. In Live use groups for the report, chassis, energy, action, case and room. Solo each for a purpose. Remove bottom end from redundant metal layers. Compare a clean bus to gently saturated parallel body. On a small speaker a crunchy second harmonic often carries more weight than another octave of sub. Keep the bass centred. Make the coil tune perceptible in the upper mids without sharing the whole vocal band.
4. Commit only what belongs together. Bake onset, weight and the fixed part of the mechanism into varied takes of a frame. Keep a delayed pump return if it is physically fixed. Leave detachable handling, floor contact, environmental reflections and changes of state under game control. Four coherent performances will go farther than independent random changes to every layer. Audition repeats at 60 simulation ticks per second, including the fastest valid combination.
5. Render once at the mixer rate. Compare mono sum, headphones and laptop speakers at matched comfortable levels. Limit peaks at the output for safety, then go back to the loud events themselves if the limiter pumps. Use a transient waveform, sliding RMS, band energy and repeated blind trials. A bigger waveform alone proves nothing about perceived danger.

### The machine in the fiction

**Lumen and Keel** share an induction sound with different physical gestures. Let a slightly rough sine descend through the noise. Give Keel the long metal answer after the initial hit. **Vesper and Shrike** should have less time at full pressure. The cadence and the pitch of the dwindling ribbon tell them apart. **Kite and Morrow** use compact spark loads. Leave space for a small latch on the first and a much heavier return on the second. **Breaker and Toll** should require no explanation once heard. The first has weight, an unmistakable pump and another opportunity to run. The second has two abrupt reports and a long, exposed hinge.

The teal standard coil is the reference on Lumen, Vesper, Keel and Shrike. Dusk removes the edge, reports more quietly and trades power and reach for reduced kick and faster recovery. Redline feels stressed and throws harder, with a longer wait for the next shot. Preserve the family in all three. Use one take to compare all three windings. The fitting click plays at the safehouse bench. A short barrel can take a little apparent weight off the sound, a suppressor can take the blast away while the bolt remains. Expend variation on cues the player can learn.

### Bring it into a moving game

- **Trigger and release.** A short one-shot per actual discharge is robust under a variable fire rate and interrupted input. A continuous motor or high-rate bed can crossfade into a release without scheduling another shot. FMOD's staff discuss parameter-driven spawning and spin-up / loop / stop alternatives in [this implementation exchange](https://qa.fmod.com/t/dynamic-firerate-for-weapon/15481). Smooth the bed, keep the real event count.
- **Delay.** Choose one origin of time. If the source sample includes the arrival time at the field microphone, trim it to the first arrival or compensate at runtime. Apply travel once. At 68.6 m a reference speed of 343 m/s gives 200 ms. A wall 17.15 m away gives a 100 ms round trip back to the source. For another listener use reflected path length *minus* direct path length for excess delay. A return can't arrive before the dry event by that route.
- **Bearing.** Put the directional attack in the world. Keep diffuse return quieter than the locator. Try a leaning listener, an open window, a shutter, a corridor corner, an upper floor and a metal wall. Track aperture direction when it is the main path. Crossfade near boundaries to prevent clicks. Changing a tail alone won't cure a source emanating from the wrong side of a wall.
- **Passing and impact.** A crack, the report of firing and a hit are separate events with separate origins. Reserve the near-miss accent for a trajectory that really passed the listener. Use the impact material. Avoid adding a universal hit confirmation over a distant unseen target.
- **Handling and ammunition.** A magazine pulls on the hand animation. A loose load lands in the chamber on its own frame. A shell that hasn't ejected cannot already have struck the ground. Let multiple casings have unequal paths. Keep falling brass local enough that an opponent hears the shot before the pocket noise.
- **Cost.** Prepare source patches outside the device callback. Apply controls at event boundaries and smooth gains in the mixer. Cap simultaneous one-shots by perceptual priority. Remove a distant duplicate tail before an incoming threat. Bake a shared environmental response or use a few taps where full convolution is too expensive. Profile a cramped six-way fight, repeated reloads, two open doors, gunfire over a call and a weather transition.
- **Network.** Carry source position, sample choice, state at ignition and identity in the event. A delayed sound must retain the gun that fired it. Reconstruct the response for each listener. Treat the server's AI hearing distance as a balance variable. A headphone compressor must never make a guard hear farther.

## A falsifiable listening test

Start with clips matched for playback level when comparing *character*, then restore game levels for *range*. Shuffle tests without filenames. Ask the listener to report side, near/mid/far, same room or next room, gun family, number of rounds, action finished or interrupted, and whether a second threat appeared. Log failures and replay from the opposing point of view. Repeat at the end of ten minutes and at low volume. Keep perceptual answers separate from CPU time and waveform checks. A small [2022 VALORANT experiment, 12 participants aged 20–25](https://www.ite.or.jp/ken/paper/20220308lAKd/eng/) reported no statistically significant performance difference from those stimuli. That is a good reason to measure identification, fatigue, preference and actual play separately. It cannot settle whether our sound improves play.

## Reading bench

The titles below are reading recommendations based on published descriptions and contents. The case studies above stand on the cited developer accounts. No book purchases or full-text access are assumed.

| Start here | What to use it for this week |
| --- | --- |
| [Alex Riviere, *Game Audio Mixing*](https://www.vitalsource.com/products/game-audio-mixing-alex-riviere-v9781000910773) | Mix priority, bus design, interactive changes, dynamics, 2D versus positional perspective. Write down what a player must hear during automatic fire. |
| [Andy Farnell, *Designing Sound*](https://mitpress.mit.edu/9780262014410/designing-sound/) | Physical models, synthesis and Pure Data. Prototype case impacts and a bad bearing, then port one resonator at a time to C++. |
| [Guy Somberg, ed., *Game Audio Programming 3*](https://books.google.com/books/about/Game_Audio_Programming_3.html?id=xLp0zQEACAAJ) and [the series](https://www.routledge.com/Game-Audio-Programming-Principles-and-Practices/Somberg/p/book/9781315368696) | Production programming patterns in real engines. Bring a profiler to the mixer and schedule device work separately from game logic. |
| [Richard Stevens and Dave Raybould, *Game Audio Implementation*](https://www.routledge.com/Game-Audio-Implementation-A-Practical-Guide-Using-the-Unreal-Engine/Stevens-Raybould/p/book/9780367535872) | Practical exercises tying sound to game state. Translate the control logic from Unreal to the native simulation. |
| [Ric Viers, *The Sound Effects Bible*](https://www.ricviers.com/sound-effects-bible) | Recording, editing, organisation and the raw performances behind a repeatable effects library. |
| [Rob Bridgett, *Leading with Sound*](https://www.routledge.com/Leading-with-Sound-Proactive-Sound-Practices-in-Video-Game-Development/Bridgett/p/book/9780367535902) | Make sound requirements part of level design and animation review while the encounter is still cheap to change. |
| [Karen Collins, *Game Sound*](https://mitpress.mit.edu/9780262537773/game-sound/) | The broader history of what games have asked sound to communicate under technical limits. Useful for deciding what the 1980s should mean here. |
