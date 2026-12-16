# Dead Current voice review

The private deck contains **1,200 performances** by 11 synthetic voices, covering 28 situations in **47 minutes 44 seconds**. There are 120 lines per raider and 100 per militia voice. The 33 pilot performances are included once. Every recording starts unreviewed.

The local development build includes all 1,200 takes in a **17.78 MB** Opus bank. The game decodes voices on demand and holds up to 12 recent clips. A public checkout and the solo WebAssembly build use the 33 pilots. The trailer includes three mixed performances. Raw takes, review audio, the expanded bank and decisions stay on the recording workstation. A take being playable during development does not mean anyone has approved it.

## Listen

Open **Review Voices.command** at the project root on the recording workstation. Alternatively open `captures/local/audio/dialogue/review/index.html` directly. For another computer, transfer `captures/local/audio/dialogue/Dead Current - Voice Review.zip`, unzip the entire folder and open its index. The deck works offline. Only the current card’s mixes are loaded into the player.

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

Open **Unreviewed → Cast sampler** for one performance from each of the eleven voices in the same order as the 30-second reel. **Pilot lines** and **New recordings** separate the first 33 takes from the subsequent 1,167. Each short queue only contains takes still awaiting a decision.

Open **Undertide** to compare two screams per voice. The 22 selections are existing terror performances. The game chooses one at the grab. The captive hears the enclosed mix, while other listeners hear the same take through the shell and the room. The deck includes both perspectives.

Select a situation to hear each character perform the same beat before moving to their next variation. Select **Listen again** under the review status menu for two pronunciation or phrasing checks. Tap the yellow note on a flagged card for the reason. Both takes remain undecided.

Decisions, the last card, preferences and the most recent 180 actions for undo stay in this browser. Use **Export → Save complete backup** before moving the folder, switching browsers or clearing site data. Import restores newer notes and decisions only when the audio and caption still match. A re-recording returns to the queue. The CSV retake sheet includes your notes. Ditch never deletes a recording.

### What the mixes mean

* **Dry** plays the trimmed, levelled recording. The original generator output stays in the local takes directory.
* **Gear** uses the clothing or facepiece shown on the card, rendered through the same 48 kHz performance and cover processing as the native mixer.
* **Room** places the speaker 2.83 metres away at 45 degrees to the right inside Relay 09. Headphones make the direct arrival and the wall return easier to distinguish. The native mixer applies gear, distance, ear delays, head shadow, early reflections and room decay. Weather and music are off. The extra 450 milliseconds let the room settle.

The waveform is seekable. Switching mixes keeps the playhead in place during speech. Switching after a take ends starts the comparison from the beginning. The processed previews are for auditioning. They must never go through the game’s mask effect a second time.

## Cast

| Character | Role and voice | Cover | Listen for |
|---|---|---|---|
| Wire Runner | Black seal · Harry | Cloth | A courier recognises the sound of another bad heel. He rushes the lie. |
| Lamplighter | The last booth · Laura | Respirator | The invitation sounds genuine until the last word. The phone still has to ring. |
| Mire Runner | Two front doors · Sarah | Respirator | A careful daughter rehearses which hand holds the spoon at each house. |
| Switchback | Six empty harnesses · Lily | Cloth | A rescue lead keeps counting. Her reassurance is the most frightening thing she says. |
| Linekeeper | Four in the morning · Alice | Cloth | The tram still runs on her time. A street depends on it. |
| Flood Warden | Old hand · Adam | Pressure mask | Thirty years on the same wage sheet. Make the soft order carry. |
| Flood Warden | Relief shift · Liam | Pressure mask | He sounds like his sergeant until he has to call for him. |
| Canal Constable | Registry · George | Helmet | He checks the spelling of a dead stranger’s name. Fear wrecks his diction. |
| Canal Constable | Stairwell · Callum | Helmet | Every word is for his partner’s benefit until he runs out of breath. |
| Marsh Patrol | The boatman · Charlie | Pressure mask | He knows where the landing gives way. Wait for the stranger to step on it. |
| Marsh Patrol | Night watch · Bill | Pressure mask | A former fireman counts the crew twice and listens for the frogs. |

The [cast file](art/audio/dialogue/cast.json) holds the full brief and the three pilot cues per voice. The [recording scripts](art/audio/dialogue/scripts/) contain the new performances. The Inspector, Bulkhead Breaker, Signalman and Tally Clerk have no takes in this deck. Two voices for each would add eight roles if those uniforms enter raids.

## Coverage

