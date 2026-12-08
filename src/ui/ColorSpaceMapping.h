#pragma once

#include <optional>

#include <QColorSpace>

#include "color/ColorProfile.h"

// Mapping between Qt's QColorSpace (embedded ICC profiles) and the app's color::ColorProfile.

// Profile described by the color space, or std::nullopt if it is invalid or cannot be expressed as
// primaries + pure power-law gamma. Qt < 6.8 only reports named primaries (sRGB, Adobe RGB, DCI-P3, ProPhoto,
// BT.2020); newer Qt also gives arbitrary primaries and white point.
std::optional<color::ColorProfile> profileFromColorSpace(const QColorSpace& colorSpace);

// Color space with the profile's primaries, white point and gamma (named primaries when they match).
QColorSpace colorSpaceFromProfile(const color::ColorProfile& profile);
