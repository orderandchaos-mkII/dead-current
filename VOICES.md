# Dead Current voices

The game uses **11 original synthetic voices** designed privately with Sound. The same cast plays the browser and native versions. The stock performances have been retired. The characters speak with rough, close delivery. Equipment, distance and the room shape what reaches the listener.

| Speakers | Voices | Wheel and contact | Field calls |
| --- | --- | ---: | ---: |
| Wire Runner | Wire | 3 | 2 |
| Lamplighter, Mire Runner, Switchback and Linekeeper | Lamp, Mire, Switch and Line | 12 | 112 |
| Flood Warden | Warden and Relief | 6 | 88 |
| Canal Constable | Registry and Stairs | 6 | 88 |
| Marsh Patrol | Boat and Watch | 6 | 88 |
| **All roles** | **11** | **33** | **378** |

The 411 performances run for just over nine minutes. Four raiders can also appear as rivals. Guards alternate voices within each uniform. Telephone encounters have a separate [44-line script](art/audio/telephone/scripts.json), a new scream and five retained non-speech clips. No raw sessions, private voice identifiers or review decisions go into the game.

## What sets a line off

* Hold **T** to speak manually. The three choices are “I heard something”, a threat and a panic reaction. At base press **R** to browse voices and **1–3** to listen. Changing a voice leaves your appearance intact. The selected mask and equipped helmet determine how the voice sounds.
* A listening NPC can call footsteps or shots only after hearing the corresponding sound. A guard who sees a Horror can identify its type. A second guard nearby gives the first warning room to finish.
* “It’s still up” follows a hit after several rounds. “It’s down” follows a confirmed killing hit. A Warden can yell “Keep firing” when a nearby ally is shooting at that creature. Loss of sight, injury, forced retreat, capture and death have separate conditions.
* Orders need an available partner. Check, flank and rear-exit assignments use the last report. A blocked route cancels the arrival call. A guard changing a magazine can request cover from a ready gun with a clear lane. Retreat orders depend on both escape paths.
* Quiet lines carry up to 7.5 m, normal calls 20 m and panic reactions 34 m. An enclosed cry carries up to 19 m. Wall loss, doorways, direction and early reflections still apply. A busy speaker drops an outdated call. An injury or grab can interrupt a sentence.
* If a nearby NPC fires while calling out, the sharp part of their direct shot softens in proportion to the audible voice. The low report and its reflections retain their level. Suppressed shots, other shooters, shots behind closed shutters and the player's own weapon keep their usual mix. AI hearing uses the original weapon report.
* A close unsuppressed shot from another actor briefly lifts nearby, clearly audible speech. The lift leaves whispers on the voice wheel, speech arriving through walls, the room echo and the weapon level alone. Holding push-to-talk in silence has no effect on gunfire.
* Proximity chat uses a continuous stream per acoustic path. Muting with **N** or in Settings clears queued words and their echo. Hosts and clients that agree to exchange packet numbers use Opus in-band recovery for a single missing 20 ms frame. The decoder can conceal a gap when the packet carries no repair data. A new listener, an unmute or a longer gap starts without repair. Older peers continue with ordinary Opus packets.
* See the [field AI notes](FIELD-AI.md) for tactical decisions and the [script sheets](art/audio/dialogue/scripts) for exact words.

## Listen

Open **Review Voices.command** at the project root on the recording workstation. Alternatively open `captures/local/audio/field/dialogue/review/index.html` directly. For another computer, transfer `captures/local/audio/field/dialogue/Dead Current - Voice Review.zip`, unzip the entire folder and open its index. The deck works offline. Only the current card’s mixes are loaded into the player.

Press **Space** to start. Swipe the portrait or text, drag with a mouse, use the buttons or press a key. A short drag snaps back. Skip leaves the take unreviewed and circles back to it. Autoplay starts the next take after a decision once playback has been enabled. Nothing votes on your behalf.

| Key | Action |
|---|---|
| ← / → | Ditch / approve |
| Space / R | Play or pause / replay |
| ↓ / Z | Skip / undo |
| F / G | Compare dry and gear / compare gear and room. On the Undertide queue, compare inside and outside. |
| N | Add a retake note, or return a decided take to the unreviewed queue |
| / | Find a quote, character, speaker, cue, take ID or note |
| E / ? | Backup and export / controls |

Open **Unreviewed → Cast sampler** for one performance from each of the eleven voices in the same order as the 22-second reel. **Pilot lines** and **New recordings** separate the 33 wheel recordings from the 378 field calls. Each short queue only contains takes still awaiting a decision.

Open **Undertide** to compare two screams per voice. Each voice has a separate cry for a grab and a terminal struggle. The captive hears the enclosed mix, while other listeners hear the same take through the shell and the room. The deck includes both perspectives.

