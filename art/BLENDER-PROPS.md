# Editing district props in Blender

Open [Dead Current - District Props](models/Dead%20Current%20-%20District%20Props.blend). **Save As** a working copy such as `art/my-workshop.blend` before editing. The shelf, exported GLBs and packed districts are generated files. Keep the working copy and its imported overrides under version control.

Blender and Node run locally. The game loads the baked districts without either authoring tool. The reader uses Blender in background mode with automatic script execution disabled. It only reads the saved file, so save your changes before importing.

## From one edit to a raid

1. Pick a mesh such as `saloon`. Keep the object name. Edit the mesh in Edit Mode. Return to Object Mode and save.
2. From the project root, check the object and its triangle budget.

   ```sh
   node tools/blender-props.cjs --dry-run art/my-workshop.blend saloon
   ```

3. Install the validated mesh into `art/overrides/props/saloon.json`. You can pass several names or omit all names to import the saved mesh selection.

   ```sh
   node tools/blender-props.cjs art/my-workshop.blend saloon
   node tools/blender-props.cjs --check
   ```

4. Rebuild the [GLB library](models/props/README.md), both districts and the native target. These commands replace generated assets. Use your configured build folder in the last command.

   ```sh
   node tools/export-props.cjs
   node tools/geometry.cjs
   node tools/geometry.cjs silt
   cmake --build build --target dead-current --parallel 2
   ```

   Restart the game and visit an existing placement of the edited prop. The override follows the object name across every placement. Collision, spawn positions and the choice of which props populate a room stay in the map data.

## Revisions and recovery

The importer validates the entire selection before writing. An identical import leaves the file alone. A conflicting edit stops the import. To install a revision and keep a copy of each previous JSON file, use `--replace`.

```sh
node tools/blender-props.cjs --replace art/my-workshop.blend saloon
```

The command prints the new `backup-…` folder under the override directory. To return to a procedural mesh, move its JSON outside `art/overrides/props/` and rebake. To return to an earlier edit, copy the backup JSON into that directory, run `--check` and rebake. For a separate review copy, pass `--out build/review-props`. Only the default override folder feeds the district baker.

## Mesh requirements

- Use metres with unit scale 1. The floor is local Blender Z = 0 and the front points along −Y. The importer converts local `(x, y, z)` to game `(x, z, −y)`. Object location arranges the workshop and is ignored. Keep the origin fixed. Apply rotation and scale before saving.
- The reader takes the evaluated mesh with viewport modifiers and triangulates in memory. Each prop is one mesh object. Join extra geometry into that object. Count two render triangles per quad. Check the 1/512 m local district grid and the coarser 1/256 m grid used by the scenario tests. Stay within the per-prop triangle ceiling in the library.
- Assign existing named materials. Valid pigments are `amber`, `ink`, `rubber`, `slate`, `blue`, `tide`, `bone`, `brass`, `berry`, `wine`, `glass`, `mint` and `phosphor`. The last two glow. Blender numeric suffixes such as `.001` are stripped. The game uses pigment names and flat face normals. Custom shader graphs, textures and smooth shading stay in Blender.
- Preserve [pipe sockets](PIPEWORK.md), their eight rim edges, their arrows and their custom properties. Preserve loot markers, the support directly below each one and the indicated clearance. The checker verifies marker data and centre support. Inspect the full usable shelf area and nearby collision in game after reshaping the mesh.

## Workshop generation and tests

If the starting shelf is missing, generate one from the local GLBs. Choose a fresh output path. On macOS the Blender executable is usually `/Applications/Blender.app/Contents/MacOS/Blender`. The importer detects that location and otherwise uses `blender` on PATH. You can set `BLENDER` or pass `--blender` to override the executable.

```sh
blender --background --factory-startup --disable-autoexec --python-exit-code 1 \
  --python tools/props-blender.py -- --output captures/local/blender/fresh-shelf.blend
node tests/blender-props.cjs captures/local/blender/fresh-shelf.blend
node tests/pipe-network.cjs
```

The optional shelf test imports every registered mesh into a temporary folder, compares its coordinates and pigments with the current library, and exercises conflict handling and backup recovery. Run `node tests/blender-props.cjs` alone for validation tests without Blender.
