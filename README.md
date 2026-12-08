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
