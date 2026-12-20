// ImageFile: opens any file PX can start from, as a working Image.
//
// Raw files go to LibRaw and TIFF files to PX's own reader, both in the engine; JPEG
// is read by Qt, which is why this lives in the render layer (Qt's image reading is
// part of QtGui).

#pragma once

#include <QString>

class Image;

namespace ImageFile {

// The filter for an Open dialog, such as "Photos (*.nef *.tif ...)".
QString openFilter();

bool load(const QString &path, Image &out, QString *error);

} // namespace ImageFile
