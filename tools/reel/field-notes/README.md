# Dead Current · Field Notes

[Browse the gallery](https://orderandchaos-mkii.github.io/dead-current/field-notes/) · [Release downloads](https://github.com/orderandchaos-mkII/dead-current/releases/tag/field-notes-2026-12-27)

The camera runs the native game at Ultra in a hidden SDL window. One video frame covers two simulation ticks and 1,600 stereo samples at 48 kHz. Frames flow directly into FFmpeg. Each take uses a temporary float audio track, so level checks can run before the final AAC encode. Player profiles, network sessions and microphone input stay out of this process.

## Rebuild

Use a C++17 release build with Highcross and Blackpine Works, tests, PNG and the native game dependencies. The gallery also needs Python 3.11 or newer, Node, the Playwright Chromium installation in `tools/site` and FFmpeg with libx264, libwebp and the loudness filters. `DC_BUILD` selects an existing build tree and `FFMPEG` overrides the encoder path. The camera requires a graphical session.

```sh
cmake -S . -B build/raids -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDC_HIGHCROSS=ON -DDC_BLACKPINE=ON -DDC_PRIVATE_VOICES=OFF
cmake --build build/raids --target field-recorder -j 5
python3 tools/reel/field-notes/shoot.py all
```

The output goes to `captures/local/Dead-Current-Media-Pack`. Open its `index.html`. Rebuilding replaces files with the same names. Leave room for temporary encodes and one archive at a time. An individual stage can resume a shoot.

| Stage | Work |
| --- | --- |
| `capture` | Build title graphics, two seeded raids, district films, raid excerpts, editor demonstration, weather wipes and channel studies. |
| `stills` | Render all 80 photographs, the twelve comparison plates and the separate portrait cover. |
| `assemble` | Record the directed takes and portrait passes, then cut two clips, three trailers and three vertical edits. |
| `finish` | Check every video, rebuild the index, artwork and thumbnails, test playback in a browser and retire only the temporary editing takes. |

The schedules refer to geography and enemy behaviour in this edition. After a gameplay change, check `build/field-notes/timelogs` for a successful extraction, revisit the shot choices and recheck the frame ranges. Retain these logs while working on the gallery.

## Capture methods

- `runner.hpp` gives a temporary character a planned starting loadout. Movement, hits, searching, reloading and extraction use gameplay inputs and commands. Each full raid is one continuous take. No player microphone or account data is recorded.
- The `.shots` files specify camera paths, light, actor marks and take lengths. `performers.hpp` and `incidents.hpp` set up the encounters. `fitted.hpp` and `wardrobe.hpp` demonstrate clothing and equipped gear using a disposable collection. The portrait gate reads a separately framed 1080 × 1920 region from a 3424 × 1926 render.
- `materials.py` wipes between matching dry and rainy camera passes. `layers.cjs` reads the three actual channels of each selected material plate. `cuts.py` uses zero-based frame numbers and exclusive out points.
- `verify.py` checks full decode, colour information, continuous AAC timestamps, duration, frame count, black intervals, loudness and true peak. The browser check opens films and pictures, moves the weather split, tests keyboard controls and seeks to chapter markers.

## Distribution

The HTML, CSS and viewer are maintained in `docs/field-notes`. The gallery exporter uses them to build an offline edition with the full PNGs, local MP4s and bundled fonts. `--site` also writes lightweight copies for Pages. Online video downloads live in the project release. Website navigation and the game download do not request them.

```sh
python3 tools/reel/field-notes/gallery.py --site
node tools/reel/field-notes/check.cjs captures/local/Dead-Current-Media-Pack/index.html --all
python3 tools/site/package.py --check
python3 tools/reel/field-notes/delivery.py press
python3 tools/reel/field-notes/delivery.py films
python3 tools/reel/field-notes/release.py build/field-notes/upload
```

The delivery commands build and verify the ZIPs under `build/field-notes`. The press kit includes the gallery, stills, posters, chapter files, brand art and notes. Unpack the film archive and place `Films` inside `Dead-Current-Press-Kit`, beside `index.html`. The local production folder already plays in place.

For a new edition, update `TAG` in `gallery.py` before building the gallery. The release script checks the archives against the current gallery and stages hard links where possible. Upload the two archives, individual MP4s and `SHA256SUMS.txt` from that new directory without editing them. Compare each uploaded digest with the local SHA-256 before discarding temporary archives. Verify the gallery with `node tools/reel/field-notes/check.cjs https://orderandchaos-mkii.github.io/dead-current/field-notes/`. Publishing is separate from capture.
