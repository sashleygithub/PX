#include "engine/ColorMath.h"

#include <cmath>

namespace ColorMath {

float srgbEncode(float v)
{
    if (v <= 0.0031308f)
        return 12.92f * v;
    return 1.055f * std::pow(v, 1.0f / 2.4f) - 0.055f;
}

float srgbDecode(float v)
{
    if (v <= 0.04045f)
        return v / 12.92f;
    return std::pow((v + 0.055f) / 1.055f, 2.4f);
}

// ROMM RGB: a straight line near black, then a gamma of 1.8.
float prophotoEncode(float v)
{
    if (v < 1.0f / 512.0f)
        return 16.0f * v;
    return std::pow(v, 1.0f / 1.8f);
}

float prophotoDecode(float v)
{
    if (v < 16.0f / 512.0f)
        return v / 16.0f;
    return std::pow(v, 1.8f);
}

// ---- Matrices --------------------------------------------------------------------

Matrix3 identity()
{
    return Matrix3{{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};
}

Matrix3 multiply(const Matrix3 &a, const Matrix3 &b)
{
    Matrix3 out{};   // `{}` sets every element to 0, like memset in C
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            for (int k = 0; k < 3; ++k)
                out.m[r][c] += a.m[r][k] * b.m[k][c];
    return out;
}

Matrix3 inverse(const Matrix3 &a)
{
    // The adjugate divided by the determinant: the textbook formula, fine for 3x3.
    const double (*m)[3] = a.m;   // shorthand, a C pointer to rows of 3
    const double det = m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1])
                       - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
                       + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]);
    Matrix3 out;
    out.m[0][0] = (m[1][1] * m[2][2] - m[1][2] * m[2][1]) / det;
    out.m[0][1] = (m[0][2] * m[2][1] - m[0][1] * m[2][2]) / det;
    out.m[0][2] = (m[0][1] * m[1][2] - m[0][2] * m[1][1]) / det;
    out.m[1][0] = (m[1][2] * m[2][0] - m[1][0] * m[2][2]) / det;
    out.m[1][1] = (m[0][0] * m[2][2] - m[0][2] * m[2][0]) / det;
    out.m[1][2] = (m[0][2] * m[1][0] - m[0][0] * m[1][2]) / det;
    out.m[2][0] = (m[1][0] * m[2][1] - m[1][1] * m[2][0]) / det;
    out.m[2][1] = (m[0][1] * m[2][0] - m[0][0] * m[2][1]) / det;
    out.m[2][2] = (m[0][0] * m[1][1] - m[0][1] * m[1][0]) / det;
    return out;
}

Vec3 apply(const Matrix3 &m, const Vec3 &in)
{
    Vec3 out{};
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            out.v[r] += m.m[r][c] * in.v[c];
    return out;
}

Matrix3 prophotoToXyz()
{
    // From ProPhoto's primaries and its D50 white (ROMM RGB, ISO 22028-2).
    return Matrix3{{{0.7976749, 0.1351917, 0.0313534},
                    {0.2880402, 0.7118741, 0.0000857},
                    {0.0000000, 0.0000000, 0.8252100}}};
}

Matrix3 xyzToProphoto()
{
    return inverse(prophotoToXyz());
}

Matrix3 srgbToProphoto()
{
    const Matrix3 srgbToXyzD65{{{0.4124564, 0.3575761, 0.1804375},
                                {0.2126729, 0.7151522, 0.0721750},
                                {0.0193339, 0.1191920, 0.9503041}}};
    // Bradford chromatic adaptation from D65 to D50: what a white under daylight
    // becomes under ProPhoto's white.
    const Matrix3 bradfordD65toD50{{{1.0478112, 0.0228866, -0.0501270},
                                    {0.0295424, 0.9904844, -0.0170491},
                                    {-0.0092345, 0.0150436, 0.7521316}}};
    return multiply(xyzToProphoto(), multiply(bradfordD65toD50, srgbToXyzD65));
}

// ---- Lab --------------------------------------------------------------------------

static const double kWhiteD50[3] = {0.9642, 1.0, 0.8249};   // the ICC's D50

static double labF(double t)
{
    const double e = 216.0 / 24389.0, k = 24389.0 / 27.0;
    return t > e ? std::cbrt(t) : (k * t + 16.0) / 116.0;
}

static double labFInverse(double f)
{
    const double e = 216.0 / 24389.0, k = 24389.0 / 27.0;
    const double t = f * f * f;
    return t > e ? t : (116.0 * f - 16.0) / k;
}

