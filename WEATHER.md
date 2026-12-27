# Weather over the floodplain

[Watch 72 seconds in the game](captures/Dead-Current-Weather.mp4) · [Listen at the Switchyard gate](captures/audio/weather-gate.m4a) · [Open the Ultra stills](captures/weather/)

## Wind, mist and rain on glass

[Air in Motion](docs/media/dead-current-atmosphere.mp4) follows a rolling can, a Hollow parting the mist and gun smoke in the rain. [Field Weather](docs/media/field-weather.mp4) shows leaf litter, drifting dust and a road disappearing into fog. Both films have English captions in the [Media section](https://orderandchaos-mkii.github.io/dead-current/#weather-films).

On High and Ultra, thin ground mist reaches under canopies and drifts through open doors. In heavy fog, patrols on every setting lose sight of distant targets sooner. An equipped visor catches rain. Water runs down or dries on its own once you reach shelter.

[Compare the effects locally](design/atmosphere/index.html) or see the [capture and performance notes](tools/atmosphere/README.md).

## During a raid

You can deploy under a clear sky, walk out into steady rain or arrive in the middle of a thunderstorm. All five districts can also start overcast, under glass rain or beneath a radio aurora. Some raids stay dry all the way to extraction.

Conditions commonly hold for **five to ten minutes**. A shower can pass in a couple of minutes, and a dry spell can last longer. Sometimes a front is already close when you arrive. The sky can turn grey and clear again without a drop.

How fast the weather changes is a separate roll. A fast front can take a street from clear to overcast, then into rain and thunder in seconds. A slow one can take around two minutes. Rain can continue without a single strike, build into a storm or outlast the last thunder by several minutes. Other storms keep flashing as the rain lets up.

These four Switchyard test raids all started clear. The table shows the first change at the Weighbridge, sampled once a second. Times are minutes and seconds since deployment. Thunder follows each flash after the sound travels to the listener.

| Game seed | Overcast | Rain starts | First flash | Last flash | Rain ends | Clear again |
| --- | --- | --- | --- | --- | --- | --- |
| 46 | 05:57 | — | — | — | — | 12:04 |
| 4 | 01:25 | 01:29 | — | — | 04:02 | 04:12 |
| 360 | 06:00 | 06:05 | 06:19 | 07:17 | 10:22 | 10:45 |
| 790 | 08:05 | 08:09 | 08:21 | 17:00 | 17:07 | 17:22 |

## The recorded squall

The film contains three lightning flashes. The first 46 seconds are a continuous view of the Weighbridge at normal game speed. Watch the eclipse disappear, then look at the light on the road. The office lamp stays amber. Listen for the wind before the first drops hit.

| Clear | Approaching shelf | Under cloud |
| --- | --- | --- |
| [![Clear sky and warm light on the scale](captures/weather/clear.webp)](captures/weather/clear.webp) | [![A low cloud bank crossing the eclipse](captures/weather/shelf.webp)](captures/weather/shelf.webp) | [![The office windows stand out under the cloud](captures/weather/shadow.webp)](captures/weather/shadow.webp) |

| Rubine strike | Rain | Clearing |
| --- | --- | --- |
| [![Pink branches over the Weighbridge](captures/weather/rubine.webp)](captures/weather/rubine.webp) | [![Rain across the scale deck](captures/weather/rain.webp)](captures/weather/rain.webp) | [![Warm light returns after the front](captures/weather/breaking.webp)](captures/weather/breaking.webp) |

## What to listen for

[Compare the old and new mixes](captures/audio/weather-comparison.m4a) on the same eight seconds at the Weighbridge. The original plays first. The new mix starts at 8.5 seconds. Both measure −19 LUFS. Listen for the space between the drops, the first tear of thunder and the lower waves rolling back from the far side of the yard.

The first discharge in the film comes at 28 seconds. A little burst of interference catches in the receiver. Its thunder takes 2.25 seconds to reach the camera. The next strike comes at 39.7 seconds and sounds 1.35 seconds later. The storm has moved closer. The game calculates the delay from each listener to the discharge. Turn while you wait and the sound still arrives from the direction of the bolt.

In the [22-second gate recording](captures/audio/weather-gate.m4a), the shutter starts to open at 1.85 seconds. Walk through the gap into the rain and listen for thunder at 6.6 seconds. The boots cross back onto metal and the shutter closes at 14.6 seconds. The closer strike at 17.4 seconds reaches you through the walls. The player, gate, rain, footsteps and room returns all use the game mixer.

The rest of the film cuts between weather conditions in Breakwater and Meridian Ward. All three districts can experience each of these conditions.

| Glass rain, 46 s | Anvil crawler, 56 s | Radio aurora, 63 s |
| --- | --- | --- |
| [![Blue-green rain over the docks](captures/weather/glass.webp)](captures/weather/glass.webp) | [![Pink lightning moving across the underside of a cloud](captures/weather/crawler.webp)](captures/weather/crawler.webp) | [![Vertical turquoise and violet ribbons over Meridian](captures/weather/aurora.webp)](captures/weather/aurora.webp) |

**Rubine squall.** The gust leads the rain. Pink forks briefly light the cloud, facades and puddles. A long sideways discharge traces the back of the storm. Standing water drains slowly enough that a sprint can still splash after the rain stops.

**Glass rain.** The light turns blue-green. Slanted drops catch nearby lights and kick up spray. Under a canopy, the sound shifts from a hiss to the patter overhead.

**Radio aurora.** The rain falls silent. A low cable hum rises through the wind as faint bands of turquoise and violet move over the roofs.

## Light and shelter

The cloud edge travels in world space. The renderer samples that layer towards the eclipse from street level. It cools the daylight, reduces directional contrast and softens painted shadows. Lamps, signs, screens and weapon effects contribute their own light afterward. The same roof footprints used for rain shelter protect indoor materials.

In the final shot, follow the turquoise band behind the tower above Luna Car Lift. The roof cuts off the band. Street haze still picks up the colour of the sky, and the wet pavement catches the light.

| Tape desk before the front | Tape desk under cloud | Flash disabled at the moment of the fork |
| --- | --- | --- |
| [![Warm light at the tape desk](captures/weather/inside.webp)](captures/weather/inside.webp) | [![The desk light stays warm under a dark sky](captures/weather/shelter.webp)](captures/weather/shelter.webp) | [![The same Weighbridge strike with flashes disabled](captures/weather/no-flash.webp)](captures/weather/no-flash.webp) |

Turn off **Lightning and muzzle flashes** in Settings or pass `--no-flash` on desktop. That removes the channels and flash lighting. Cloud cover, rain, water levels and sound continue. **Weather + hum** controls thunder and the ambient mix.

## Material response

The [finish pass](tools/surface-finish.cjs) runs at build time. It derives the cut, exposed edge and intact surface from one repeating pattern. Red encodes relief, green exposes the layer below and blue controls water retention or polish according to the substrate. A rust pit gives a broad, dull response while the thin edge of lifted paint catches the light. The street uses the same flood field as the sound of a foot landing. The aggregate breaks up the reflected stripe where the film is shallow.

Run `node tools/wall-ink.cjs` to regenerate the shared plates. CMake runs the district pass immediately after the two sign printers. Always start with the original plates, since applying the finish twice accumulates damage. The [facade checks](tests/facades.cjs) exercise the packed result, tiling and the relationship between moisture, height and bare metal. Close to the camera, the shader reads the relief in millimetres. It reduces the sharpest highlights as individual grains fall below the pixel footprint. The pass uses the existing texture array on desktop and WebGL.

## Design references

GSC described [weather changing alongside the passage of time](https://www.gamesradar.com/stalker-part-two/) in the original S.T.A.L.K.E.R. [Tarkov's seasonal changes](https://insider-gaming.com/new-tarkov-update-btr-seasons/) connect the look of a location with its ambient sound. Here the effect happens within a raid, so a familiar street can feel different on the walk back.

The approaching bank borrows its low wedge from a [shelf cloud](https://forecast.weather.gov/glossary.php?word=Shelf+Cloud). The long trailing discharge follows the shape of an [anvil crawler](https://forecast.weather.gov/glossary.php?word=anvil+crawler).

### Sound direction

- [Frank Bry's storm recordings](https://www.asoundeffect.com/capturing-the-sound-of-the-perfect-thunderstorm-with-frank-bry/) and [NOAA's explanation of thunder](https://www.nssl.noaa.gov/education/svrwx101/lightning/) informed the different attacks. Distance takes the edge off the crack. The later rolls spread across the stereo field.
- [Ghost of Tsushima's wind](https://www.asoundeffect.com/ghost-of-tsushima-sound/) and [the sound team's work on rain in Alan Wake 2](https://www.asoundeffect.com/alan-wake-2-game-audio/) suggested two ways to hear the surroundings. A gust strains the overhead wires before the front arrives. Rain sounds different on pavement, glass and a covered loading bay.
- The receiver's brief falling note takes its cue from [lightning heard through very low frequency receivers](https://www.bas.ac.uk/project/sounds-of-space/). This is a fictional response from the radio. Thunder still travels at 343 metres per second in the simulation.

The [stereo bank](assets/weather.dca) uses ten original effects generated with [ElevenLabs SFX v3](https://elevenlabs.io/docs/overview/capabilities/sound-effects). The [offline edit](tools/weather.py) separates six close droplets from the continuous recordings. The [game mixer](src/storm-audio.cpp) chooses their timing and position, follows the local rain and wind and opens a directional path through each moving gate. Thunder has two dedicated playback slots. Close speech and action briefly lower the weather level. Both clients play the bank locally.

## Reproduce the check

[The forecast](src/storm.cpp) uses a fresh weather seed, the district and the simulation tick. The host sends the seed in both full snapshots and movement updates so late joiners see the same front. Weather consumes no combat or loot rolls. Bands of rain and gusts move with the wind. Puddles and wet footsteps use the same district water level, which recedes after the rain.

The [survey cameras](tests/weather-fixture.hpp) select repeatable examples from actual forecasts. The film starts just before an approaching squall. Its timestamps describe that recording only. The [simulation tests](tests/storm.cpp) check 1,024 forecasts per district and follow individual raids tick by tick.

The desktop survey renders the same cameras on Ultra. It checks rain and standing water on the first frame of overcast, steady rain and thunderstorm starts. It measures the street below the horizon, compares the same strike with flashes on and off, and checks the tape desk under both skies. At Luna Car Lift it compares two frames three seconds apart. The sky must move while the upper windows and wall stay steady.

```sh
cmake -S . -B build/raids -DCMAKE_BUILD_TYPE=Release
cmake --build build/raids --target district-survey storm-tests storm-audio-tests puddles-tests weather-tests replication-tests --parallel 4
ctest --test-dir build/raids --output-on-failure -R '^(storm|storm-audio|puddles|weather|replication)$'
mkdir -p captures/local/weather/check
build/raids/district-survey build/raids/assets/ captures/local/weather/check/ --survey weather
```

The survey needs libpng and a graphics context. On macOS or Linux, run `python3 tools/weather-film.py` with FFmpeg on the path to record the stills and film in `captures/local/weather/mix/`. The encoder receives the Ultra frames at 1920 × 1080 and 30 fps. It applies a fixed 6 dB of gain to the stereo game mix.

To render the sound alone without a graphics context, use the same [camera track](tests/weather-film.hpp). The two raw tracks contain 48 kHz interleaved stereo floats.

```sh
build/raids/storm-audio-tests build/raids/assets/ --mix captures/local/weather/check/front.f32
build/raids/storm-audio-tests build/raids/assets/ --gate captures/local/weather/check/gate.f32
ffmpeg -f f32le -ar 48000 -ac 2 -i captures/local/weather/check/gate.f32 -af volume=6dB captures/local/weather/check/gate.wav
```
