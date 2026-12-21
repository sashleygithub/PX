#include "engine/CameraProfile.h"

#include "engine/Image.h"

#include <algorithm>
#include <cmath>
#include <thread>
#include <vector>

using namespace ColorMath;   // Vec3, Matrix3 and friends without the prefix, in this file

void develop(const Image &camera, const CameraProfile &profile, Image &out)
{
    out = Image(camera.width(), camera.height());
    // A channel at the sensor's maximum (1.0) is clipped: its true value is unknown.
    // After white balance a clipped pixel would be pink, its weakest-multiplied channel
    // lower than the others, so every channel is limited to the smallest multiplier:
    // fully clipped pixels become white.
    const double *wb = profile.whiteBalance;
    const float limit = float(std::min({wb[0], wb[1], wb[2]}));
    float m[3][3];
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            m[r][c] = float(profile.matrix.m[r][c]);
    const float mul[3] = {float(wb[0]), float(wb[1]), float(wb[2])};

    const int threads = std::clamp(int(std::thread::hardware_concurrency()), 1, 16);
    const int band = (camera.height() + threads - 1) / threads;
    std::vector<std::thread> workers;
    for (int t = 0; t < threads; ++t) {
        const int first = t * band, last = std::min(camera.height(), first + band);
        workers.emplace_back([&, first, last] {
            for (int y = first; y < last; ++y) {
                const float *in = camera.row(y);
                float *dst = out.row(y);
                for (int x = 0; x < camera.width(); ++x, in += 3, dst += 3) {
                    const float r = std::min(in[0] * mul[0], limit);
                    const float g = std::min(in[1] * mul[1], limit);
                    const float b = std::min(in[2] * mul[2], limit);
                    for (int k = 0; k < 3; ++k)
                        dst[k] = m[k][0] * r + m[k][1] * g + m[k][2] * b;
                }
            }
        });
    }
    for (std::thread &worker : workers)
        worker.join();
}

ProfileFit fitProfile(const ColorChecker::Sample samples[ColorChecker::kPatches],
                      const QString &camera)
{
    using ColorChecker::kPatches;
    using ColorChecker::kWhite;
    ProfileFit fit;
    fit.profile.camera = camera;

    // The four middle grays (neutral 8 to 3.5) set the white balance: the white may be
    // near clipping and the black is mostly noise and flare.
    const int grays[4] = {kWhite + 1, kWhite + 2, kWhite + 3, kWhite + 4};
    double sum[3] = {0, 0, 0};
    for (int i : grays)
        for (int c = 0; c < 3; ++c)
            sum[c] += samples[i].rgb.v[c];
    if (sum[0] <= 0.0 || sum[1] <= 0.0 || sum[2] <= 0.0) {
        fit.problem = QStringLiteral("The gray patches are black: is the grid on the card?");
        return fit;
    }
    double *wb = fit.profile.whiteBalance;
    wb[0] = sum[1] / sum[0];
    wb[1] = 1.0;
    wb[2] = sum[1] / sum[2];

    // Each patch's balanced camera colour, and its published colour in linear ProPhoto.
    Vec3 balanced[kPatches], target[kPatches];
    const Matrix3 toProphoto = xyzToProphoto();
    for (int i = 0; i < kPatches; ++i) {
        for (int c = 0; c < 3; ++c)
            balanced[i].v[c] = samples[i].rgb.v[c] * wb[c];
        target[i] = apply(toProphoto, labToXyz(ColorChecker::referenceLab(i)));
    }

    // Exposure: the photo's level of the grays against their published reflectance, so
    // the fit changes colour but not brightness.
    double num = 0.0, den = 0.0;
    for (int i : grays) {
        num += balanced[i].v[1] * target[i].v[1];
        den += target[i].v[1] * target[i].v[1];
    }
    const double exposure = num / den;

    // Each row of the matrix by weighted least squares, with its three entries summing
    // to 1 so a balanced gray (g, g, g) stays (g, g, g). Writing m2 = 1 - m0 - m1 leaves
    // two unknowns, solved from their 2x2 normal equations. Each patch is weighted by
    // 1 / its brightness squared, so the error that counts is relative, as the eye sees
    // it, and dark patches count as much as light ones. Clipped patches are left out.
    for (int r = 0; r < 3; ++r) {
        double a00 = 0, a01 = 0, a11 = 0, b0 = 0, b1 = 0;
        for (int i = 0; i < kPatches; ++i) {
            if (samples[i].clipped)
                continue;
            const double y = std::max(target[i].v[1], 0.02);
            const double w = 1.0 / (y * y);
            const Vec3 &c = balanced[i];
            const double x0 = c.v[0] - c.v[2], x1 = c.v[1] - c.v[2];
            const double t = exposure * target[i].v[r] - c.v[2];
            a00 += w * x0 * x0;
            a01 += w * x0 * x1;
            a11 += w * x1 * x1;
            b0 += w * x0 * t;
            b1 += w * x1 * t;
        }
        const double det = a00 * a11 - a01 * a01;
        if (std::fabs(det) < 1e-18) {
            fit.problem = QStringLiteral("The patches are too alike to fit a profile: "
                                         "is the grid on the card?");
            return fit;
        }
        const double m0 = (b0 * a11 - b1 * a01) / det;
        const double m1 = (a00 * b1 - a01 * b0) / det;
        fit.profile.matrix.m[r][0] = m0;
        fit.profile.matrix.m[r][1] = m1;
        fit.profile.matrix.m[r][2] = 1.0 - m0 - m1;
    }

    const ProfileFit measured = evaluateProfile(samples, fit.profile);
    for (int i = 0; i < kPatches; ++i) {
        fit.resultLab[i] = measured.resultLab[i];
        fit.deltaE[i] = measured.deltaE[i];
    }
    fit.meanDeltaE = measured.meanDeltaE;
    fit.maxDeltaE = measured.maxDeltaE;
    fit.ok = true;
    return fit;
}

ProfileFit evaluateProfile(const ColorChecker::Sample samples[ColorChecker::kPatches],
                           const CameraProfile &profile)
{
    using ColorChecker::kPatches;
    using ColorChecker::kWhite;
    ProfileFit result;
    result.profile = profile;

    // Each patch through the profile, in linear ProPhoto.
    Vec3 out[kPatches];
    for (int i = 0; i < kPatches; ++i) {
        Vec3 balanced;
        for (int c = 0; c < 3; ++c)
            balanced.v[c] = samples[i].rgb.v[c] * profile.whiteBalance[c];
        out[i] = apply(profile.matrix, balanced);
    }
    // Match exposure on the middle grays' luminance, then compare in Lab.
    const Matrix3 toXyz = prophotoToXyz();
    double num = 0.0, den = 0.0;
    for (int i = kWhite + 1; i <= kWhite + 4; ++i) {
        const double y = apply(toXyz, out[i]).v[1];
        const double reference = labToXyz(ColorChecker::referenceLab(i)).v[1];
        num += y * reference;
        den += reference * reference;
    }
    const double exposure = den > 0.0 ? num / den : 1.0;
    double total = 0.0;
    for (int i = 0; i < kPatches; ++i) {
        Vec3 xyz = apply(toXyz, out[i]);
        for (double &v : xyz.v)
            v /= exposure;
        result.resultLab[i] = xyzToLab(xyz);
        result.deltaE[i] = deltaE2000(result.resultLab[i], ColorChecker::referenceLab(i));
        total += result.deltaE[i];
        result.maxDeltaE = std::max(result.maxDeltaE, result.deltaE[i]);
    }
    result.meanDeltaE = total / kPatches;
    result.ok = true;
    return result;
}
