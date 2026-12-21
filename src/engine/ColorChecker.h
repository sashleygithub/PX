// ColorChecker: the 24-patch ColorChecker Classic (the lower half of the Passport),
// its published colours, and sampling its patches in a photo.
//
// The card is 6 patches across and 4 down. Patches are numbered 0 to 23 row by row,
// from dark skin at the top left to black at the bottom right, with the gray row
// (white, neutral 8, 6.5, 5, 3.5, black) last.

#pragma once

#include "engine/ColorMath.h"

class Image;

namespace ColorChecker {

constexpr int kColumns = 6;
constexpr int kRows = 4;
constexpr int kPatches = kColumns * kRows;
constexpr int kWhite = 18;   // the first patch of the gray row

const char *patchName(int index);

// The patch's published colour: CIE Lab, D50, X-Rite's values for cards made after
// November 2014.
ColorMath::Vec3 referenceLab(int index);

struct Point {
    double x, y;
};

// Where the card lies in the photo: the centres of its four corner patches, in image
// pixels, in this order: dark skin (top left), bluish green (top right), black (bottom
// right), white (bottom left). The card may be tilted or seen at an angle.
struct Corners {
    Point p[4];
};

// The centre of a point on the card's grid, where column 0..5 and row 0..3 are the
// patch centres and fractions lie between them. This is a perspective mapping, so it
// follows a card photographed at an angle.
Point gridToImage(const Corners &corners, double column, double row);

struct Sample {
    ColorMath::Vec3 rgb;   // the mean of the patch's central area, as stored in the image
    double spread;         // its standard deviation over its mean: high if the sample
                           // area strays off the patch, or the patch has glare
    bool clipped;          // some pixel reached the sensor's maximum
};

// Measures each patch over the middle of its area (40% of the spacing between patch
// centres). Returns false if a sample area falls outside the image.
bool sample(const Image &image, const Corners &corners, Sample out[kPatches]);

} // namespace ColorChecker
