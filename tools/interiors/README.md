# Interior survey

The survey walks the native district trial at a fixed time of day. Each playable
floor has at least two views. Subdivided street buildings have a standing point
in each chamber. Cameras use player collision, cover, ray tests and opaque mesh
occlusion to frame the room's fixtures. Captures include the in-game weapon and
omit HUD overlays.

## Capture

From the repository root, use a separate trial build with desktop GL and PNG
support. Keep the trailing slashes on both arguments to `district-survey`.

```sh
cmake -S . -B build/rooms/live -DCMAKE_BUILD_TYPE=Release -DDC_DISTRICT_TRIAL=ON -DDC_PRIVATE_VOICES=OFF
cmake --build build/rooms/live --target district-survey -j 6
node tools/interiors/survey.cjs plan build/rooms/live captures/local/interiors/after
build/rooms/live/district-survey build/rooms/live/assets/ captures/local/interiors/after/ --survey interiors
node tools/interiors/survey.cjs verify build/rooms/live captures/local/interiors/after
```

For a sample, use a fresh output directory and append the same IDs to `plan`
and `verify`, for example `K01 K-031 S-033`. A single `K` or `S` selects an
entire district. The native command always uses the two TSV plans in that
directory. Verification checks the baked mesh hashes, all requested shots,
room bounds, distinct viewpoints and the size and framing of the PNGs. It
writes `index.json` with camera positions and angles in world coordinates.

The optional plot fields `look` and `streetLook` each take a native
`[x, z, aimX, aimZ, pitch]` array. Positions are in metres and pitch is in
radians. The first sets the primary indoor camera. The second adds a separate
street view, for example `K-031-front.png`. Both go through the same walk
and renderer. Street photos stay out of the interior view count.

To survey the roofline, change the output folder in all three capture commands
to `captures/local/interiors/skyline`. Append `--skyline` to both Node commands.
Run `node tools/interiors/trades.cjs captures/local/interiors/skyline` before
building the gallery to include the overview of eleven street views.

Before a remodel, run the same steps with the original assets and executable
in a separate build, using `captures/local/interiors/before` for the roll.
Append `--sealed` to both Node commands to include street views of closed
doors. Those exteriors stay separate from playable floor counts.

## Compare

The reviewer reads the verified `after` roll and optionally `before`. For
paintovers, preserve the exact input roll separately under `studies`. Filename
stems include `K01-inside` and `K01-upper`. The latter identifies a linked floor
including cellars. `art/districts/interiors/boards.json` can specify alternate
input stems with `shots`. Art panels come from the row-major grid positions
in `art/districts/interiors/index.json`. The native rolls and gallery stay in
the ignored `captures/local` directory.

Use the site's Playwright and Chromium installation for the optional contact
sheets. To set it up, run `npm ci --prefix tools/site` and then
`(cd tools/site && npx playwright install chromium)`.

```sh
node tools/interiors/trades.cjs
node tools/interiors/sheets.cjs
```

The sheets command builds and checks the gallery too. Run
`node tools/interiors/gallery.cjs` for just the browser gallery. Open
[`index.html`](../../captures/local/interiors/index.html) directly. Search by
pin, plot, role or room. Choose **Art & in-game** for the concept, original
input, paintover and final frame, or **Before & after** for the two builds.
Select an image and use the arrow keys to step through the filtered rooms.
An ID links directly to a floor, for example `index.html#K04-upper`.
