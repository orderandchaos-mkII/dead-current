# Testing lightning and fog shadows

Run the desktop survey from the repository root with a working OpenGL driver and libpng.

```sh
cmake -S . -B build/storm -DCMAKE_BUILD_TYPE=Release -DDC_DISTRICT_TRIAL=ON
cmake --build build/storm --target storm-tests district-survey
ctest --test-dir build/storm -R '^storm$' --output-on-failure
mkdir -p build/storm/photos
build/storm/district-survey build/storm/assets/ build/storm/photos/ --survey storm
build/storm/district-survey build/storm/assets/ build/storm/photos/ --survey fog
```

The first survey captures eight views per district. Compare the work lamp with the player, a raider and a hollow in its beam. Their outlines should follow their poses. Inspect the fork and its shadow, compare the same night view with flashes disabled, and look for a red beacon through 124 m of fog. The second survey checks that a distant actor disappears beyond the fog horizon. Both surveys passed on Kestrel and Silt Marsh.

The authority emits one sound at the strike. Playback adds the travel time to each listener. The first strike comes 15–35 seconds into the raid and later strikes are 35–65 seconds apart. The lightning option disables the bolt, flash and flash-driven projections together.

## Rendering cost

The renderer reuses posed triangles, nearby static cover and the scene depth buffer. Its mask atlas costs 35 KiB. Each active mask uploads 8,960 bytes. Eco draws one layer for at most one actor. Medium and high allow up to three and four masks respectively, including at most one static prop. Their second, softer layer fades out at oblique angles. A 7×7 visibility grid clips each layer against the world, so a very narrow obstruction can fall between samples.

On an Apple M2 Max, a release run at a 960×540 output measured the following medians over 60 frames after 10 warm-up frames. The player and a hollow stood near the first Kestrel work lamp. The CPU timing covers light selection, mask generation, uploads and glow submission. The whole frame includes a GPU fence. These figures describe that view on one machine.

| Profile | Projection CPU | Whole frame |
| --- | ---: | ---: |
| Eco, 768×432 internal | 0.10 ms | 3.22 ms |
| Medium | 0.39 ms | 3.43 ms |
| High | 0.41 ms | 3.51 ms |
