# Color Profiles

A Computer Graphics course project (Qt 6, C++20): an image shown as-is and converted between a source and a
target RGB color profile, with an out-of-gamut preview (highlighted pixels or the approximated color) and both
gamuts drawn on the CIE xy chromaticity diagram. Runs on macOS, Linux and Windows.

```sh
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Ready-to-run Windows and macOS packages are attached to every CI run (**Actions → Build → Artifacts**).

## Usage

![Color Profiles main window](docs/screenshot.png)

- **Left view:** the loaded PNG/JPG exactly as stored (raw RGB numbers, no profile).
- **Right view:** the same pixels interpreted in the **source profile** and converted to the **target profile**
  (decode gamma, XYZ, Bradford adaptation, target RGB, encode gamma). Pick presets (sRGB, Adobe RGB,
  Apple RGB, CIE RGB, Wide Gamut) or edit gamma, white point and primaries by hand. Profiles, illuminants and
  formulas (including the Bradford matrices) follow the course lecture on color.
- **Out of gamut:** pixels that do not fit the target gamut are painted with a marker color (*Highlight*) or
  replaced by the clipped, approximated color (*Approximate*); the count and percentage are shown.
- **CIE xy diagram:** the horseshoe with the source and target gamut triangles and white points, live.
- **Embedded ICC:** a profile embedded in the loaded file pre-fills the source profile; on save the target
  profile can be embedded (File menu).

Demo: convert an image with target = Wide Gamut and save it. Open the saved file: without profiles it looks
washed out; with source = Wide Gamut and target = sRGB it looks right again.

| Shortcut | Action |
|---|---|
| Ctrl+O / Ctrl+S | Open image / Save result |
| Ctrl+1 / Ctrl+2 | Out of gamut: Highlight / Approximate |
| Ctrl+G | Toggle the out-of-gamut mode |
| F1 | In-app help (English and Polish) |

The help sources are in `resources/help/`.
