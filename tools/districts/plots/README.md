# Property plots and street edges

Highcross and Blackpine Works use their own [plot book](../../../design/maps/highcross/plots.json) and [works book](../../../design/maps/blackpine/plots.json). Each describes the land around the buildings in world metres. Buildings can share a plot. Neighbours can use a common space without having the same owner.

| District | Plots | Named groups | Shared grounds | Buildings on the atlas |
| --- | ---: | ---: | ---: | ---: |
| Highcross | 100 | 59 | 30 | 249 |
| Blackpine Works | 71 | 42 | 28 | 103 |

The six tower bases inside the three sealed compounds in Highcross use the compound address. The 346 addresses cover all 352 footprints. The Field Atlas draws the selected building’s boundary, shared ground and door paths. A dashed property line does **not** imply a physical obstacle.

## Editing a street

1. Locate the address in `buildings`. Keep the door order from the Studio export. Each path starts just outside the matching door and follows the walk to public ground. Coordinates alternate X and Z. The first value of each path indicates a principal approach.
2. Check the site’s `unit`, the other addresses in its `ids`, its group’s use and any shared court. Draw the exterior ring first, then the holes. Keep the street reservation, rails and adjacent plots clear. Follow the local street bearing and allow space for turning deliveries and for pedestrians.
3. Use `grounds.py` for the general treatment of the parcel, landings, approach, tree beds and the transition to the public way. The named groups describe a design brief. A physical change to a fence or a wall belongs in the site geometry too.
4. For the four detailed sites, edit the layout, its gate leaves and its paths together. A short retaining wall, low guardrail, mesh fence and tall solid wall provide different cover. Leave a gate open in its actual parked position or model the remains of a broken span.
5. Rebuild, run the checks below and inspect the street **in motion** at both walking and sprinting height. Include a shallow angle along each kerb and a shot across the worn stripes. Verify the selected building on the atlas. Refresh release imagery using [the site instructions](../../../SITE.md#field-atlas).

| Site | Authoring files | Check from the street |
| --- | --- | --- |
| Highcross · Wash Court | `precincts.py`, `estate.py` | The laundry yard and garden have different gates. The broken brickwork keeps its toothed ends and a walkable opening. |
| Highcross · Market Hall | `market.py` | Deliveries turn into the bay. Railings protect the waiting area. Watch the painted refuge through the turn. |
| Blackpine · Barracks Halt | `precincts.py`, `garrison.py` | The sloping kerbs meet on both banks. Check the shelter, tactile landing, pedestrian gate and torn perimeter mesh. |
| Blackpine · Green Chain | `timber.py` | The office wicket fits between two existing skewed barriers. Staff can also reach grading from the separate gate alongside the truck lane. |

## Rebuild and verify

Ordinary game builds read the two committed `surface.json.gz` files. Python geometry packages are only needed to author or audit the surfaces. Run from the repository root with the same Rust toolchain used for the game. The reference bake uses Python 3.14, NumPy 2.5.5 and Shapely 2.2.0 with GEOS 3.14.1.

```sh
python3 -m venv build/plots
build/plots/bin/pip install numpy==2.5.5 shapely==2.2.0
build/plots/bin/python -B tools/districts/plots/bake.py --check
```

To update one district, use `--district H` or `--district P` without `--check`. Omit the district to update both. The optional `--plans build/plots/plans` writes working geometry, annotation positions and swept vehicle paths for local drafting. For repeated edits, `--survey DIR` accepts a fresh Studio `--plot-base` export. A normal game export already contains the new floor and cannot be used as the base.

```sh
cmake -S . -B build/raids -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DDC_PRIVATE_VOICES=OFF
cmake --build build/raids --target property-access-tests district-trial-check dead-current district-survey -j4
ctest --test-dir build/raids -R '^(property-access|field-routes)$' --output-on-failure
build/plots/bin/python -B tools/districts/plots/check.py build/raids/districts --detail
python3 tools/wasm/build.py -j4
build/plots/bin/python -B tools/districts/plots/check.py docs/play/data --detail
```

### What must agree

* **Street geometry.** The bake replaces the old flat ground in the affected cells. `streetwork.py` clips inlays to the exported kerbs and grades the crossing. Matching corners are keyed in world space on the renderer’s 1/512 m grid. A changed foundation count or missing kerb key makes Studio reject the bake.
* **Material coordinates.** Metric UVs use the existing 16-byte vertex. The upper signed components occupy the two unused axes of the up normal. The low bytes and two middle nibbles occupy the three detail bytes. `scene.vert` decodes them before interpolation. Worn stencils must skip the solid depth pass so the asphalt shows through their gaps. The packed-mesh test checks UV edge lengths, near-coincident faces, intersecting surfaces and 1,058 kerb sections across the four sites.
* **Collision and cover.** Solid masonry and metal posts stop rays. The open panels tagged `-6` stop movement and let sound and shots through. The native access test traverses all door paths, named footways and openings in both directions at two speeds. It also probes barriers at body height.
* **Footsteps.** `tools/districts/footing.cjs` samples the finished triangles into half-metre cells and emits row spans. Painted marks preserve the surface underneath. Native and browser builds use the same table and the same interior, bridge and rail rules.
