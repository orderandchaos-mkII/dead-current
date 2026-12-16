# Modular pipework

The [district shelf](models/props/README.md) includes 16 compatible pieces. Each socket has eight open edges around a radius of 0.15625 m. The paired collars rise to a radius of 0.203125 m. Pieces touch at the narrow dark band. They have no hidden end faces. The older decorative `pipe-elbow` is a separate size.

| Mesh | Socket layout in game coordinates |
| --- | --- |
| `pipe-half`, `pipe-straight`, `pipe-double`, `pipe-long` | Straight along X, respectively 0.5, 1, 2 and 4 m |
| `pipe-riser` | Straight along Y, 2 m |
| `pipe-bend`, `pipe-drop` | From −X to +Z or −Y, a half metre on each side of the corner |
| `pipe-offset` | From −X to +X with a 1 m shift along +Z over 2 m |
| `pipe-return` | Two sockets pointing −X, 1 m apart along Z |
| `pipe-tee`, `pipe-cross` | Two X sockets and a +Z branch, with an additional −Z branch on the cross |
| `pipe-cap` | One socket pointing −X, closed end 0.219 m beyond the joint |
| `pipe-valve`, `pipe-gauge` | Straight along X, 1 m. Leave 0.55 m above the centreline |
| `tube-flex`, `tube-loop` | Straight socket spacing of 2 m along X. Leave 0.375 or 1.125 m below the centreline |

## Snap a module in Blender

The workshop marks sockets with child arrows. Align two arrow origins and point the arrows in opposite directions. Rotate in 90° increments around the pipe axis. Keep the same uniform scale on both pieces. The quarter turns preserve the octagonal rims. To edit the art, follow the [Blender prop workflow](BLENDER-PROPS.md).

The GLB node holds `extras.ports`. Each entry has a socket `name`, a local `position` in metres relative to the floor pivot, an outward unit `direction` and a `radius`. Game and GLB coordinates use +Y up and +Z forward. In Blender the same point or direction is `(x, -z, y)`. The workshop exposes these converted values as `port_A`, `port_A_direction` and `port_A_radius_m`, repeated for each port.

## Bake a route in a district

Call these helpers inside the existing geometry batch. Coordinates describe the **centreline**, including the theoretical meeting point of two straight legs at a corner.

```js
const pipes = require('./pipe-network.cjs')
const main = pipes.route(kit, [
  [0, 3.2, 0], [8, 3.2, 0], [8, 3.2, 4], [8, 1, 4]
], {caps:[true, false], valve:0, flex:1})
const turn = pipes.snap(kit, 'pipe-bend', main.open[0], {socket:'A', roll:1})
pipes.snap(kit, 'pipe-cap', turn.open[0])
```

`route` joins one path. `network` accepts several paths and inserts tees and crosses at intersections in three dimensions. A branch can end anywhere on a longer leg. Crossing at a different height keeps two lines separate.

```js
pipes.network(kit, [
  [[-6, 3, 0], [6, 3, 0]],
  [[0, 3, -4], [0, 3, 4]],
  [[4, 3, 0], [4, 1, 0]]
], {scale:0.8, caps:true, gauge:2})
```

- Use axis-aligned nonzero legs. A bend, tee or cross consumes 0.5 m along each incident leg. For a three-dimensional branch with no opposite pair, move the turn beyond a tee. Avoid overlapping runs.
- Use `valve`, `gauge`, `flex` or `loop` to choose an inline fitting. Pass a zero-based leg index or an array. Count legs in path order before intersections split them. A fitting sits on the longest free section of the selected leg, one fitting per leg.
- `scale` multiplies all dimensions except the supplied centreline coordinates. The baker fits the intervening straight sections, keeping each end collar intact. Gaps under 0.375 m use a plain sleeve. Keep gaps at least a centimetre wide for the packed world grid.
- `caps` defaults to false. Use true for all free ends or a pair of booleans for the start and end of each path. Two independent straight routes can meet at the same open coordinate with opposite directions. Use one combined path for a turn at that coordinate.
- Each helper returns `{pieces, open, triangles}`. `pieces` lists the world sockets on each placed mesh. `open` lists the remaining unconnected ends for that call. `snap` consumes one supplied end, matches its scale, and returns the other ends of the attached tile. Choose any inlet by name and an integer `roll` in quarter-turns.
- These are static visual assets. The baker emits triangles through the enclosing batch. Allow space around walkways and place any needed collision separately.

Run `node tests/pipe-network.cjs` from the project root. It checks open rims, connected walls, quarter-turns, branched runs and packed seam geometry at 256 units per metre.
