# Dead Current on GitHub Pages

The [campaign](https://orderandchaos-mkii.github.io/dead-current/), [Field Atlas](docs/atlas/index.html), [Armoury](docs/armoury/index.html), [World Builder](docs/world-builder/index.html) and [solo preview](docs/play/index.html) live under `docs/` on main. Keep the project-relative links and `.nojekyll` file when deploying.

## Preview or publish

Open the project root in a shell and serve only the campaign directory.

```sh
python3 -m http.server 8000 --bind 127.0.0.1 --directory docs
```

Visit [the local preview](http://127.0.0.1:8000/). No build tools are required to serve the committed site. To open it from disk instead, run `python3 tools/site/package.py` from the project root. It writes a checked archive to `build/Dead-Current-Pages.zip` and a local-only game data file to `build/web/offline.js`. The latter allows the original `docs/play/index.html` to load in browsers that block local file fetches. Keep it outside the hosted tree. A standalone copy of the ZIP requires HTTP or HTTPS.

On GitHub select **Settings → Pages → Deploy from a branch → main → /docs** and save. See [GitHub’s publishing source guide](https://docs.github.com/en/pages/getting-started-with-github-pages/configuring-a-publishing-source-for-your-github-pages-site) and [Pages limits](https://docs.github.com/en/pages/getting-started-with-github-pages/github-pages-limits). A source push alone does not turn Pages on for a new project.

Before sharing a release, verify `python3 tools/site/privacy.py`, the package check and a real launch. Never serve the whole working directory. The package builder accepts the site files and recognised media directories, checks relative links, validates the client’s file lengths and SHA-256 hashes, and verifies the completed ZIP. The source tree contains much larger authoring files that visitors do not need.

## Media pack

[Storm Raids](docs/storm-raids/index.html) opens on a 90-second highlights reel. The player maps each edit to its exact source time in one of four full raids. Route samples are in decimetres at 10 Hz and chapter times are in frames at 60 fps. The 1600 × 900 highlights play from Pages. The full raids and all 1080p downloads come from the [Storm Raids release](https://github.com/orderandchaos-mkII/dead-current/releases/tag/storm-raids-2026-12-28). Use #1 through #4 to link to an individual raid. The player waits for a click before requesting any footage.

[Field Notes](docs/field-notes/index.html) is the standalone media library linked from the campaign’s Media section. It contains lightweight previews and the artwork. The 24 full-resolution MP4s and two ZIPs live in the [GitHub release](https://github.com/orderandchaos-mkII/dead-current/releases/tag/field-notes-2026-12-27). Opening the gallery requests no video. The downloadable edition includes a local viewer and can play all films offline once both archives are unpacked.

See the [capture guide](tools/reel/field-notes/README.md) for native recording, chapter times, browser checks and publishing. Run `npx playwright test field-notes.spec.cjs` from `tools/site` to check the homepage link, local previews, gallery controls and download destinations.

## Navigation and films

[Weather films](https://orderandchaos-mkii.github.io/dead-current/#weather-films) pairs Air in Motion with Field Weather. Both use 1600 × 900 at 60 fps and stereo game audio. The campaign loads each MP4 on activation. After a new [native capture](tools/atmosphere/README.md), check the edit against the English captions and posters before updating the two films in `docs/media/`. The private comparison footage stays outside the Pages package.

Use [the navigation source](tools/site/navigation.cjs) for shared labels and destinations. Run these commands after changing them. The pages contain real links before any scripts run. Packaging also checks that all five copies match.

```sh
node tools/site/navigation.cjs
node tools/site/review-board.cjs
python3 tools/site/package.py --check
```

All five pages use the same primary row. It keeps The game, Field Atlas, Armoury, World Builder and Play demo in the same positions. Compact screens group the first four links under Menu. Keep each page’s own sections, tabs and controls in its second row. The campaign and World Builder highlight the section in view. The main Atlas and Armoury links resume the last view or build in the current tab when session storage is available. Explicit district, marker and build links take precedence.

During a solo session, site links open in a separate tab to preserve the raid. Play demo returns focus to the game. Fullscreen leaves only the game toolbar visible. Run `npx playwright test navigation.spec.cjs` from `tools/site` to compare the positions and hit areas of the main links across every page.

The [Overdrive build guide](tools/reel/overdrive/README.md) covers the weapon mods film in Equipment, Media and the Armoury. The player requests video only on activation. It follows the edit through eight named 3D builds. Opening a build from inside the Armoury starts a new tab so work on the bench stays intact. Run `npx playwright test overdrive.spec.cjs` from `tools/site` for playback, layout, captions, audio and build-link checks.

In [Media](docs/index.html#live-fire), open **Live Fire** for the widescreen and vertical edits or **Blackout** for torchlight encounters with game audio only. Both films offer nine short night clips. In the Armoury, **Night clip** opens footage for the selected weapon and leaves the build intact. The clips show preset builds. Run `python3 tools/site/live-fire.py` with FFmpeg and the local exports in `captures/local/weapon-promo/Night-Shift/` to rebuild the web videos, posters and English captions under `docs/armoury/live-fire/`.

The [World Studio build guide](tools/reel/world-studio/README.md) covers the film, short cut and matched comparison images. Both films use native playback controls and English captions. To check chapter seeking, use a server with byte-range support such as Pages, open the page from disk or run the browser tests. Some versions of Python’s simple HTTP server only serve whole files.

## Rebuild the campaign

Use the release build from the [native instructions](README.md). Updating the campaign requires Node, the C++ build tools, cwebp, lame, the project illustrations and the share cut from the [film tools](tools/reel/README.md). The exporter reads the C++ game catalogue, item statistics, relay text, illustrated Horror dossiers, voice previews and field recordings. It tests both charges on every valid assembly, producing 300 configurations and 30 distinct curves. The slider reads values sampled directly from the game at ten-metre intervals. It reports loaded weight including a full charge. Sound-bank indices come from the same C++ definitions as the mixer. The title mark is generated from the film’s vector lettering. Production artwork is exported locally.

```sh
node tools/site/brand.cjs
node tools/site/media.cjs
python3 tools/wasm/build.py
python3 tools/site/package.py
```

The web gallery and [documentation stills](captures/README.md) share native Ultra captures. The commands below use `build/raids` and `captures/local/streets` by default. To store a capture run elsewhere, set `DC_STILLS_ROOT`, set `DC_ATLAS_ACTORS` to its `moving` subdirectory and pass the corresponding dusk and night directories to `photographs.cjs`. Use the [field atlas build](#field-atlas) to refresh both. The media exporter validates the gallery so a later film edit cannot silently replace a gameplay still. Edit `docs/profiles.js` for the extended dossier text and `src/relay.hpp` or `src/field-guide.hpp` for the common game text. Re-export both builds after a shared change.

## Topology viewer

Open the [local comparison gallery](http://127.0.0.1:8000/atlas/index.html#topology) with the preview server running, or open [the atlas](docs/atlas/index.html) from disk and choose **Topology**. This view works directly from the files in `docs/`. A browser with `DecompressionStream` support reads the compressed meshes on demand. The gallery loads the index first and requests groups of 16 meshes as they approach the screen.

Press **/** to search. With a comparison focused, use the arrow keys to rotate and **Enter** to enlarge it. In the enlarged view, use **+** and **−** to zoom, drag to pan when zoomed in, and press **R** to reset. **[** and **]** step through the current results. **Escape** returns to the library.

The [exporter](tools/site/topology.py) reads all eight [Blender projects](MODELS.md), checks each mesh against `art/models/topology.csv` and extracts two sets of visible edges per triangle. The fitted characters use frame 308. The five textured sources use the in-game paint bank. Run the following from the project root to refresh the comparison files after a model rebuild. Append `-- --check` to the Blender command for a read-only check.

```sh
"${BLENDER:-blender}" -b --factory-startup --disable-autoexec --python-exit-code 1 -P tools/site/topology.py
node tools/site/review-board.cjs --check
node tools/site/check-atlas.cjs
(cd tools/site && npx playwright test topology.spec.cjs)
```

The browser check compares counts with the CSV, tests every silhouette across the three columns and writes contact sheets under `captures/local/site/`. Rebuild the local review page with `node tools/site/review-board.cjs` after changing the [atlas navigation](docs/atlas/index.html).

## Field atlas

The [Highcross](docs/atlas/index.html#map?district=H) and [Blackpine Works](docs/atlas/index.html#map?district=P) plates share the native game’s orientation and world bounds. Choose **Compare** to crossfade or split a plan and aerial. Both districts offer a direct link to start the browser game. An old district bookmark opens Highcross with default layers.

Highcross has 105 enterable buildings and 144 closed buildings. Blackpine Works has 84 enterable buildings, 15 production halls and four closed buildings. The [floor guide](INTERIORS.md) shows how the buildings are fitted. The doors, floors and access legend are distinct from the street and interior photo filters.

Select a building to see its plot in gold, any shared court in green and paths to its doors in turquoise. A dashed plot line marks a property boundary. Search by plot or shared-space name, then select its row on the card to fit the boundary in view. The solid lines at Wash Court, Market Hall, Barracks Halt and Green Chain follow the physical walls and fences. See the [ground authoring notes](tools/districts/plots/README.md) before changing these sites or their approaches.

The surveys cover 1,687 loot locations and 68 staircases. Select the floor count on a multistorey building to open its furnished plans. Pick a floor, then a search point. The return link reopens that floor with the search highlighted. Try the divided stairs at [Public Records](docs/atlas/index.html#map?district=H&pin=HS025) and [Works Canteen](docs/atlas/index.html#map?district=P&pin=PS012).

The [homepage](docs/index.html#world) and atlas share 30 jobs exported by `district-watch`. Each job has a dusk and blackout photograph. Four upstairs jobs link to their stairs. Combat jobs show a 110 m radius. Each item listing links back to the job that gates it, where applicable.

Players and rival raiders share 24 starts per district. Select a start, choose **Compare routes** and copy the link to keep both approaches visible. The paths come from the collision-tested native journeys. The atlas records the first successful arrival of each guard separately from its two-second movement samples. Its 96 raids per district also cover nests, haunts and rivals. A Hollow that emerges from a particle fall has no nest, so its path stays out of the nest counts.

Each active district has a native camera manifest in its design folder. The [local review](design/maps/field.html) uses the current public photographs. Keep the [retired geography](design/maps/archive/retired/README.md) outside the site for asset reference.

Rebuild the playable packs and the web client together. Use Cargo on the PATH with Node, libpng, libwebp, FFmpeg, pkg-config, a GL display and the site's Playwright dependencies. The default native output is `build/raids`. Set `DC_ATLAS_BUILD` if checking a different native build.

```sh
cmake -S . -B build/raids -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDC_PRIVATE_VOICES=OFF
cmake --build build/raids --target dead-current district-watch district-survey material-survey world-cover-tests -j 4
node tools/site/plates.cjs
node tools/site/watch.cjs
node tools/site/screen-capture.cjs --capture dusk night moving fixtures starts materials raid cast visitors melee falls encounters bags stow supply credits clock health recordings
node tools/site/photographs.cjs captures/local/streets/dusk captures/local/streets/night
node tools/site/photographs.cjs --briefings captures/local/streets/dusk captures/local/streets/night
node tools/site/occupied.cjs
c++ -std=c++17 -O2 tools/folio.cpp $(pkg-config --cflags --libs libpng) -lz -o build/folio
build/folio
cmake --build build/raids --target district-survey dead-current -j 4
node tools/site/screen-capture.cjs --capture menus maps field
node tools/site/stills.cjs --publish
python3 tools/wasm/build.py
node tools/site/atlas.cjs
node tools/site/atlas-card.cjs
node tools/site/review-board.cjs
node tools/site/plates.cjs --check --native
node tools/site/occupied.cjs --check
node tools/site/atlas.cjs --check
node tools/site/check-atlas.cjs --native
node tools/site/stills.cjs --check
node tools/site/review-board.cjs --check
python3 tools/site/package.py
```

For a [trader or contract update](design/progression/CONTRACTS.md) with unchanged geography, rebuild the native game, watch and survey targets above. Refresh just the contract screens and markers. Include the dusk and night rolls when a destination changes.

```sh
node tools/site/screen-capture.cjs --capture menus maps supply jobs-dusk jobs-night
node tools/site/stills.cjs --jobs
node tools/site/photographs.cjs --jobs captures/local/streets/jobs-dusk captures/local/streets/jobs-night
DC_BUILD_DIR=build/raids node tools/site/media.cjs --gear
node tools/site/atlas.cjs
node tools/site/check-atlas.cjs --native
python3 tools/wasm/build.py
python3 tools/site/package.py
```

The patrol export keeps the two camera tables in `design/maps/archive` so the check can run after the capture folders have been cleared.

Inspect the dusk and blackout versions of all 314 static views, then check the 212 moving subjects. Verify the full deploy, search, charge and extraction sequence in both districts. The current trailer comes from the verified Field Notes master. Run `node tools/site/trailer.cjs` with FFmpeg available after an edit and update `docs/media/trailer.vtt`.

## Game architecture

The in-game **M** view and the Field Atlas share the [overhead renderer](tools/districts/overhead.hpp). The `district-maps` target projects both packed districts and checks their roofs against the building plans. It writes one indexed sheet per district to the build's `districts/` folder. The game uploads a sheet when first opened and reuses the texture until the district changes. Contract, exit and player markers come from the running game. Rebuild the game and the browser package after changing a district. The `maps` capture group includes planning, active raids, zoom and the two-minute warning.

The regular CMake targets use SDL3, native GL, ENet and Opus. The optional browser target reads the simulation and frontend source lists from CMake. Clang compiles the game for wasm32 and [wasm-ld](https://lld.llvm.org/WebAssembly.html) links it with a small Rust allocator and compression adapter. This target needs libc++ headers, SDL3 development headers, clang++ with WebAssembly support, Rust with the wasm32-unknown-unknown target, Cargo, Python 3.10+, pkg-config, FreeType and zlib. Set `LIBCXX_HEADERS` and `WASM_LD` for nonstandard installs. A clean Cargo cache requires a network connection to obtain the locked dependencies.

The JS host translates input, saves two files in namespaced browser storage, and adapts renderer calls to WebGL 2. It loads about 230 MB after the start click, including both districts and the same three voice banks as the native game. The briefing links support `?map=highcross` and `?map=blackpine`. The player still chooses when to start the download and when to deploy. The public Field Atlas documents both districts. The [Highcross](design/maps/highcross/README.md#field-guide) and [Blackpine](design/maps/blackpine/README.md#field-guide) surveys are standalone local guides. Unsupported storage leaves an in-memory session. The renderer caps its drawable at 1920 × 1080 and preserves the native aspect range with letterboxing. [ResizeObserver](https://developer.mozilla.org/en-US/docs/Web/API/ResizeObserver), viewport, fullscreen and pixel ratio changes update the drawing buffer. Mouse coordinates use the visible canvas rectangle. Enter a raid and click the view to enable [pointer lock](https://developer.mozilla.org/en-US/docs/Web/API/Pointer_Lock_API). Arrow keys give a fallback. The mixer produces 48 kHz stereo for short [Web Audio buffers](https://developer.mozilla.org/en-US/docs/Web/API/AudioBufferSourceNode).

This preview contains no voice capture, network client, matchmaking or account login. The server and native multiplayer are built and tested independently. Fresh browser profiles start on Medium (up to 1600 pixels wide). Native desktop profiles start on Low. The old High and Ultra choices retain their 1600 and 1920 width limits as Medium and High. Press **O** at base for the [six render presets](README.md#rendering). High, Ultra and Cinematic share one on-demand upload of the two floor textures and request 4×, 8× and 16× anisotropic filtering where supported. Switching to Medium or lower frees the floor storage. The canvas stays within 1920 × 1080. Ultra and Cinematic render above the canvas size and filter down by default. Switching off **Supersampling** caps the scene at the canvas size and preserves the selected lighting and detail. The choice persists across both presets and browser sessions. The web download includes the compressed texture pack and the native sound bank. Software WebGL test results say nothing about minimum frame rate on an older Linux laptop.

## Verification

```sh
python3 tools/site/privacy.py
python3 tools/site/package.py --check
node tests/wasm.cjs
cd tools/site
npm ci
npx playwright install chromium
npx playwright test
```

The Node test runs real WebAssembly with recorded GL calls. The Playwright tests load the static files at a simulated repository path in a fresh Chromium context, including actual WebGL 2 shader compilation and rendering. On macOS, tests use Chromium’s GPU path by default. Set `DC_SWIFTSHADER=1` to exercise the software renderer on a Mac. Other platforms use SwiftShader by default. If the local offline file exists, another test exercises that launch path. Screenshots and temporary results stay in `captures/local/site`. Test dependencies are local to `tools/site` and never ship in the site.
