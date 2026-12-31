# Dead Current sound library

The game builds and plays the full mix locally. Live, a plug-in and an audio interface are all optional. Nothing has to be edited, bounced or installed to hear these sounds.

## Listening room

Start with [Contact](../../captures/audio/contact.m4a) on headphones. The listener is inside Relay 09. Someone is walking on the other side of a closed door. At about 2.3 seconds the latch opens. Road becomes metal. A Venin crosses the threshold, a projectile passes and the creature falls. At 11.7 seconds the latch closes again. This is a scripted 14.4-second scene through the game’s stereo mixer.

| Compare | Listen for |
|---|---|
| [Before](../../captures/audio/before.m4a) · [After](../../captures/audio/after.m4a) | Matched sequence of contact, pulse and creature cues |
| [Storm comparison](../../captures/audio/weather-comparison.m4a) · [Ultra film](../../captures/Dead-Current-Weather.mp4) | The same eight seconds of the storm, matched at −19 LUFS. The new take starts at 8.5 seconds. The film contains three lightning flashes. |
| [Switchyard gate](../../captures/audio/weather-gate.m4a) | Follow the boots out into the rain and back indoors. The first thunder arrives outside at 6.6 seconds. The second hits the closed shutter at 17.4 seconds. |
| [Relay door](../../captures/audio/gates.m4a) · [travel study](../../captures/gates.webp) | Listen from inside as the door opens, shuts and reverses partway through its next trip. Footsteps outside reveal the changing gap. |
| [Threshold](../../captures/audio/threshold.m4a) | The same steps and Rasp call through a closed door, then an opening, then a turn while the door closes |
| [Melee comparison](../../captures/audio/swings.m4a) | Three miss and contact pairs followed by masonry, metal, timber, earth, water and a Horror in the relay room. |
| [Footfalls](../../captures/audio/steps.m4a) | Road, metal, water, earth, timber, quiet movement, a loaded run, landing and crawl |
| [Meridian Ward in stereo](../../captures/audio/footsteps-spatial.m4a) | A walker crosses a timber room and doubles back as you turn. At 8.2 seconds you hear four steps at the stair lobby. At 10.32 seconds the same four play on the floor above. |
| [Pulse frames](../../captures/audio/pulses.m4a) | Lumen, Vesper, Kite and Watch, each outside, inside and passing across the room |
| [Calls](../../captures/audio/calls.m4a) | Rasp, Venin, Halo and Canker, five seconds each. Compare their distant presence, approach and warning. |
| [Impacts](../../captures/audio/impacts.m4a) · [armour](../../captures/audio/plates.m4a) | Surface contact, near passes, plate contact and failure |
| [Headphone check](../../captures/audio/headphones.m4a) · [Hollows](../../captures/audio/hollows.m4a) · [hauntings](../../captures/audio/horrors.m4a) | Direction, weight, distance, the Choir and the Undertide |

## Rejected specimens

