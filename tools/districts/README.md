# Dead Current district trial

The native client, server, WASM preview and trial share Switchyard, Breakwater, Meridian Ward, [Highcross](../../design/maps/highcross/README.md) and [Blackpine Works](../../design/maps/blackpine/README.md). The [atlas](../../docs/atlas/index.html) covers the first three. Both [Highcross](../../design/maps/highcross/README.md#field-guide) and [Blackpine](../../design/maps/blackpine/README.md#field-guide) have offline field guides. The trial has its own profile and camera controls. Small fixed-coordinate scenarios remain in older regression tests. See [SITE.md](../../SITE.md) for the map and capture checks.

```sh
cmake -S . -B build/streets -DCMAKE_BUILD_TYPE=Release -DDC_DISTRICT_TRIAL=ON
cmake --build build/streets -j 8
ctest --test-dir build/streets --output-on-failure
cmake --build build/streets --target mac-app
```

On macOS open `build/streets/Dead Current Districts.app`. The last command packages the application on Mac only. From the briefing use the left and right arrows to choose a district, N for night and Enter to raid. F5 starts a free walk without opponents or a timer. Press it again to return. On keyboards with media controls hold Fn as needed.

| Walking key | Destination |
|---|---|
| F6 | Next landmark |
| F7 | Other side of the threshold |
| F8 | Next car boot |
| F9 | Next camera on the district survey |
| Shift + F6, F8 or F9 | Previous stop |
| F | Use a door, stairs or the thing under your cursor |

## Edit a district

The playable districts are compiled by [raids.cjs](raids.cjs) from the [Studio sources](../studio-rs/src/raids.rs). In Highcross, edit the [street axes](../studio-rs/src/highcross/streets.rs), [address book](../studio-rs/src/highcross/addresses.rs), [street furniture](../studio-rs/src/highcross/edges.rs) and [interiors](../studio-rs/src/highcross/fittings.rs). Blackpine uses the [site plan](../../design/maps/blackpine/works.json), [freight placements](../../design/maps/blackpine/freight.json), [tenant directory](../studio-rs/src/blackpine/tenants.rs) and [workshops](../studio-rs/src/blackpine/halls.rs). Rebuild the trial to update the game, survey, tests and overlay.

### Earlier Kestrel and Silt Marsh experiments

`plan.cjs` builds the same scene for the native bake, gameplay checks and map survey. The drawing uses east and south in metres. `mesh.cjs` converts them to native coordinates. Keep the two origins separate when exporting markers. Change parcels and building footprints in `estates.cjs`, openings and paths in `compact.cjs`, street equipment in `pads.cjs` and `verges.cjs`, and capture targets in `views.cjs`. The [Blender catalogue](../../art/streets/README.md) describes the mesh pipeline. Keep the source images and captures outside the build directory.

```sh
cmake --build build/streets --target district-survey -j 8
build/streets/district-survey build/streets/assets/ captures/local/streets/check/ --survey cars
build/streets/district-survey build/streets/assets/ captures/local/streets/check/ --survey fog
build/streets/district-survey build/streets/assets/ captures/local/streets/check/ --survey angles K03 S07
```

For the full camera roll omit the angle prefixes. These commands require an OpenGL display. Preserve the original capture sets when updating the camera roll.

## Borders

The cut goes behind the rock face, retaining wall or sealed building. Follow the silhouette around the corner and check the far side from a raised floor. At the quay a low guard gives a view across the water. Wherever someone could climb over, the next visible obstruction needs to explain where the district ends. The perimeter check samples the physical obstacles independently of the simulation limit.

The boundary pass drew on [Gareth Griffiths on making obstacles credible](https://www.gamedeveloper.com/design/defining-boundaries-creating-credible-obstacles-in-games-part-2), [Pete Ellis on reading barriers in the street](https://www.worldofleveldesign.com/categories/wold-members-tutorials/peteellis/seeing-the-world-as-level-designer.php) and [the Level Design Book on composition](https://book.leveldesignbook.com/process/blockout/massing/composition).
