# Designing recognisable weapons for Dead Current

Can someone behind a shutter identify a rifle family, hear a change of firing mode, and still pick out a second player crossing wet concrete? That is the listening test I would build around. All of the following references are public interviews, design notes or source text. No game audio was imported.

## What the teams documented

### DOOM

**2016.** Bethesda's [interview with the team](https://bethesda.net/en-US/news/22-reasons-to-love-doom-part-2) describes the player's feeling of power as the aim of the sound design. Hite names the guns and score as two principal contributors. Senior sound designer Chad Mossholder frames the related challenge of making a new game recognisable to returning players in the [SIEGE presentation description](https://www.youtube.com/watch?v=4J4d-rjMtXw). Those accounts describe intent. They do not specify a synthesis recipe or compressor setting.

**Eternal.** Marty Stratton and Hugo Martin discuss the different jobs of the guns in [their GameSpot arsenal walkthrough](https://www.youtube.com/watch?v=J5IdHqg2rT8). A particularly useful production detail appears in [id's Update 6 notes](https://slayersclub.bethesda.net/en-US/news/doom-eternal-next-gen-update-6-release-notes). The PlayStation controller speaker had a dedicated weapon feedback control. Its examples include a Sticky Bomb recharge, a reloaded Precision Bolt and a ready Heat Blast. Each tells the player when another action becomes possible.

**The Dark Ages.** Senior sound designer Jeff Alvarez wanted [weight and distinct character without exhausting the listener](https://www.linkedin.com/posts/jeffalvarezsound_doom-the-dark-ages-sound-design-reel-activity-7333960696012972032-vVYq). In his [Revelations weapon reel notes](https://www.youtube.com/watch?v=9CtQtx-OkyQ), he describes giving each Chain Spear ability a different voice drawn from a common palette. For the 93 Shotgun, he set out to preserve its recognisable character through a complete rebuild.

### Borderlands

Joshua Davidson's [Gearbox GDC session](https://www.gdcvault.com/play/1027850/The-State-of-Game-Development) describes procedural weapon, grenade and explosion audio in Borderlands 3. The [conference report](https://www.gamedeveloper.com/marketing/creating-a-complex-sonic-ecosystem-with-modular-design-in-tiny-tina-s-wonderlands) explains the shift from a sound set per manufacturer and weapon type to sounds associated with parts. A later crossbow kept some existing elements and introduced others to convey a different launching mechanism. The team also describes [smaller recording sessions aimed at particular gaps](https://www.dolby.com/es/creator-lab/podcast-series/gearbox-software-podcast/). The number of playable combinations says little about how many distinct recordings a player can recognise.

### Unreal Tournament

**UE4 project.** A public mirror of [the weapon header](https://github.com/JimmieKJ/unrealTournament/blob/clean-master/UnrealTournament/Source/UnrealTournament/Public/UTWeapon.h) exposes a first-person shot without distance attenuation, a general firing sound, a simultaneous cue on the shooter, a firing loop and a delayed low-ammo cue with a threshold. [The firing state](https://github.com/JimmieKJ/unrealTournament/blob/clean-master/UnrealTournament/Source/UnrealTournament/Private/UTWeaponStateFiring.cpp) selects the loop by fire mode and switches it on the owner. These are supported controls in that development snapshot. Individual guns could use different subsets.

**UT3.** In [Jamey Scott's interview](https://designingsound.org/2010/11/30/jamey-scott-special-unreal-tournament-exclusive-interview/) he describes large mechanical gestures and stacked explosive weight for the guns. He specifically associates UT3's bright synthetic signatures with pickups, health recovery and movement effects. Scott separates his content work from Epic's later implementation work.

**Original UT.** The mirrored [Shock Rifle script](https://github.com/Slipyx/UT99/blob/master/Botpack/ShockRifle.uc) gives the beam and projectile separate reports. The [projectile script](https://github.com/Slipyx/UT99/blob/master/Botpack/ShockProj.uc) gives a successful combination its own detonation, while ordinary impacts vary in pitch. The effect happens where the projectile was struck.

### Halo and Destiny

In [Halo Infinite's audio team discussion](https://www.halowaypoint.com/news/inside-infinite-march-2021), Kyle Fraser explains how shorter peaks made three shots discernible in a burst. His breakdown of Mike Leaning's Skewer distinguishes the initial impact and bass, the mechanism's heavy movements, and reflections specific to the environment. Sotaro Tojima describes raising the relative prominence of fire directed at the listener among equally distant reports.

For [Destiny 2's Gjallarhorn](https://blog.playstation.com/2021/12/07/forging-the-horn-behind-the-scenes-of-gjallarhorns-return-in-destiny-2/), Noah Sitrin kept much of the original shot and blast, redesigned handling and targeting, and added a howl to teammates' empowered shots. A short cue on acquiring the benefit had been easy to miss. Juan Uribe describes [turning a metal-engraving printer's chatter into a Lorentz Driver cue](https://www.inverse.com/gaming/destiny-2-sounds-lorentz-driver-stasis), separate from charging, firing and cooling down.

## What the current build does

[The synthesiser](../../src/pulses.cpp) already gives each frame a recognisable action. [The event code](../../src/events.cpp) distinguishes the shooter and frame, and [the firing code](../../src/fire.cpp) supplies report gain to both playback and AI hearing. A nearby listener and the shooter should agree about which gun fired. The shooter has additional information about the controls in their hands.

## Proposed listening tests

| Pair | Keep identifiable | Try changing |
| --- | --- | --- |
| Lumen and Keel | Lumen's closing relay and Keel's long bolt travel | Give Dusk a shorter transformer decay and Redline a rough upper harmonic. Keep the relay timing clear. |
| Vesper and Shrike | Vesper's electrical chatter and Shrike's spring return | Trim the loud interval until a listener can count three shots. Leave a little motor noise across the burst. |
| Kite and Morrow | Kite's quick stop and Morrow's heavier rebound | Let the extended magazine change the insertion thunk. Keep the first report recognisable after a swap. |
| Breaker and Toll | The pump's two strokes and the twin barrel's hinged action | Keep one report per trigger pull. Place the buck impacts or single slug strike at the hit, with the appropriate surface. |

1. Record matched bursts in a shop and an open lane. Repeat from the shooter's view and across a doorway. Compare frame identification and the ability to hear a second set of footsteps.
2. Change one item per take. Let a magazine affect seating and release, the core affect electrical decay and the muzzle affect the report. Preserve the action's timing. Add a quiet, local ready cue only when the action really completes.
3. Compare suppressed and ordinary fire behind the same shutter. Keep a useful local mechanical sound even when the report is quiet. Avoid giving remote listeners a private low-ammo warning or using mix priority to expose an unseen enemy's aim.
4. Repeat at the fastest legal cadence with rain, dialogue and a second shooter. Listen at matched loudness, on small speakers and in mono. Check the initial hit, the gap between rounds and the last audible reflection independently.
