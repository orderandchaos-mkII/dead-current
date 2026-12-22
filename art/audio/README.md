# Dead Current sound library

The game builds and plays the full mix locally. Live, a plug-in and an audio interface are all optional. Nothing has to be edited, bounced or installed to hear these sounds.

## Listening room

Start with [Contact](../../captures/audio/contact.wav) on headphones. The listener is inside Relay 09. Someone is walking on the other side of a closed door. At about 2.3 seconds the latch opens. Road becomes metal. A Venin crosses the threshold, a projectile passes and the creature falls. At 11.7 seconds the latch closes again. This is a scripted 14.4-second scene through the game’s stereo mixer.

| Compare | Listen for |
|---|---|
| [Before](../../captures/audio/before.wav) · [After](../../captures/audio/after.wav) | Matched sequence of contact, pulse and creature cues |
| [Storm comparison](../../captures/audio/weather-comparison.wav) · [Ultra film](../../captures/Dead-Current-Weather.mp4) | The same eight seconds of the storm, matched at −19 LUFS. The new take starts at 8.5 seconds. The film contains three lightning flashes. |
| [Switchyard gate](../../captures/audio/weather-gate.wav) | Follow the boots out into the rain and back indoors. The first thunder arrives outside at 6.6 seconds. The second hits the closed shutter at 17.4 seconds. |
| [Relay door](../../captures/audio/gates.wav) · [travel study](../../captures/gates.png) | Listen from inside as the door opens, shuts and reverses partway through its next trip. Footsteps outside reveal the changing gap. |
| [Threshold](../../captures/audio/threshold.wav) | The same steps and Rasp call through a closed door, then an opening, then a turn while the door closes |
| [Melee comparison](../../captures/audio/swings.wav) | Three miss and contact pairs followed by masonry, metal, timber, earth, water and a Horror in the relay room. |
| [Footfalls](../../captures/audio/steps.wav) | Road, metal, water, earth, timber, quiet movement, a loaded run, landing and crawl |
| [Pulse frames](../../captures/audio/pulses.wav) | Lumen, Vesper, Kite and Watch, each outside, inside and passing across the room |
| [Calls](../../captures/audio/calls.wav) | Rasp, Venin, Halo and Canker, five seconds each. Compare their distant presence, approach and warning. |
| [Impacts](../../captures/audio/impacts.wav) · [armour](../../captures/audio/plates.wav) | Surface contact, near passes, plate contact and failure |
| [Headphone check](../../captures/audio/headphones.wav) · [Hollows](../../captures/audio/hollows.wav) · [hauntings](../../captures/audio/horrors.wav) | Direction, weight, distance, the Choir and the Undertide |

## Source material

The [take index](Live/index.csv) names each sound, its sample count and three aligned source layers. Each of 80 sound designs has four variations. There are 320 reference mixes and 960 separate stems at 48 kHz, 24-bit PCM. For example, the [road footstep](Live/boots-road-walk/1/boots-road-walk-1.wav) combines [boot](Live/boots-road-walk/1/1-boot.wav), [ground](Live/boots-road-walk/1/2-ground.wav) and [fabric](Live/boots-road-walk/1/3-fabric.wav). Adding the layers at unity reproduces the dry reference within 0.00000024 in the audited export.

| Family | Dry takes | Source |
|---|---:|---|
| Five surfaces × five movements | 100 | [Footsteps](../../src/footsteps.cpp) |
| Four frame voices | 16 | [Pulses](../../src/pulses.cpp) |
| Four Hollows × presence, warning and stride | 48 | [Voices](../../src/voices.cpp) and [textures](../../src/textures.cpp) |
| Pack sway, latch, breathing, rummaging and thunder | 20 | [Textures](../../src/textures.cpp) and [weather](../../src/weather.cpp) |
| Four Hollow challenges, listening calls, releases and Rasp landing | 52 | [Creature sounds](../../src/voices.cpp) |
| Choir voices, sobs and five stages of the Undertide attack | 28 | [Hauntings](../../src/voices.cpp) |
| Three swipes and nine contact responses | 48 | [Melee textures](../../src/textures.cpp) and [event timing](../../MELEE.md) |
| Pain and fracture responses | 8 | [Grunts](../../src/voices.cpp) |

