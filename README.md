# Color Profiles

The third project from the Computer Graphics (Grafika Komputerowa) course at MiNI WUT: displaying a saved image
without color profiles and converted between a source and a target RGB color profile, with an out-of-gamut preview
and both gamuts drawn on the CIE xy chromaticity diagram. All the color math (gamma, RGB ↔ XYZ, Bradford
adaptation, gamut check) is implemented by the program itself – no external color management library.

![Color Profiles main window](docs/screenshot.png)

## Features

- A PNG/JPG image shown twice: on the left exactly as stored (raw RGB numbers, no profile), on the right
  interpreted in the **source profile** and converted to the **target profile**:
  decode gamma → RGB → XYZ → Bradford adaptation (when the white points differ) → target RGB → encode gamma.
- Two profile editors: presets (sRGB, Adobe RGB (1998), Apple RGB, CIE RGB, Wide Gamut), gamma, white point
  (12 standard illuminants or any `x`, `y`) and the `x`, `y` chromaticities of the red, green and blue primaries.
  Every edit updates the result immediately; the conversion runs off the GUI thread.
- Out-of-gamut preview: pixels that do not fit the target gamut are painted with a chosen marker color
  (*Highlight*) or replaced by the clipped, approximated color (*Approximate*); their count and percentage are shown.
- The CIE 1931 xy chromaticity diagram ("horseshoe") with the source and target gamut triangles and white points,
  redrawn live.
- Saving the converted image (PNG/JPG), optionally with the target profile embedded as ICC; a profile embedded
  in a loaded file pre-fills the source profile.
- Profiles, illuminants and formulas (including the Bradford matrices) follow the course lecture on color.
- Keyboard shortcuts for every menu action and built-in documentation in Polish and English (`F1`).

## Download

Every push is built and tested by GitHub Actions on Linux, Windows and macOS. Ready-to-run packages are attached
to each successful run (**Actions → Build → the latest run → Artifacts**):

- `color_profiles-windows` – a zip with `color_profiles.exe` and the Qt libraries; unpack and run the `.exe`,
- `color_profiles-macos` – a `.dmg` with the app bundle. The app is not signed: on the first start open it with
  right click → *Open*.

## Usage

Open an image (`Ctrl+O`), pick the source and target profiles and compare the two views. Switch the out-of-gamut
mode in the panel under the diagram or in the *View* menu. Press `F1` (menu *Help → Help*) for the full
documentation.

Demo: convert an image with target = Wide Gamut and save it. Open the saved file: without profiles it looks
washed out; with source = Wide Gamut and target = sRGB it looks right again.

Keyboard shortcuts (`Ctrl` is `⌘` on macOS):

| Key | Action |
|---|---|
| `Ctrl+O` / `Ctrl+S` | open image / save result |
| `Ctrl+1` / `Ctrl+2` | out of gamut: highlight / approximate |
| `Ctrl+G` | toggle the out-of-gamut mode |
| `Ctrl+Q` | quit |
| `F1` | documentation |

## Building

Requirements:

- a C++20 compiler (GCC, Clang or MSVC 2022),
- CMake ≥ 3.21, Ninja (optional, recommended),
- Qt ≥ 6.4 (modules *Qt Widgets* and *Qt Concurrent*; *Qt Test* for the tests – all part of *qtbase*),
- an internet connection at the first configuration – GoogleTest is downloaded by CMake (`FetchContent`).

### macOS

```bash
brew install qt cmake ninja
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build build
open build/color_profiles.app
```

### Linux (Ubuntu 24.04)

```bash
sudo apt install g++ cmake ninja-build qt6-base-dev
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/color_profiles
```

### Windows

Install Qt with the official online installer (component *MSVC 2022 64-bit*) and Visual Studio 2022 with
*Desktop development with C++*. In the *x64 Native Tools Command Prompt for VS 2022*:

```bat
cmake -B build -DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\msvc2022_64
cmake --build build --config Release
C:\Qt\6.8.3\msvc2022_64\bin\windeployqt --release build\Release\color_profiles.exe
build\Release\color_profiles.exe
```

Adjust the Qt path to the installed version. `windeployqt` copies the Qt libraries next to the `.exe`, so it can be
run (or zipped) without Qt on `PATH`.

## Tests

```bash
ctest --test-dir build --output-on-failure                 # add -C Release on Windows (multi-config generator)
./build/tests/core_tests --gtest_filter='ConverterTest.*'  # a single group
```

- `core_tests` – the color core (no Qt): matrices, chromaticities, gamma, RGB ↔ XYZ matrices of the presets,
  Bradford adaptation checked against the matrices from the lecture, the converter and the gamut check,
  the spectral locus.
- `ui_tests` – the Qt widgets rendered off-screen (`QT_QPA_PLATFORM=offscreen` is set automatically): the profile
  editors, the main window, the background conversion, the chromaticity diagram, embedded ICC profiles,
  the help window.
- Configure with `-DCOLOR_BUILD_TESTS=OFF` to skip the tests (and the GoogleTest download).

## Project structure

```
src/
  color/       Vec3, Mat3, chromaticities, gamma, color profiles and presets,   ┐ color_core: plain C++,
               Bradford adaptation, gamut check, converter, spectral locus      ┘ no Qt
  ui/          main window, profile editor, image view, chromaticity diagram,
               conversion controller, embedded ICC mapping, help window (Qt)
resources/     help/help_en.md, help/help_pl.md (embedded as Qt resources)
tests/         color/ – core_tests (GoogleTest), ui/ – ui_tests (Qt + GoogleTest)
docs/          screenshot
.github/       CI: build, test and package on Linux (Qt 6.4), Windows (Qt 6.8), macOS (Qt 6.10)
```

---

**Author:** Krzysztof Wójtowicz<br>
**Course:** Computer Graphics (Grafika Komputerowa) @ MiNI WUT
