# Dead Current · Overdrive

Run the renderer below to create the screening room, full kit and smaller share kit in `captures/local/overdrive/`. Open `index.html` in that folder to watch the films and try any of the 32 builds in the [Armoury](../../../docs/armoury/index.html).

| Edit | Opening | Cards | Final beat |
| --- | --- | --- | --- |
| 40 s wide | Eight-second workbench, ten fits, an exploded view and a whip | Eight turns of 3.2 s | Lineup, then 4.8 s on the game and Armoury link |
| 24 s vertical | Four-second assembly | Eight turns of two seconds | Four seconds on the invitation to play |
| 15 s wide and vertical | Full Lumen on the first frame | One bar per weapon at 160 bpm | Three-second invitation |
| 4.8 s loops | Individual cards | A, B, C, D, A | Silent, continuous and cut for reuse |

Every card shows the actual 3D Armoury rig with the named A configuration, three alternatives and a return to A. The animation and workbench graphics were made for this film. The game supplies its meshes, module icons, wordmark, fonts, Meridian Ward plate, firing sounds and reloads. The instrumental uses the Crossfire synth bank with a new arrangement, effects and edit-specific cues. No character art appears.

[The Armoury solver](../../../docs/armoury/solver.js) splits the rig into the same moving sections for the viewer and the film. The sight and foregrip jaws open before the shoes lift. Reservoir and grip panels slide to opposite sides. The magazine and its detachable base separate on their own tracks. The Lumen takes Lance before Surge so its muzzle always meets the exposed barrel end. Refresh [the model packs](../../../art/icons/README.md#check-the-fit) before rebuilding this film.

The film counts 3,030,048 valid builds with factory coils. The current Armoury also offers Dusk and Redline for four frames, bringing the total to 8,885,376. The QR opens [High Beam](https://orderandchaos-mkii.github.io/dead-current/armoury/#v1.39.50.14.15.18.84.86.88.90.91.93.104.0?name=High%20Beam) in the mobile-capable Armoury. The printed URL opens the [keyboard-and-mouse solo preview](https://orderandchaos-mkii.github.io/dead-current/play/). Editing a build does not change a player's stash.

## Direction

- [Metro Exodus, weapons trailer](https://store.steampowered.com/app/412020/Metro_Exodus/) moves between a turning bench and isolated equipment. The 1m15s barrel sequence suggested keeping each attachment on a visible path to the receiver.
- [Modern Warfare, Gunsmith teaser](https://blog.activision.com/call-of-duty/2019-07/Call-of-Duty-Modern-Warfare-Gunsmith-Teaser-is-Here) shows how successive swaps read against one stable frame. The Lumen changes one socket at a time before the faster A–D cycles.
- [Borderlands 3, launch trailer](https://store.steampowered.com/app/397540/Borderlands_3/) uses slanted lettering and hard cuts between action beats. Here the game's own eclipse and hand-cut alphabet carry the names. No reference-game footage or audio is in the exports.

## Rebuild

From the repository root run `bash tools/reel/overdrive/render.sh`. Requirements are a C++17 compiler, pkg-config, Cairo with FreeType, libpng, libwebp, Node with the npm-bundled qrcode-terminal (or a local install), Python with NumPy and FFmpeg with libx264. Set `PYTHON`, `FFMPEG` or `CXX` to override discovery. Set `OVERDRIVE_JOBS` to limit the six render workers or `OVERDRIVE_SS` to override the 3× sampling per axis.

The build writes intermediates to `build/overdrive` and local release files to `captures/local/overdrive`. Open index.html after unzipping. The films and loops play offline. Only the live Armoury and demo links go online.

The renderer tests projected vertices against the print margins during held shots. Verification decodes all 6,792 frames, checks edit events and the stereo waveform against the mix, and tests loop seams. On macOS, `--qr` adds a Core Image scan of 12 compressed frames. In `tools/site`, run `npx playwright test --config ../reel/overdrive/review.config.cjs` for player, caption, layout and public build-link tests. The latter needs a network connection.

## Publish the weapon mods film

After rendering, run `python3 -B tools/reel/overdrive/web.py` at the repository root. This copies the 40-second wide and 24-second vertical share cuts to `docs/armoury`, encodes the title posters and writes the English tracks. It also refreshes the marked data in `overdrive.js` from the same edit timings, captions and A builds used by the film. Offline copies use the embedded caption text.

Open [Equipment](../../../docs/index.html#gear) or [Armoury](../../../docs/armoury/index.html) to try the player. Run `npx playwright test overdrive.spec.cjs` in `tools/site` and `python3 -B tools/site/package.py --check` at the root before publishing.