The separate [impact library](../../src/impacts_audio.cpp) provides 45 additional variations. [Impact playback](../../src/impact_mix.cpp) reads short-lived world events and moving projectiles. Those effects, rain, proximity chat, reflections and reverb are mixed at runtime. The dry files stay reusable across different rooms.

The [four motor takes](../../src/textures.cpp) use the same motion curve as the two sliding leaves. Over 31 simulation ticks, roughly 517 ms, the latch releases, the motor climbs in pitch and each tooth on the rack passes at a changing interval. On reversal the [mixer](../../src/audio.cpp) fades the previous run and starts at the correct phase. A partial stroke skips the initial latch. Doorway transmission follows the moving gap.

## Runtime and verification

A normal CMake build bakes `build/assets/soundbank.dcb`. The bank holds 500 dry takes in 24,142,684 bytes of signed PCM and metadata. The shared float samples use 48,281,344 bytes in memory. The loader checks frame counts, lengths and the checksum. A missing or broken bank regenerates locally before playback on desktop. The much larger Live folder stays out of the Mac app.

The [weather bank](../../assets/weather.dca) holds interleaved stereo PCM at 24 kHz. The [offline editor](../../tools/weather.py) prepares ten generated effects and separates six close droplets from the rainfall. The [48 kHz mixer](../../src/storm-audio.cpp) reads them in memory on desktop and in the browser. It uses the original synthesized weather if this bank is unavailable. A valid desktop override in `assets/audio/` named `thunder-1.wav` through `thunder-4.wav` takes precedence for that variation.

The [weather listening guide](../../WEATHER.md) includes the camera track, source notes and reproduction steps. The original takes and directions stay in local production storage. To rebuild the bank on the editing machine, run `python3 tools/weather.py captures/local/audio/weather/sky-01` with FFmpeg installed.

The following are developer checks. They run from the project root.

```sh
cmake --build build --target sound-bank field-audio impacts-audio-tests
./build/dc-audio --stems captures/local/audio/creature-stems
./build/field-audio captures/local/audio
./build/impacts-audio-tests captures/local/audio/impacts.wav
ctest --test-dir build -R 'audio|acoustics|wave|footsteps|pulses|voices|weather' --output-on-failure
```

Optional custom mixes use the reference filename directly in `assets/audio/`. The importer accepts mono or stereo WAV between 32 and 96 kHz and converts to mono at 48 kHz. Keep each warning exactly aligned to its telegraph. Rasp uses 21,600 samples, Venin 28,800, Halo 39,200 and Canker 34,400. The Undertide lash has 38,400. Run `./build/dc-audio --check assets/audio` on a replacement set before packaging. Invalid files leave the original sound intact.

The separate telephone bank contains 44 edited performances and six non-verbal calls. The [directions](telephone/scripts.json) index the voices. The [telephone tool](../../tools/telephone.py) verifies the packed audio with `--check`. Calls use a narrow receiver sound for the listener and a quieter spatial path for someone nearby. Raw voice sessions stay in local production storage.

[Dialogue production](../../VOICES.md) has its own private audition deck and Opus bank. Live room processing applies gear, distance and wall returns to dry recordings. Outside listeners and the person inside the Undertide hear two different mixes of the same cry.

The [Live 12 file guide](https://www.ableton.com/en/live-manual/12/managing-files-and-sets/) describes importing PCM files. The game has no dependency on Live. The [engineering notes](../../RESEARCH.md) cover the binaural approximation, room returns, listening tests and hardware limits.
