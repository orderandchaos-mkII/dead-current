# Dead Current typography

Overpass Mono Bold sets uppercase headings, key labels and numeric HUD readouts.
The renderer slightly narrows the mono face and adjusts space widths. Inter
SemiBold sets mixed-case text, including item descriptions and dialogue.
Both font files are unmodified and covered by [SIL OFL 1.1](OFL.txt).

- [Overpass, Red Hat](https://github.com/RedHatOfficial/Overpass)
- [Inter, Rasmus Andersson and contributors](https://github.com/rsms/inter)

## Local alternatives

The native client checks `DC_FONT_DISPLAY` and `DC_FONT_BODY` for paths to
individual font files. The older `DC_FONT` variable overrides both defaults
when a role has no working override.

If supplied in the runtime `assets/fonts/` directory, the following static
faces take precedence over the bundled files. The renderer uses the first
working file in each row.

| Role | Optional filenames in search order |
| --- | --- |
| Display | `D-DINCondensed-Bold.otf`, `D-DINCondensed-Bold.ttf`, `D-DIN-Condensed-Bold.ttf` |
| Body | `SpaceGrotesk-SemiBold.ttf`, `SpaceGrotesk-Medium.ttf` |

The macOS package includes the two bundled fonts and their license. For local
experiments with other fonts, set the variables before launching the native
executable. Use fonts that cover printable ASCII and include the applicable
licenses when distributing additional files.
