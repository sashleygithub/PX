#include "render/DisplayImage.h"

#include "engine/ColorMath.h"
#include "engine/Image.h"

#include <algorithm>
#include <cmath>

QImage toDisplayImage(const Image &image)
{
    QImage out(image.width(), image.height(), QImage::Format_RGB888);
    for (int y = 0; y < image.height(); ++y) {
        const float *in = image.row(y);
        uchar *dst = out.scanLine(y);
        for (int i = 0; i < image.width() * Image::kChannels; ++i) {
            const float v = std::clamp(ColorMath::srgbEncode(in[i]), 0.0f, 1.0f);
            dst[i] = uchar(std::lround(v * 255.0f));
        }
    }
    return out;
}
