# Dead Current sound library

The game builds and plays the full mix locally. Live, a plug-in and an audio interface are all optional. Nothing has to be edited, bounced or installed to hear these sounds.

## Listening room

Start with [Contact](../../captures/audio/contact.wav) on headphones. The listener is inside Relay 09. Someone is walking on the other side of a closed door. At about 2.3 seconds the latch opens. Road becomes metal. A Venin crosses the threshold, a projectile passes and the creature falls. At 11.7 seconds the latch closes again. This is a scripted 14.4-second scene through the game’s stereo mixer.

| Compare | Listen for |
|---|---|
| [Before](../../captures/audio/before.wav) · [After](../../captures/audio/after.wav) | Matched sequence of contact, pulse and creature cues |
| [Threshold](../../captures/audio/threshold.wav) | The same steps and Rasp call through a closed door, then an opening, then a turn while the door closes |
| [Footfalls](../../captures/audio/steps.wav) | Road, metal, water, earth, timber, quiet movement, a loaded run, landing and crawl |
| [Pulse frames](../../captures/audio/pulses.wav) | Lumen, Vesper, Kite and Watch, each outside, inside and passing across the room |
| [Calls](../../captures/audio/calls.wav) | Rasp, Venin, Halo and Canker, five seconds each. Compare their distant presence, approach and warning. |
| [Impacts](../../captures/audio/impacts.wav) · [armour](../../captures/audio/plates.wav) | Surface contact, near passes, plate contact and failure |
| [Headphone check](../../captures/audio/headphones.wav) · [Hollows](../../captures/audio/hollows.wav) · [hauntings](../../captures/audio/horrors.wav) | Direction, weight, distance, the Choir and the Undertide |

## Source material

The [take index](Live/index.csv) names each sound, its sample count and three aligned source layers. Each of 45 sound designs has four variations. There are 180 reference mixes and 540 separate stems at 48 kHz, 24-bit PCM. For example, the [road footstep](Live/boots-road-walk/1/boots-road-walk-1.wav) combines [boot](Live/boots-road-walk/1/1-boot.wav), [ground](Live/boots-road-walk/1/2-ground.wav) and [fabric](Live/boots-road-walk/1/3-fabric.wav). Adding the layers at unity reproduces the dry reference within 0.00000024 in the audited export.

| Family | Dry takes | Source |
|---|---:|---|
| Five surfaces × five movements | 100 | [Footsteps](../../src/footsteps.cpp) |
| Four frame voices | 16 | [Pulses](../../src/pulses.cpp) |
| Four Hollows × presence, warning and stride | 48 | [Voices](../../src/voices.cpp) and [textures](../../src/textures.cpp) |
| Pack sway, latch, breathing and thunder | 16 | [Textures](../../src/textures.cpp) and [weather](../../src/weather.cpp) |

The separate [impact library](../../src/impacts_audio.cpp) provides 42 additional variations. [Impact playback](../../src/impact_mix.cpp) reads short-lived world events and moving projectiles. Those effects, rain, proximity chat, reflections and reverb are mixed at runtime. The dry files stay reusable across different rooms.

## Runtime and verification

A normal CMake build bakes `build/assets/soundbank.dcb`. The bank holds 12,385,116 bytes of signed PCM and metadata. The shared float samples use 24,768,768 bytes in memory. The loader checks frame counts, lengths and the checksum. A missing or broken bank regenerates locally before playback. The much larger Live folder stays out of the Mac app.

The following are developer checks. They run from the project root.

```sh
cmake --build build --target sound-bank field-audio impacts-audio-tests
./build/dc-audio --stems captures/local/audio/creature-stems
./build/field-audio captures/local/audio
./build/impacts-audio-tests captures/local/audio/impacts.wav
ctest --test-dir build -R 'audio|acoustics|wave|footsteps|pulses|voices|weather' --output-on-failure
```

Optional custom mixes use the reference filename directly in `assets/audio/`. The importer accepts mono or stereo WAV between 32 and 96 kHz and converts to mono at 48 kHz. Keep each warning exactly aligned to its telegraph. Rasp uses 31,200 samples, Venin 40,800, Halo 57,600 and Canker 50,400. Run `./build/dc-audio --check assets/audio` on a replacement set before packaging. Invalid files leave the original sound intact.

The [Live 12 file guide](https://www.ableton.com/en/live-manual/12/managing-files-and-sets/) describes importing PCM files. The game has no dependency on Live. The [engineering notes](../../RESEARCH.md) cover the binaural approximation, room returns, listening tests and hardware limits.
