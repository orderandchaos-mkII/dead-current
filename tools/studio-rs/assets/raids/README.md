# Retired district plan sources

Street alignments and parcel data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright). The adapted map databases in this folder and the exported editable plans are available under the [Open Database License 1.0](https://opendatacommons.org/licenses/odbl/1-0/).

| Base scene | Street study | Exported plan |
|---|---|---|
| [Switchyard](switchyard.json) | Stowmarket town centre, study 12 | [Switchyard](../../../../design/maps/archive/retired/plans/switchyard.json) |
| [Breakwater](breakwater-docks.json) | Lowestoft harbour, study 06 | [Breakwater](../../../../design/maps/archive/retired/plans/breakwater-docks.json) |
| [Meridian Ward](meridian-ward.json) | Bury St Edmunds, study 09 | [Meridian Ward](../../../../design/maps/archive/retired/plans/meridian-ward.json) |

These are fictional districts. The street studies informed their layouts. Street widths, buildings, businesses, exits and encounters have been adapted or invented for play. The [district recipes](../../src/raids.rs) read the base scenes and add the playable sites. The exported plans already include those additions. Applying the recipe to an export would add them twice.

These presets remain in World Builder for reuse. The live game and public atlas use Highcross and Blackpine Works.

## Editing a district

1. In World Builder, choose a district from **District Presets** in the map menu. The presets already use the narrower streets. For an older scene, **Tighten streets** in the menu beside regeneration updates street and path widths. **Save** writes a copy to `tools/editor/saves/`.
2. Open **Landmarks** in the building tools for the 13 dedicated brushes. The [24 photographed sites](../../../../captures/districts.webp) also include buildings identified by parcel or sign. Preserve their [keys and room order](../../src/raids.rs) when editing. The first seven sites in each district supply mission and patrol references. Weighbridge, Drain Works and Red Sluice have [additional atlas pins](../../../site/geography.cjs).
3. Compare the [source paintings](../../../../art/districts/after-dark/SHIFT.md) with the 3D preview. Check that the [west gantry](../../src/landmarks/freight.rs) spans both wagon and lorry lane, the [sluice gates](../../src/landmarks/quay.rs) face water and [interior machines](../../src/mesh_builder/interiors.rs) have a clear approach.
4. Keep the [return landing](../../src/footprint.rs) clear around each outdoor `extract` marker. The reserved rectangle measures 9.51 m east to west and 8.38 m north to south. Leave a 2.18 m wide approach running 6.8 m from the centre towards the middle of the map. The [projectors](../../src/practicals.rs) sit 2.755 m east and west of the centre, inside the 3.6 m activation radius. Players need space to jump through from either side.
5. Run **Check world…** from the map menu. After changing the source plans or recipes, run `cargo test` from `tools/studio-rs`, rebuild the districts and run [the native checks](../../../../WORLD-BUILD.md#repeat-the-checks). Retake both lighting passes in game after the final bake.

The three presets build offline once the locked Rust dependencies are available. They never require the original import cache. See [the atlas build instructions](../../../../SITE.md#field-atlas) and [the district study](../../studies/districts.py). The database license covers the map data. Game code, artwork and audio have separate terms.