Select a situation to hear each character perform the same beat before moving to their next variation. Select **Listen again** under the review status menu for two pronunciation or phrasing checks. Tap the yellow note on a flagged card for the reason. Both takes remain undecided.

Decisions, the last card, preferences and the most recent 180 actions for undo stay in this browser. Use **Export → Save complete backup** before moving the folder, switching browsers or clearing site data. Import restores newer notes and decisions only when the audio and caption still match. A re-recording returns to the queue. The CSV retake sheet includes your notes. Ditch never deletes a recording.

### What the mixes mean

* **Dry** plays the trimmed, levelled recording. Source sessions stay in local production storage.
* **Gear** uses the clothing or facepiece shown on the card, rendered through the same 48 kHz performance and cover processing as the native mixer.
* **Room** places the speaker 2.83 metres away at 45 degrees to the right inside Relay 09. Headphones make the direct arrival and the wall return easier to distinguish. The native mixer applies gear, distance, ear delays, head shadow, early reflections and room decay. Weather and music are off. The extra 450 milliseconds let the room settle.

The waveform is seekable. Switching mixes keeps the playhead in place during speech. Switching after a take ends starts the comparison from the beginning. The processed previews are for auditioning. They must never go through the game’s mask effect a second time.

## Shipped files

* `assets/dialogue.dcv` holds the 33 short wheel and contact clips as mono 24 kHz PCM16.
* `assets/patrol.dcv` stores the other 378 takes at 24 kHz with one byte per sample using square-root companding. The client expands only audible lines. Up to twelve decoded clips stay cached. Direct, reflected and doorway paths share one copy.
* `assets/telephone.dcl` carries the edited receiver mixes at 8 kHz. A caller over the wire and a speaker standing beside you have different filtering.
* The host sends the role, action and equipment in an event. Everyone hears the same performance from their own listening position. Run `./build/dead-current --voice-log` to trace the cue, words, speaker and world location. Use `./build/dead-current --voice-check` to check local files.

## Production

The local master folder holds mono 24 kHz PCM WAVs. The selection tool verifies the SHA-256 digest of each approved master against its line, voice and ID. It writes a new directory under `captures/local/audio/field/dialogue/selections` with the approved masters, a cue manifest, retake and pending sheets, and the source decisions. An existing selection is left alone. To stage an exported backup, give the command its path.

```sh
python3 -B tools/voice_selection.py "/path/to/Voice decisions.json"
```

A fresh checkout includes all three game banks. The original sessions and the review deck stay local. The edit list in [cuts.json](art/audio/dialogue/cuts.json) addresses mono 24 kHz PCM16 sessions by role and millisecond. The editor preserves the nonverbal telephone recordings from the shipped bank. Rebuild on the recording workstation with Python, LAME and the native dependencies.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DDC_PRIVATE_VOICES=OFF
python3 -B tools/dialogue.py --pack --listen
python3 -B tools/telephone.py --check
python3 -B tools/voice_book.py
cmake --build build --target voice-room voice-encode sound-bank dialogue-tests --parallel 4
python3 -B tools/voice_review.py --room --undertide --sampler --zip
python3 -B tools/voices.py bake --bank-only
./build/dialogue-tests assets/ --compare captures/local/audio/field/dialogue/bank/cast.dcv
node tools/site/media.cjs --voices-only
```

An optional private Opus bank can audition pending edits. DCV3 stores a specific field action for each combat line, keeping it out of the manual wheel and generic dialogue pools. Older banks cannot supply these identifiers. For an audition build set `-DDC_PRIVATE_VOICES=ON` and `-DDC_FIELD_CAST_BANK="$PWD/captures/local/audio/field/dialogue/bank/cast.dcv"`. Native and browser releases use the checked-in files. Rebuild the [browser package](SITE.md) after changing them.

The editing commands operate on the local bank. Use `--bank-only` to leave the running build alone. `remove` and `restore` change exclusions without deleting masters. Applying a complete review backup restores its decisions. Imports accept mono or stereo PCM WAV files with 16- or 24-bit samples, between a quarter second and eight seconds. Keep the original session for every change.

```sh
python3 -B tools/voices.py find warden-call-03
python3 -B tools/voices.py add mire terror /path/to/take.wav "Get it off me!" --slug grab --mouth --bank-only
python3 -B tools/voices.py remove mire-terror-grab --bank-only
python3 -B tools/voices.py restore mire-terror-grab --bank-only
python3 -B tools/voices.py apply "/path/to/Voice decisions.json" --approved-only --bank-only
python3 -B tests/voice_production.py build/voice-room
cd tools/site
npx playwright test '(^|/)review\.spec\.cjs$'
```

The review suite uses fresh browser profiles and disposable selections. It checks every audio file, the captions at 13 viewport sizes, actual touch gestures, mouse and keyboard, backup merging, the final vote and a full casting run. A recording passing these checks can still be a poor performance. The listening decision stays with the reviewer.
