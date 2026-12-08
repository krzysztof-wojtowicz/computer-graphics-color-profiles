# Color Profiles – Help

## What the app does

The app shows how the same RGB numbers look under different color profiles. A saved image (PNG/JPG) is loaded
and displayed twice:

- **Left view – "Original (no profile)":** the raw RGB numbers from the file, sent to the screen as they are.
  An embedded ICC profile is ignored here.
- **Right view – "Converted (source → target)":** the pixels are interpreted in the **source profile** and
  converted to the **target profile**. The resulting numbers are shown raw as well, which is why e.g. a
  Wide Gamut target looks washed out.

## Profile editors

Each editor has a preset combo box (sRGB, Adobe RGB, Apple RGB, CIE RGB, Wide Gamut), a **Gamma** field,
a white point (illuminant combo box: A, B, C, D50, D55, D65, D75, 9300K, E, F2, F7, F11 + x, y) and the x, y
chromaticities of the Red, Green and Blue primaries. The presets, illuminants and formulas follow the course
lecture "Barwa w grafice komputerowej". Editing any field switches the preset to *Custom*. Every change immediately
updates the diagram and the converted image.

## Conversion pipeline

For every pixel:

1. decode the gamma: `linear = encoded^γ_src`
2. to XYZ: `XYZ = M_src · RGB_linear`
3. Bradford chromatic adaptation `A` from the source white point to the target white point (skipped when equal)
4. to the target RGB: `RGB_linear = M_dst⁻¹ · A · XYZ`
5. encode the gamma: `encoded = linear^(1/γ_dst)`

`M` is built from the primaries and the white point: the columns are `S_r·XYZ_r, S_g·XYZ_g, S_b·XYZ_b`, with
`[S_r S_g S_b]ᵀ = [XYZ_r XYZ_g XYZ_b]⁻¹ · XYZ_white`.

## Out of gamut

A pixel is out of the target gamut when any channel of its linear target RGB is below 0 or above 1.

- **Highlight:** such pixels are painted with a marker color (magenta by default, change it with the color button).
- **Approximate:** the color is clipped to [0, 1] in linear space and then gamma-encoded.

The number and percentage of out-of-gamut pixels is shown in the panel and in the status bar.

## Chromaticity diagram

The right column shows the CIE 1931 xy chromaticity diagram: the spectral locus (the "horseshoe") with the
purple line, the **source** and **target** gamut triangles, and their white points. It is redrawn live when
any profile field changes.

## Loading and saving

- **File → Open image…** loads a PNG/JPG. If the file has an embedded profile, the source profile fields are
  pre-filled from it (you can still edit them; the left view stays raw).
- **File → Save result…** saves the converted (right) image. With **Embed target profile on save** the target
  profile is attached to the file; the pixel values are never changed.

## Demo workflow

1. Open an image, keep source = sRGB, set target = Wide Gamut.
2. Save the result as PNG.
3. Open the saved file. Shown without profiles (left view) it looks wrong (washed out).
4. Set source = Wide Gamut and target = sRGB. The right view looks right again.

## Keyboard shortcuts

| Shortcut | Action |
|---|---|
| Ctrl+O | Open image |
| Ctrl+S | Save result |
| Ctrl+1 | Out of gamut: Highlight |
| Ctrl+2 | Out of gamut: Approximate |
| Ctrl+G | Toggle the out-of-gamut mode |
| F1 | Help |
| Ctrl+Q | Quit |
