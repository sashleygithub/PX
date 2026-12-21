#include "engine/RawDecoder.h"

#include "engine/Image.h"

#include <QFile>
#include <QFileInfo>
#include <QStringList>

#include <libraw/libraw.h>

#include <memory>

namespace RawDecoder {

bool isRawFile(const QString &path)
{
    static const QStringList extensions = {"nef", "nrw", "cr2", "cr3", "arw", "raf",
                                           "orf", "rw2", "pef", "dng"};
    return extensions.contains(QFileInfo(path).suffix().toLower());
}

static bool fail(QString *error, const QString &message)
{
    if (error)
        *error = message;
    return false;
}

bool decode(const QString &path, RawImage &out, QString *error)
{
    // Read the whole file first: Qt opens file names with any characters on every
    // system, which LibRaw's own open_file does not on Windows.
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return fail(error, file.errorString());
    const QByteArray data = file.readAll();

    // A LibRaw object is large, so it goes on the heap. std::unique_ptr is a pointer
    // that deletes its object when it goes out of scope, so no path below can leak it.
    auto raw = std::make_unique<LibRaw>();
    libraw_output_params_t &params = raw->imgdata.params;   // a reference: another name for it
    params.output_color = 0;        // the camera's own colours: no matrix
    params.gamm[0] = 1.0;           // linear light: no transfer curve
    params.gamm[1] = 1.0;
    params.output_bps = 16;
    params.no_auto_bright = 1;      // keep the exposure as shot
    for (float &m : params.user_mul)   // no white balance: PX applies it in develop()
        m = 1.0f;
    params.user_qual = 3;           // AHD demosaicing
    params.highlight = 0;           // clip blown highlights

    int result = raw->open_buffer(data.constData(), size_t(data.size()));
    if (result == LIBRAW_SUCCESS)
        result = raw->unpack();
    if (result == LIBRAW_SUCCESS)
        result = raw->dcraw_process();
    if (result != LIBRAW_SUCCESS)
        return fail(error, QString::fromUtf8(libraw_strerror(result)));

    libraw_processed_image_t *processed = raw->dcraw_make_mem_image(&result);
    if (!processed)
        return fail(error, QString::fromUtf8(libraw_strerror(result)));
    if (processed->type != LIBRAW_IMAGE_BITMAP || processed->colors != 3 || processed->bits != 16) {
        LibRaw::dcraw_clear_mem(processed);
        return fail(error, QStringLiteral("LibRaw returned an unexpected image layout."));
    }

    // 16-bit linear values, 0..65535, become floats 0..1. The image is already turned
    // upright, as the camera recorded.
    out.camera = Image(processed->width, processed->height);
    const auto *in = reinterpret_cast<const unsigned short *>(processed->data);
    const std::size_t count = std::size_t(processed->width) * processed->height * Image::kChannels;
    float *dst = out.camera.row(0);
    for (std::size_t i = 0; i < count; ++i)
        dst[i] = in[i] * (1.0f / 65535.0f);
    LibRaw::dcraw_clear_mem(processed);

    // The camera's own profile. Its white balance is the one recorded as shot, with
    // green 1. LibRaw's matrix for the camera (rgb_cam) goes from balanced camera colours
    // to linear sRGB; one more matrix takes it on to ProPhoto.
    const libraw_colordata_t &color = raw->imgdata.color;
    const float *mul = color.cam_mul[0] > 0.0f && color.cam_mul[1] > 0.0f ? color.cam_mul
                                                                           : color.pre_mul;
    CameraProfile &profile = out.cameraProfile;
    profile.camera = QString::fromUtf8(raw->imgdata.idata.make) + ' '
                     + QString::fromUtf8(raw->imgdata.idata.model);
    for (int c = 0; c < 3; ++c)
        profile.whiteBalance[c] = mul[c] / mul[1];
    ColorMath::Matrix3 toSrgb;
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            toSrgb.m[r][c] = color.rgb_cam[r][c];
    profile.matrix = ColorMath::multiply(ColorMath::srgbToProphoto(), toSrgb);
    return true;
}

} // namespace RawDecoder
