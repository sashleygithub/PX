#include "render/DisplayImage.h"

#include "engine/ColorManagement.h"
#include "engine/ColorMath.h"
#include "engine/Image.h"

#include <lcms2.h>

#include <algorithm>
#include <thread>
#include <vector>

QImage toDisplayImage(const Image &image, const QByteArray &displayProfile)
{
    QImage out(image.width(), image.height(), QImage::Format_RGBX8888);
    if (image.isNull())
        return out;
    out.fill(Qt::white);   // sets the unused fourth byte, which Little CMS leaves alone

    const QByteArray workingBytes = ColorManagement::linearProPhotoProfile();
    cmsHPROFILE working = cmsOpenProfileFromMem(workingBytes.constData(),
                                                cmsUInt32Number(workingBytes.size()));
    cmsHPROFILE display = displayProfile.isEmpty()
                              ? nullptr
                              : cmsOpenProfileFromMem(displayProfile.constData(),
                                                      cmsUInt32Number(displayProfile.size()));
    if (!display || cmsGetColorSpace(display) != cmsSigRgbData) {   // unusable: use sRGB
        if (display)
            cmsCloseProfile(display);
        display = cmsCreate_sRGBProfile();
    }
    // Relative colorimetric with black point compensation, as Photoshop shows images.
    // NOCACHE lets several threads share one transform.
    cmsHTRANSFORM transform = cmsCreateTransform(
        working, TYPE_RGB_FLT, display, TYPE_RGBA_8, INTENT_RELATIVE_COLORIMETRIC,
        cmsFLAGS_BLACKPOINTCOMPENSATION | cmsFLAGS_NOCACHE);
    cmsCloseProfile(working);
    cmsCloseProfile(display);
    if (!transform)
        return out;

    // A 45-megapixel image takes a moment, so the rows are shared among the processor's
    // cores. std::thread starts a function on its own thread, like pthread_create;
    // join() waits for it, like pthread_join.
    const int threads = std::clamp(int(std::thread::hardware_concurrency()), 1, 16);
    const int band = (image.height() + threads - 1) / threads;
    std::vector<std::thread> workers;
    for (int t = 0; t < threads; ++t) {
        const int first = t * band;
        const int last = std::min(image.height(), first + band);
        workers.emplace_back([&, first, last] {
            for (int y = first; y < last; ++y)
                cmsDoTransform(transform, image.row(y), out.scanLine(y),
                               cmsUInt32Number(image.width()));
        });
    }
    for (std::thread &worker : workers)
        worker.join();
    cmsDeleteTransform(transform);
    return out;
}

QColor labToDisplayColor(double L, double a, double b, const QByteArray &displayProfile)
{
    using namespace ColorMath;
    const Vec3 rgb = apply(xyzToProphoto(), labToXyz(Vec3{{L, a, b}}));
    Image pixel(1, 1);
    pixel.fill(float(rgb.v[0]), float(rgb.v[1]), float(rgb.v[2]));
    return QColor(toDisplayImage(pixel, displayProfile).pixel(0, 0));
}
