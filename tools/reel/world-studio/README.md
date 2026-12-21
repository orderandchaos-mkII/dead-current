# World Studio · Canal District

The [World Builder page](../../../docs/world-builder/index.html) shows a blank project growing into Canal District. The 44-second film and 24-second vertical edit use the same saved scene. Canal District is an editor demonstration. Switchyard, Breakwater and Meridian Ward remain the playable districts.

## What is on screen

The [recording example](../../studio-rs/examples/world-studio-reel.rs) uses World Studio’s demo director, editor panels, road and building solvers, asset pack and 3D renderer. It advances a fresh project on a fixed clock and renders offscreen. The shot list in `track.py` assigns a Studio time, lens and light setting to each frame. A separate portrait camera keeps the crossing and sign in view. The opening looks ahead to the finished street.

| Full film | Vertical | In the editor |
| --- | --- | --- |
| 00:00 | 00:00 | Raise the ground and draw the canal |
| 00:06 | 00:04.5 | Bridge the canal, connect side streets and bend a road |
| 00:12 | 00:08.2 | Fill the high street, terraces and workshop yard |
| 00:22 | 00:13.5 | Lift the workshop roof |
| 00:25 | 00:15 | Turn the shop sign toward the crossing |
| 00:30 | 00:17 | Follow the crossing and change the light |
| 00:40 | 00:21 | Link to the live Field Atlas |

`picture.cpp` composites the type and transitions over Studio frames. `canal.py` scores the edit at 120 BPM with the project’s instruments and six game ambience recordings. The sound, captions, picture and chapter times follow the same frame numbers. There is no narration. The end card uses the Atlas canonical URL from its HTML.

## Reproduce the films

From the repository root, run the following on a machine with a wgpu device. The release was rendered on macOS with Metal. Allow about 21 GB of temporary space for the native image sequences, plus space for the build and exports.

```sh
cargo test --locked --manifest-path tools/studio-rs/Cargo.toml
bash tools/reel/world-studio/render.sh
```

The build uses Rust, Node with npm’s bundled `qrcode-terminal` or a local installation, Python with NumPy, a C++17 compiler, pkg-config, Cairo, FreeType, libpng, libwebp and FFmpeg with libx264, AAC and WebP. The script accepts `PYTHON`, `FFMPEG`, `CXX` and `CARGO_TARGET_DIR`. On macOS it can use Blender’s bundled Python with NumPy.

- Add `--web` to capture the comparison views from `web.json` and update the public films, posters, English captions and link preview under `docs/world-builder/`. This only updates local files.
- Add `--qr` on macOS to decode three frames from each end card using Core Image.
- Use `--verify` to check a completed build without re-rendering. Add `--web` to include the web deliverables. The canal pixel test runs while the raw sequences are present.
- To refresh only web encodes and captions from existing intermediates, run `bash tools/reel/world-studio/web.sh`. Add `--stills` to refresh the comparison images, link preview and captions without encoding the films.

The [site instructions](../../../SITE.md) cover Pages packaging and browser tests. Check the local screening room separately after building the films.

```sh
cd tools/site
npx playwright test --config ../reel/world-studio/review.config.cjs
```

## Outputs and checks

The working directory is `build/world-studio-reel/`. The script compares the final scenes and audit reports and checks the canal before and after the bridge appears. It decodes each released movie, verifies the edit events, checks the soundtrack against both original channels and records loudness, peak and frame counts in `delivery.json`.

Open `captures/local/world-studio/index.html` to play the masters offline. The kit ZIP contains the screening room, 1080p films, 720p copies, covers, English SRT and WebVTT files, fonts, licences and post copy. The smaller share ZIP contains the 720p edits, captions and copy. Both omit the editable project and diagnostic report. Those two files stay in the local `Studio/` directory.

The public site uses separate H.264 fast-start files with 48 kHz stereo AAC. Opening the page loads the poster. Pressing play or choosing a chapter starts the video request. The three comparisons hold the camera fixed so the effect of zoning, removing the roof or changing the lighting can be inspected directly.