[ElevenLabs](https://elevenlabs.io) supplies the [retch](https://elevenlabs.io/sound-effects/vomit), [breath and drip](https://elevenlabs.io/sound-effects/barf) and [cough](https://elevenlabs.io/sound-effects/gagging) recordings. [The offline edit](../../tools/atmosphere/retch.py) lists the source takes. Run `python3 tools/atmosphere/retch.py <takes> --ffmpeg <binary>` to rebuild the [14 mono clips](../../assets/retch.dca). The game reads the packed clips at 48 kHz and makes no provider calls.

The host chooses one of two readings in the raider’s vocal register and sends six short cues. The first gasp starts behind the face covering. The filter fades out as the seal opens, stays off for both heaves and returns as the mask seats during the recovery breath. Voice chat follows the face covering, too. The wet impacts play from the landing points, with the same flight time as the visible stream. Only the two heaves alert AI, at base ranges of 13 and 9 metres. Run the capture tool with `--dose clip` to record the raider and a nearby listener, `--dose audio` for just their stereo mixes, or `--dose fit` to check the mask, hose, guard, bare face and unarmed grip.

## Window glass

The [window break](../../assets/window.dca) is an original dry glass take generated with Sound. It ships as 48 kHz mono PCM. The [impact mixer](../../src/impact_mix.cpp) places it at the struck pane, feeds it through the same room and doorway paths as other impacts and varies the speed slightly per strike. A round that crosses several panes can break each one. The host sends one AI hearing event for that shot's glass break. The [window test](../../tests/field-windows.cpp) checks playback, hit position, replication and repeat hits.

## Footsteps

The [listening study](../../design/audio/footsteps.md) led to twenty new walks. The editable masters are the three numbered layers in each `Live/boots-*-walk/1..4/` folder. Each layer lasts 365 ms at 48 kHz, mono, 24-bit PCM. The recordings combine newly generated Foley with the game's own boot, ground and cloth sounds. Reference games and field recordings were used for listening and measurement only.

The [build tool](../../tools/boot-masters.cjs) packs the masters for [offline rendering](../../src/footsteps.cpp). Quiet steps move the weight transfer later. Running shortens contact, crawling adds a fabric pull and landing combines two staggered boots. Every player hears the same contact and variation. A heavy pack can add a delayed buckle when a spare voice is available.

The [mixer](../../src/audio.cpp) resolves the surface at contact. It uses each room's tile grid, steel or wood stair treads, and the concrete slab under an upper floor. Outdoor paths retain their terrain and puddle sounds. The host still uses its original terrain for AI hearing and water hazards.

Use stereo headphones for the direction check. Each remote contact, doorway path and reflection stays where it sounded while you turn. The mixer updates ear level, arrival time and filtering. It checks height against roofs and floor slabs and suppresses room reflections across storeys. These are stereo cues with geometric occlusion. The mixer does not use a measured head-related transfer function (HRTF) for elevation.

## Repeated sounds

Each group of four footfalls uses every take once and alternates feet. A separate [pitch draw](../../src/pitch.hpp) keeps the same recording from always sounding high or low. Subtracting two uniform draws favours small changes. The mixer converts cents to a playback rate with `2^(cents/1200)`. One contact carries the same draw to every listener, reflected path and pack buckle. This leaves gameplay randomness, sound reach and foot placement alone.

| Sound | Maximum change either way | What stays fixed |
| --- | ---: | --- |
| Menu navigation | 19 cents | Both layers of confirmations, alerts and countdowns |
| Footsteps on every surface | 33 cents | Gait, original contact time, load effect and left/right placement |
| Kite and Morrow | 14 cents | Pressure transient and firing cadence |
| Vesper and Shrike | 10 cents | Pressure, coil, motor and firing cadence |
| Watch | 10 cents | The report except for its relay |

The [report mixer](../../src/report-audio.hpp) replaces just the short clacks in the mastered take, starting each on its original sample. The selected pistols and automatics also vary their magazine and handling sounds. A custom mono shot replaces the entire take and disables its original mechanism track.

## Source material

The [take index](Live/index.csv) names each sound, its sample count and three aligned source layers. Each of 80 sound designs has four variations. There are 320 reference mixes and 960 separate stems at 48 kHz, 24-bit PCM. For example, the [road footstep](Live/boots-road-walk/1/boots-road-walk-1.wav) combines [boot](Live/boots-road-walk/1/1-boot.wav), [ground](Live/boots-road-walk/1/2-ground.wav) and [fabric](Live/boots-road-walk/1/3-fabric.wav). Adding the layers at unity reproduces the dry reference within 0.00000024 in the audited export.

| Family | Dry takes | Source |
|---|---:|---|
| Five surfaces × five movements | 100 | [Footsteps](../../src/footsteps.cpp) |
| Four frame voices | 16 | [Pulses](../../src/pulses.cpp) |
| Four Hollows × presence, warning and stride | 48 | [Voices](../../src/voices.cpp) and [textures](../../src/textures.cpp) |
| Pack sway, latch, rummaging and thunder | 16 | [Textures](../../src/textures.cpp) and [weather](../../src/weather.cpp) |
| Sprint and recovery breaths | 4 | [Edited ElevenLabs performances](Live/breath) |
| Four Hollow challenges, listening calls, releases and Rasp landing | 52 | [Creature sounds](../../src/voices.cpp) |
| Choir voices, sobs and five stages of the Undertide attack | 28 | [Hauntings](../../src/voices.cpp) |
| Three swipes and nine contact responses | 48 | [Melee textures](../../src/textures.cpp) and [event timing](../../MELEE.md) |
| Pain and fracture responses | 8 | [Grunts](../../src/voices.cpp) |

The separate [impact library](../../src/impacts_audio.cpp) provides 45 additional variations. [Impact playback](../../src/impact_mix.cpp) reads short-lived world events and moving projectiles. Those effects, rain, proximity chat, reflections and reverb are mixed at runtime. The dry files stay reusable across different rooms.

The [four motor takes](../../src/textures.cpp) use the same motion curve as the two sliding leaves. Over 31 simulation ticks, roughly 517 ms, the latch releases, the motor climbs in pitch and each tooth on the rack passes at a changing interval. On reversal the [mixer](../../src/audio.cpp) fades the previous run and starts at the correct phase. A partial stroke skips the initial latch. Doorway transmission follows the moving gap.

### Sprint and recovery

The four [breaths](Live/breath) come from two original performances made with the [ElevenLabs sound effects API](https://elevenlabs.io/docs/api-reference/text-to-sound-effects/convert). The first two takes are short pants. Take three is steadier and take four is a longer release. Each folder contains an inhale, an exhale and the upper air from both. Keep the layers aligned and update the reference bounce after an edit. The [bank builder](../../tools/dc-audio.cpp) checks that the layers reconstruct the bounce.

Below 28 stamina, the [mixer](../../src/audio.cpp) spaces breaths using the length of the current take and the player's exertion. It allows one softer breath on recovery. A face covering filters the sound at playback. The listener's breathing stays centred and dry, leaving directional cues and room reflections to the outside world.

## Runtime and verification

A normal CMake build bakes `build/assets/soundbank.dcb`. The DCB3 bank holds 500 dry takes and 44 isolated 48 ms mechanical sounds in 24,098,528 bytes. The shared float samples use 47,787,520 bytes in memory. The mechanical sounds stay packed in 202,752 bytes of signed 16-bit PCM. The loader checks frame counts, lengths and the checksum. If the desktop bank is missing or damaged, the local fallback uses unvoiced air for breathing. Rebuilding the bank restores the performances. The Live folder stays out of the Mac app.

The [weather bank](../../assets/weather.dca) holds interleaved stereo PCM at 24 kHz. The [offline editor](../../tools/weather.py) prepares ten generated effects and separates six close droplets from the rainfall. The [48 kHz mixer](../../src/storm-audio.cpp) reads them in memory on desktop and in the browser. It uses the original synthesized weather if this bank is unavailable. A valid desktop override in `assets/audio/` named `thunder-1.wav` through `thunder-4.wav` takes precedence for that variation.

The [weather listening guide](../../WEATHER.md) includes the camera track, source notes and reproduction steps. The original takes and directions stay in local production storage. To rebuild the bank on the editing machine, run `python3 tools/weather.py captures/local/audio/weather/sky-01` with FFmpeg installed.

The following are developer checks. They run from the project root.

```sh
cmake --build build --target sound-bank field-audio impacts-audio-tests pitch-tests
./build/dc-audio --stems captures/local/audio/creature-stems
(cd build && ./field-audio ../captures/local/audio)
./build/impacts-audio-tests captures/local/audio/impacts.wav
ctest --test-dir build -R 'audio|acoustics|wave|footsteps|spatial|pulses|pitch|voices|weather' --output-on-failure
```

Optional custom mixes use the reference filename directly in `assets/audio/`. The importer accepts mono or stereo WAV between 32 and 96 kHz and converts to mono at 48 kHz. Keep each warning exactly aligned to its telegraph. Rasp uses 21,600 samples, Venin 28,800, Halo 39,200 and Canker 34,400. The Undertide lash has 38,400. Run `./build/dc-audio --check assets/audio` on a replacement set before packaging. Invalid files leave the original sound intact.

The separate telephone bank contains 44 edited calls, a scream from the new cast and five non-speech recordings. The [directions](telephone/scripts.json) index the voices. The [telephone tool](../../tools/telephone.py) verifies the packed audio with `--check`. Calls use a narrow receiver sound for the listener and a quieter spatial path for someone nearby. Raw voice sessions stay in local production storage.

[Dialogue production](../../VOICES.md) ships 33 wheel performances and 378 event-specific lines. The audition deck and optional Opus edit bank stay private. Live room processing applies gear, distance and wall returns to dry recordings. Outside listeners and the person inside the Undertide hear two different mixes of the same cry.

The [Live 12 file guide](https://www.ableton.com/en/live-manual/12/managing-files-and-sets/) describes importing PCM files. The game has no dependency on Live. The [engineering notes](../../RESEARCH.md) cover the binaural approximation, room returns, listening tests and hardware limits.