| Situation | Recordings |
|---|---:|
| Off duty and searching bags | 132 |
| Noise, investigation, possible movement and false alarm | 209 |
| Contact, closing in and losing contact | 160 |
| Under pressure, wounds and exhaustion | 155 |
| A Horror nearby, four specific warnings and actual Horror attacks | 208 |
| A casualty and a last breath | 77 |
| Paired questions and answers | 110 |
| Doors, disturbed loot, first siren and green signal | 44 |
| Bluffs, pleas, taunts, truces and leaving together | 105 |
| **Total** | **1,200** |

Keep the five question and answer numbers paired. The first refers to a sound, the second to direction, the third to an injury, the fourth to a Horror, the fifth to leaving. The speaker can change without losing the thread. In a raid, a lost partner should leave silence. A nearby Horror merits a warning. Physical contact earns the scream.

## Pacing in a raid

With the expanded bank, ordinary NPC speech reserves the speaker for the clip and roughly four seconds of quiet. Most individual cues wait another 20 seconds from the start of their previous delivery. Idle chatter waits 36 seconds. Nearby speakers within 20 metres respect a gap from the end of the last line. The gap is 25 seconds for idle speech, 12 for routine observations and four for contact or danger. A matching answer can follow its question. Pain, a last breath and a terror response have their own gates. A grab can interrupt an ordinary line. The game discards a stale warning instead of playing it late.

In a one-minute post with five guards and a stationary listener, 16 trials averaged **2.0 lines per minute** when idle. A repeated sound every 5.5 seconds raised that to **4.4**. Occupancy within earshot was **10.5%** and **18.1%** respectively, with no overlap in those trials. This measure precedes room attenuation. It covers the simulated post, not several squads in combat or live microphone chat.

## Trace a take and edit the bank

Run these at the project root on the recording workstation. A full ID shows the caption, cue, source and master. A phrase lists matches. The game flag **--voice-log** records the tick, actor, ID and position of delivered lines. The [native bank](tools/voices.py) also writes a searchable CSV and JSON index under `captures/local/audio/dialogue/bank/`.

```sh
python3 -B tools/voices.py find 'Undertide grab'
python3 -B tools/voices.py find mire-terror-01
./build/dead-current --voice-log
./build/dead-current --voice-check
```

Use a mono or stereo 16 or 24-bit PCM WAV, at least a quarter second and under eight seconds. An import keeps the original WAV and assigns a stable ID. **remove** disables lines without destroying the masters. **restore** reverses the manual exclusion. Review decisions are independent. A ditched or unapproved take cannot reappear through a manual restore in approved-only mode.

```sh
python3 -B tools/voices.py add mire terror /path/to/take.wav "Ellie, run!" --slug run --mouth
python3 -B tools/voices.py find 'Ellie, run!'
python3 -B tools/voices.py remove mire-terror-run
python3 -B tools/voices.py restore mire-terror-run
python3 -B tools/voices.py apply "/path/to/Voice decisions.json" --approved-only
```

Use **Save complete backup** for the JSON input. Applying it replaces the local review snapshot, including decisions returned to pending. **bake --development** allows pending lines and still excludes ditched or disabled takes. **bake --approved-only** restricts the bank to approved takes. The chosen mode persists. A bank edit also updates the native app unless you pass **--bank-only**. Reopen the game to load the new bank. Shared play requires matching banks. Build with `-DDC_PRIVATE_VOICES=OFF` to distribute the pilots.

## Production

The local master folder holds mono 24 kHz PCM WAVs. The selection tool verifies the SHA-256 digest of each approved master against its line, voice and ID. It writes a new directory under `captures/local/audio/dialogue/selections` with the approved masters, a cue manifest, retake and pending sheets, and the source decisions. An existing selection is left alone. To stage an exported backup, give the command its path.

```sh
python3 -B tools/voice_selection.py "/path/to/Voice decisions.json"
```

A fresh source checkout contains just the pilots. The private takes and reviews are excluded from Git and Pages. With the recordings present, rebuild the complete deck with Python, CMake, the native build dependencies and LAME.

```sh
python3 -B tools/voice_book.py
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target voice-room voice-encode sound-bank --parallel 4
python3 -B tools/voice_review.py --room --undertide --sampler --zip
python3 -B tools/voices.py bake
```

The book command validates counts, captions and IDs, then prepares requests for missing takes under `build/vo/cast`. It sends nothing. The renderer caches each take independently. Use `python3 -B tools/voice_review.py --ui-only --zip` for interface changes. All capture and review outputs live outside the build tree.

```sh
python3 -B tests/voice_production.py build/voice-room
cd tools/site
npx playwright test '(^|/)review\.spec\.cjs$'
```

The review suite uses fresh browser profiles and disposable selections. It checks every audio file, the captions at 13 viewport sizes, actual touch gestures, mouse and keyboard, backup merging, the final vote and a full casting run. A recording passing these checks can still be a poor performance. The listening decision stays with the reviewer.
