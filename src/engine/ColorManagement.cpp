#include "engine/ColorManagement.h"

#include "engine/Image.h"

#include <lcms2.h>

#include <algorithm>
#include <thread>
#include <vector>

namespace ColorManagement {

// Little CMS is a C library: its profiles and transforms are opaque handles that must
// be closed, as with fopen and fclose. Each function here closes what it opens.

// ProPhoto RGB's primaries and white (D50), as chromaticities x, y and luminance Y.
static cmsHPROFILE createProPhoto(cmsToneCurve *curve)
{
    const cmsCIExyYTRIPLE primaries = {
        {0.7347, 0.2653, 1.0},   // red
        {0.1596, 0.8404, 1.0},   // green
        {0.0366, 0.0001, 1.0},   // blue
    };
    cmsToneCurve *curves[3] = {curve, curve, curve};
    cmsHPROFILE profile = cmsCreateRGBProfile(cmsD50_xyY(), &primaries, curves);
    cmsFreeToneCurve(curve);
    return profile;
}

static QByteArray save(cmsHPROFILE profile, const char *description)
{
    cmsMLU *mlu = cmsMLUalloc(nullptr, 1);
    cmsMLUsetASCII(mlu, "en", "US", description);
    cmsWriteTag(profile, cmsSigProfileDescriptionTag, mlu);
    cmsMLUfree(mlu);

    cmsUInt32Number size = 0;
    cmsSaveProfileToMem(profile, nullptr, &size);   // first call: ask the size
    QByteArray bytes(qsizetype(size), '\0');
    cmsSaveProfileToMem(profile, bytes.data(), &size);
    cmsCloseProfile(profile);
    return bytes;
}

QByteArray linearProPhotoProfile()
{
    return save(createProPhoto(cmsBuildGamma(nullptr, 1.0)), "Linear ProPhoto RGB (PX)");
}

QByteArray proPhotoProfile()
{
    // ROMM's curve: v / 16 below 16/512, else v^1.8. In Little CMS's parametric curve
    // type 4, Y = (aX + b)^g above d, and cX below: g 1.8, a 1, b 0, c 1/16, d 1/32.
    const double params[5] = {1.8, 1.0, 0.0, 1.0 / 16.0, 1.0 / 32.0};
    return save(createProPhoto(cmsBuildParametricToneCurve(nullptr, 4, params)),
                "ProPhoto RGB (PX)");
}

QByteArray srgbProfile()
{
    return save(cmsCreate_sRGBProfile(), "sRGB IEC61966-2.1 (PX)");
}

bool toWorking(const void *pixels, int width, int height, qsizetype bytesPerLine,
               int bitsPerSample, const QByteArray &icc, Image &out, QString *error)
{
    cmsHPROFILE source = icc.isEmpty()
                             ? cmsCreate_sRGBProfile()
                             : cmsOpenProfileFromMem(icc.constData(), cmsUInt32Number(icc.size()));
    if (!source) {
        if (error)
            *error = QStringLiteral("The file's colour profile cannot be read.");
        return false;
    }
    if (cmsGetColorSpace(source) != cmsSigRgbData) {
        cmsCloseProfile(source);
        if (error)
            *error = QStringLiteral("The file's colour profile is not an RGB profile.");
        return false;
    }

    const QByteArray workingBytes = linearProPhotoProfile();
    cmsHPROFILE working = cmsOpenProfileFromMem(workingBytes.constData(),
                                                cmsUInt32Number(workingBytes.size()));
    const cmsUInt32Number inFormat = bitsPerSample == 16 ? TYPE_RGB_16 : TYPE_RGB_8;
    // Relative colorimetric: colours inside both spaces are kept exactly; the working
    // space is so wide that nothing from a file falls outside it.
    // NOCACHE lets several threads share one transform.
    cmsHTRANSFORM transform = cmsCreateTransform(source, inFormat, working, TYPE_RGB_FLT,
                                                 INTENT_RELATIVE_COLORIMETRIC, cmsFLAGS_NOCACHE);
    cmsCloseProfile(source);
    cmsCloseProfile(working);
    if (!transform) {
        if (error)
            *error = QStringLiteral("The file's colour profile cannot be used.");
        return false;
    }

    out = Image(width, height);
    const auto *bytes = static_cast<const unsigned char *>(pixels);   // a C cast, spelled out
    // The rows are shared among the processor's cores; see render/DisplayImage.cpp.
    const int threads = std::clamp(int(std::thread::hardware_concurrency()), 1, 16);
    const int band = (height + threads - 1) / threads;
    std::vector<std::thread> workers;
    for (int t = 0; t < threads; ++t) {
        const int first = t * band;
        const int last = std::min(height, first + band);
        workers.emplace_back([&, first, last] {
            for (int y = first; y < last; ++y)
                cmsDoTransform(transform, bytes + y * bytesPerLine, out.row(y),
                               cmsUInt32Number(width));
        });
    }
    for (std::thread &worker : workers)
        worker.join();
    cmsDeleteTransform(transform);
    return true;
}

} // namespace ColorManagement
