// ColorMath: small colour formulas used throughout PX.
//
// C++ idiom: a namespace groups functions under one prefix, as a C library would name
// them colormath_srgbEncode; here they are called ColorMath::srgbEncode.

#pragma once

namespace ColorMath {

// The sRGB transfer curve (IEC 61966-2-1): linear light 0..1 to the encoded value 0..1
// that sRGB files and most screens expect, and back.
float srgbEncode(float linear);
float srgbDecode(float encoded);

// The ProPhoto RGB (ROMM) transfer curve, for 16-bit ProPhoto files.
float prophotoEncode(float linear);
float prophotoDecode(float encoded);

// A 3x3 matrix, row by row, as a plain C struct: m[row][column]. It acts on a colour
// as a column vector: out = M * in.
struct Matrix3 {
    double m[3][3];
};

// A colour as three doubles: r g b, X Y Z or L a b, depending on context.
struct Vec3 {
    double v[3];
};

Matrix3 identity();
Matrix3 multiply(const Matrix3 &a, const Matrix3 &b);   // a * b: apply b first, then a
Matrix3 inverse(const Matrix3 &a);                      // a must not be singular
Vec3 apply(const Matrix3 &m, const Vec3 &in);

// Fixed matrices between the colour spaces PX uses.
Matrix3 prophotoToXyz();      // linear ProPhoto RGB to CIE XYZ, D50 white
Matrix3 xyzToProphoto();
Matrix3 srgbToProphoto();     // linear sRGB (D65) to linear ProPhoto (D50), by Bradford

// CIE L*a*b* relative to D50, the white of ProPhoto and of the ICC.
Vec3 xyzToLab(const Vec3 &xyz);
Vec3 labToXyz(const Vec3 &lab);

// The colour difference CIEDE2000 between two Lab colours. About 1 is the smallest
// difference an eye notices side by side; under 2 is good for a camera profile.
double deltaE2000(const Vec3 &lab1, const Vec3 &lab2);

} // namespace ColorMath