Vec3 xyzToLab(const Vec3 &xyz)
{
    const double fx = labF(xyz.v[0] / kWhiteD50[0]);
    const double fy = labF(xyz.v[1] / kWhiteD50[1]);
    const double fz = labF(xyz.v[2] / kWhiteD50[2]);
    return Vec3{{116.0 * fy - 16.0, 500.0 * (fx - fy), 200.0 * (fy - fz)}};
}

Vec3 labToXyz(const Vec3 &lab)
{
    const double fy = (lab.v[0] + 16.0) / 116.0;
    const double fx = fy + lab.v[1] / 500.0;
    const double fz = fy - lab.v[2] / 200.0;
    return Vec3{{labFInverse(fx) * kWhiteD50[0], labFInverse(fy) * kWhiteD50[1],
                 labFInverse(fz) * kWhiteD50[2]}};
}

// CIEDE2000, following Sharma, Wu and Dalal (2005), whose test data the tests use.
double deltaE2000(const Vec3 &lab1, const Vec3 &lab2)
{
    const double pi = 3.14159265358979323846;
    auto deg = [pi](double radians) { return radians * 180.0 / pi; };
    auto rad = [pi](double degrees) { return degrees * pi / 180.0; };

    const double L1 = lab1.v[0], a1 = lab1.v[1], b1 = lab1.v[2];
    const double L2 = lab2.v[0], a2 = lab2.v[1], b2 = lab2.v[2];

    const double C1 = std::hypot(a1, b1), C2 = std::hypot(a2, b2);
    const double Cbar7 = std::pow((C1 + C2) / 2.0, 7.0);
    const double G = 0.5 * (1.0 - std::sqrt(Cbar7 / (Cbar7 + std::pow(25.0, 7.0))));
    const double a1p = (1.0 + G) * a1, a2p = (1.0 + G) * a2;
    const double C1p = std::hypot(a1p, b1), C2p = std::hypot(a2p, b2);
    auto hue = [&](double b, double ap) {
        if (b == 0.0 && ap == 0.0)
            return 0.0;
        const double h = deg(std::atan2(b, ap));
        return h < 0.0 ? h + 360.0 : h;
    };
    const double h1p = hue(b1, a1p), h2p = hue(b2, a2p);

    const double dLp = L2 - L1;
    const double dCp = C2p - C1p;
    double dhp = 0.0;
    if (C1p * C2p != 0.0) {
        dhp = h2p - h1p;
        if (dhp > 180.0)
            dhp -= 360.0;
        else if (dhp < -180.0)
            dhp += 360.0;
    }
    const double dHp = 2.0 * std::sqrt(C1p * C2p) * std::sin(rad(dhp / 2.0));

    const double Lbarp = (L1 + L2) / 2.0;
    const double Cbarp = (C1p + C2p) / 2.0;
    double hbarp = h1p + h2p;
    if (C1p * C2p != 0.0) {
        if (std::fabs(h1p - h2p) <= 180.0)
            hbarp = (h1p + h2p) / 2.0;
        else if (h1p + h2p < 360.0)
            hbarp = (h1p + h2p + 360.0) / 2.0;
        else
            hbarp = (h1p + h2p - 360.0) / 2.0;
    }
    const double T = 1.0 - 0.17 * std::cos(rad(hbarp - 30.0)) + 0.24 * std::cos(rad(2.0 * hbarp))
                     + 0.32 * std::cos(rad(3.0 * hbarp + 6.0))
                     - 0.20 * std::cos(rad(4.0 * hbarp - 63.0));
    const double dTheta = 30.0 * std::exp(-std::pow((hbarp - 275.0) / 25.0, 2.0));
    const double Cbarp7 = std::pow(Cbarp, 7.0);
    const double RC = 2.0 * std::sqrt(Cbarp7 / (Cbarp7 + std::pow(25.0, 7.0)));
    const double SL = 1.0 + 0.015 * std::pow(Lbarp - 50.0, 2.0)
                                / std::sqrt(20.0 + std::pow(Lbarp - 50.0, 2.0));
    const double SC = 1.0 + 0.045 * Cbarp;
    const double SH = 1.0 + 0.015 * Cbarp * T;
    const double RT = -std::sin(rad(2.0 * dTheta)) * RC;

    const double l = dLp / SL, c = dCp / SC, h = dHp / SH;
    return std::sqrt(l * l + c * c + h * h + RT * c * h);
}

} // namespace ColorMath
