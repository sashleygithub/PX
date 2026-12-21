#include "engine/ColorChecker.h"

#include "engine/Image.h"

#include <algorithm>
#include <cmath>

namespace ColorChecker {

namespace {   // an unnamed namespace: visible only in this file, like `static` in C

struct Patch {
    const char *name;
    double L, a, b;
};

// X-Rite, "ColorChecker Classic, new formulation (after November 2014)", D50, 2°.
const Patch kPatchList[kPatches] = {
    {"Dark skin", 37.54, 14.37, 14.92},     {"Light skin", 64.66, 19.27, 17.50},
    {"Blue sky", 49.32, -3.82, -22.54},     {"Foliage", 43.46, -12.74, 22.72},
    {"Blue flower", 54.94, 9.61, -24.79},   {"Bluish green", 70.48, -32.26, -0.37},
    {"Orange", 62.73, 35.83, 56.50},        {"Purplish blue", 39.43, 10.75, -45.17},
    {"Moderate red", 50.57, 48.64, 16.67},  {"Purple", 30.10, 22.54, -20.87},
    {"Yellow green", 71.77, -24.13, 58.19}, {"Orange yellow", 71.51, 18.24, 67.37},
    {"Blue", 28.37, 15.42, -49.80},         {"Green", 54.38, -39.72, 32.27},
    {"Red", 42.43, 51.05, 28.62},           {"Yellow", 81.80, 2.67, 80.41},
    {"Magenta", 50.63, 51.28, -14.12},      {"Cyan", 49.57, -29.71, -28.32},
    {"White", 95.19, -1.03, 2.93},          {"Neutral 8", 81.29, -0.57, 0.44},
    {"Neutral 6.5", 66.89, -0.75, -0.06},   {"Neutral 5", 50.76, -0.13, 0.14},
    {"Neutral 3.5", 35.63, -0.46, -0.48},   {"Black", 20.64, 0.07, -0.46},
};

} // namespace

const char *patchName(int index)
{
    return kPatchList[index].name;
}

ColorMath::Vec3 referenceLab(int index)
{
    const Patch &p = kPatchList[index];
    return ColorMath::Vec3{{p.L, p.a, p.b}};
}

Point gridToImage(const Corners &corners, double column, double row)
{
    // The projective map from the unit square to the four corners (Heckbert, 1989),
    // the same thing as a perspective view of a flat card.
    const double u = column / (kColumns - 1), v = row / (kRows - 1);
    const Point *p = corners.p;
    const double dx1 = p[1].x - p[2].x, dx2 = p[3].x - p[2].x;
    const double dx3 = p[0].x - p[1].x + p[2].x - p[3].x;
    const double dy1 = p[1].y - p[2].y, dy2 = p[3].y - p[2].y;
    const double dy3 = p[0].y - p[1].y + p[2].y - p[3].y;
    double g = 0.0, h = 0.0;
    const double det = dx1 * dy2 - dx2 * dy1;
    if (det != 0.0) {
        g = (dx3 * dy2 - dx2 * dy3) / det;
        h = (dx1 * dy3 - dx3 * dy1) / det;
    }
    const double a = p[1].x - p[0].x + g * p[1].x, b = p[3].x - p[0].x + h * p[3].x;
    const double d = p[1].y - p[0].y + g * p[1].y, e = p[3].y - p[0].y + h * p[3].y;
    const double w = g * u + h * v + 1.0;
    return Point{(a * u + b * v + p[0].x) / w, (d * u + e * v + p[0].y) / w};
}

bool sample(const Image &image, const Corners &corners, Sample out[kPatches])
{
    const int steps = 21;          // a 21 x 21 grid of points over each sample area
    const double half = 0.2;       // the area spans 40% of the patch spacing
    for (int index = 0; index < kPatches; ++index) {
        const int column = index % kColumns, row = index / kColumns;
        double sum[3] = {0, 0, 0}, sumSquares = 0.0;
        bool clipped = false;
        for (int j = 0; j < steps; ++j) {
            for (int i = 0; i < steps; ++i) {
                const double du = -half + 2.0 * half * i / (steps - 1);
                const double dv = -half + 2.0 * half * j / (steps - 1);
                const Point pt = gridToImage(corners, column + du, row + dv);
                const int x = int(std::lround(pt.x)), y = int(std::lround(pt.y));
                if (x < 0 || y < 0 || x >= image.width() || y >= image.height())
                    return false;
                const float *px = image.pixel(x, y);
                for (int c = 0; c < 3; ++c) {
                    sum[c] += px[c];
                    clipped = clipped || px[c] >= 0.999f;
                }
                sumSquares += double(px[1]) * px[1];
            }
        }
        const double n = steps * steps;
        Sample &s = out[index];   // a reference: `s` is another name for out[index]
        for (int c = 0; c < 3; ++c)
            s.rgb.v[c] = sum[c] / n;
        const double mean = s.rgb.v[1];
        const double variance = std::max(0.0, sumSquares / n - mean * mean);
        s.spread = mean > 0.0 ? std::sqrt(variance) / mean : 0.0;
        s.clipped = clipped;
    }
    return true;
}

} // namespace ColorChecker
