# Testing lightning and fog

Run the desktop survey from the repository root with a working OpenGL driver and libpng.

```sh
cmake -S . -B build/storm -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/storm --target storm-tests district-survey
ctest --test-dir build/storm -R '^storm$' --output-on-failure
mkdir -p build/storm/photos
build/storm/district-survey build/storm/assets/ build/storm/photos/ --survey storm
```

The survey uses the streetlights in Switchyard, Breakwater and Meridian Ward. It finds a clear place for a raider, light source and camera in each baked layout. Each district gets the same seven frames on Low and Ultra.

- Compare the lamp and flare views with the raider in the same position. Check the glowstick at the hollow's feet. The street and buildings should pick up the colour of each light. The feet should have a contact shadow.
- Check the street at peak flash and the same night view with lightning on and off. Look for any detached dark outlines or rectangular planes behind the actor.
- Inspect the fork against the skyline. The survey checks that the flash reaches the shader only when enabled and that the retired silhouette sampler is absent.

Fog uses distance and height to limit visibility. Actors and scenery no longer project shadows into it. The same fog range applies at every quality setting. Only unreachable skyline geometry has a longer fade.

The authority emits one sound at the strike. Playback adds the travel time to each listener. The first strike comes 15–35 seconds into the raid and later strikes are 35–65 seconds apart. Disabling lightning suppresses the flash and bolt. Thunder follows the weather volume setting.
