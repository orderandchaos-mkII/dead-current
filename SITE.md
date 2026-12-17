# Dead Current on GitHub Pages

The [live campaign](https://orderandchaos-mkii.github.io/dead-current/) and [solo preview](https://orderandchaos-mkii.github.io/dead-current/play/) are published from `main` under `/docs`. The complete static site lives in [docs](docs). The public root contains a campaign page and [play](docs/play), a separate keyboard-and-mouse solo preview. Both use relative paths, including the nested game resources, so a repository project URL works without a custom domain. The .nojekyll marker is part of the published tree.

## Preview or publish

Open the project root in a shell and serve only the campaign directory.

```sh
python3 -m http.server 8000 --bind 127.0.0.1 --directory docs
```

Visit [the local preview](http://127.0.0.1:8000/). No build tools are required to serve the committed site. To open it from disk instead, run `python3 tools/site/package.py` from the project root. It writes a checked archive to `build/Dead-Current-Pages.zip` and a local-only game data file to `build/web/offline.js`. The latter allows the original `docs/play/index.html` to load in browsers that block local file fetches. Keep it outside the hosted tree. A standalone copy of the ZIP requires HTTP or HTTPS.

On GitHub select **Settings → Pages → Deploy from a branch → main → /docs** and save. See [GitHub’s publishing source guide](https://docs.github.com/en/pages/getting-started-with-github-pages/configuring-a-publishing-source-for-your-github-pages-site) and [Pages limits](https://docs.github.com/en/pages/getting-started-with-github-pages/github-pages-limits). A source push alone does not turn Pages on for a new project.

Before sharing a release, verify `python3 tools/site/privacy.py`, the package check and a real launch. Never serve the whole working directory. The package builder accepts the site files and recognised media directories, checks relative links, validates the client’s file lengths and SHA-256 hashes, and verifies the completed ZIP. The source tree contains much larger authoring files that visitors do not need.

## Rebuild the campaign

Use the release build from the [native instructions](README.md). Updating the campaign requires Node, the C++ build tools, cwebp, lame, the project illustrations and the share cut from the [film tools](tools/reel/README.md). The exporter reads the C++ game catalogue, item statistics, relay text, illustrated Horror dossiers, voice previews and field recordings. It tests both charges on every valid assembly, producing 300 configurations and 30 distinct curves. The slider reads values sampled directly from the game at ten-metre intervals. It reports loaded weight including a full charge. Sound-bank indices come from the same C++ definitions as the mixer. The title mark is generated from the film’s vector lettering. Production artwork is exported locally.

```sh
node tools/site/brand.cjs
node tools/site/media.cjs
python3 tools/wasm/build.py
python3 tools/site/package.py
```

The frames from the native film already have WebP copies. To refresh them, make the staged camera stills available under `captures/local/showreel/proofs` using the named frame numbers in the media exporter. The exporter preserves existing copies when these production inputs are absent. Edit `docs/profiles.js` for the extended dossier text and `src/relay.hpp` or `src/field-guide.hpp` for the common game text. Re-export both builds after a shared change.

## Game architecture

The regular CMake targets use SDL3, native GL, ENet and Opus. The optional browser target reads the simulation and frontend source lists from CMake. Clang compiles the game for wasm32 and [wasm-ld](https://lld.llvm.org/WebAssembly.html) links it with a small Rust allocator and compression adapter. This target needs libc++ headers, SDL3 development headers, clang++ with WebAssembly support, Rust with the wasm32-unknown-unknown target, Cargo, Python 3.10+, pkg-config, FreeType and zlib. Set `LIBCXX_HEADERS` and `WASM_LD` for nonstandard installs. A clean Cargo cache requires a network connection to obtain the locked dependencies.

The JS host translates input, saves two files in namespaced browser storage, and adapts renderer calls to WebGL 2. It loads about 60 MB after the start click. Unsupported storage leaves an in-memory session. The renderer caps its drawable at 1920 × 1080 and preserves the native aspect range with letterboxing. [ResizeObserver](https://developer.mozilla.org/en-US/docs/Web/API/ResizeObserver), viewport, fullscreen and pixel ratio changes update the drawing buffer. Mouse coordinates use the visible canvas rectangle. Enter a raid and click the view to enable [pointer lock](https://developer.mozilla.org/en-US/docs/Web/API/Pointer_Lock_API). Arrow keys give a fallback. The mixer produces 48 kHz stereo for short [Web Audio buffers](https://developer.mozilla.org/en-US/docs/Web/API/AudioBufferSourceNode).

This preview contains no voice capture, network client, matchmaking or account login. The server and native multiplayer are built and tested independently. The preview starts with Eco rendering and reuses the native sound bank. Software WebGL test results say nothing about minimum frame rate on an older Linux laptop.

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

The Node test runs real WebAssembly with recorded GL calls. The Playwright tests load the static files at a simulated repository path in a fresh Chromium context, including actual WebGL 2 shader compilation and rendering. If the local offline file exists, another test exercises that launch path. Screenshots and temporary results stay in `captures/local/site`. Test dependencies are local to `tools/site` and never ship in the site.
