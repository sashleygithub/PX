#include "render/ImageFile.h"

#include "engine/ColorManagement.h"
#include "engine/Image.h"
#include "engine/RawDecoder.h"
#include "engine/TiffFile.h"
#include "model/Recipe.h"

#include <QColorSpace>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>

namespace ImageFile {

QString openFilter()
{
    return QStringLiteral("Photos (*.nef *.NEF *.nrw *.dng *.tif *.tiff *.jpg *.jpeg);;"
                          "All files (*)");
}

bool load(const QString &path, SourceImage &source, QString *error)
{
    source = SourceImage();
    if (RawDecoder::isRawFile(path)) {
        source.isRaw = true;
        return RawDecoder::decode(path, source.raw, error);
    }
    Image &out = source.image;
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix == "tif" || suffix == "tiff")
        return TiffFile::read(path, out, error);

    QImageReader reader(path);
    reader.setAutoTransform(true);   // turn it upright, as its EXIF orientation says
    QImage image = reader.read();
    if (image.isNull()) {
        if (error)
            *error = reader.errorString();
        return false;
    }
    // The file's own profile, if it has one; an empty one means sRGB.
    const QByteArray icc = image.colorSpace().iccProfile();
    image = image.convertToFormat(QImage::Format_RGB888);   // r g b bytes; no colour change
    return ColorManagement::toWorking(image.constBits(), image.width(), image.height(),
                                      image.bytesPerLine(), 8, icc, out, error);
}

void workingImage(const SourceImage &source, const Recipe &recipe, bool cameraProfileOnly,
                  Image &out)
{
    if (!source.isRaw) {
        out = source.image;
        return;
    }
    const bool calibrated = recipe.hasProfile && !cameraProfileOnly;
    develop(source.raw.camera, calibrated ? recipe.profile : source.raw.cameraProfile, out);
}

} // namespace ImageFile
