# District plan sources

Street alignments and parcel data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright). The adapted map databases in this folder and the exported editable plans are available under the [Open Database License 1.0](https://opendatacommons.org/licenses/odbl/1-0/).

| Base scene | Street study | Exported plan |
|---|---|---|
| [Switchyard](switchyard.json) | Stowmarket town centre, study 12 | [Switchyard](../../../../docs/atlas/plans/switchyard.json) |
| [Breakwater](breakwater-docks.json) | Lowestoft harbour, study 06 | [Breakwater](../../../../docs/atlas/plans/breakwater-docks.json) |
| [Meridian Ward](meridian-ward.json) | Bury St Edmunds, study 09 | [Meridian Ward](../../../../docs/atlas/plans/meridian-ward.json) |

These are fictional districts. The street studies informed their layouts. Street widths, buildings, businesses, exits and encounters have been adapted or invented for play. The [district recipes](../../src/raids.rs) read the base scenes, add the playable sites, then fit the props. The finished JSON files include those additions. Open a finished plan directly in Studio to avoid applying the recipe twice.

The three presets build offline once the locked Rust dependencies are available. They never require the original import cache. See [the atlas build instructions](../../../../SITE.md#field-atlas) and [the district study](../../studies/districts.py). The database license covers the map data. Game code, artwork and audio have separate terms.
