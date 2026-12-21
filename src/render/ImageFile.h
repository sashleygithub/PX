// ImageFile: opens any file PX can start from, and turns it into a working Image.
//
// Raw files go to LibRaw and TIFF files to PX's own reader, both in the engine; JPEG
// is read by Qt, which is why this lives in the render layer (Qt's image reading is
// part of QtGui).

#pragma once

#include "engine/Image.h"
#include "engine/RawDecoder.h"

#include <QString>

class Recipe;

// A file as opened: a raw file's camera colours, or another file's working pixels.
struct SourceImage {
    bool isRaw = false;
    RawImage raw;    // if isRaw
    Image image;     // if not
};

namespace ImageFile {

// The filter for an Open dialog, such as "Photos (*.nef *.tif ...)".
QString openFilter();

bool load(const QString &path, SourceImage &out, QString *error);

// The working image, linear ProPhoto: a raw file developed through the recipe's
// calibrated profile, or the camera's own if it has none or `cameraProfileOnly` is set
// (for comparing the two); any other file as it is.
void workingImage(const SourceImage &source, const Recipe &recipe, bool cameraProfileOnly,
                  Image &out);

} // namespace ImageFile
