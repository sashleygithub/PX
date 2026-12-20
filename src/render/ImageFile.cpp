#include "render/ImageFile.h"

#include "engine/ColorManagement.h"
#include "engine/Image.h"
#include "engine/RawDecoder.h"
#include "engine/TiffFile.h"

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

bool load(const QString &path, Image &out, QString *error)
{
    if (RawDecoder::isRawFile(path))
        return RawDecoder::decode(path, out, error);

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

} // namespace ImageFile
