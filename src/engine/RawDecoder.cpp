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

bool decode(const QString &path, Image &out, QString *error)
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
    params.output_color = 4;        // ProPhoto RGB primaries
    params.gamm[0] = 1.0;           // linear light: no transfer curve
    params.gamm[1] = 1.0;
    params.output_bps = 16;
    params.no_auto_bright = 1;      // keep the exposure as shot
    params.use_camera_wb = 1;       // the white balance the camera recorded
    params.user_qual = 3;           // AHD demosaicing
    params.highlight = 0;           // clip blown highlights to white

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
    out = Image(processed->width, processed->height);
    const auto *in = reinterpret_cast<const unsigned short *>(processed->data);
    const std::size_t count = std::size_t(processed->width) * processed->height * Image::kChannels;
    float *dst = out.row(0);
    for (std::size_t i = 0; i < count; ++i)
        dst[i] = in[i] * (1.0f / 65535.0f);
    LibRaw::dcraw_clear_mem(processed);
    return true;
}

} // namespace RawDecoder
