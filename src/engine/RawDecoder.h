// RawDecoder: reads a camera raw file (Nikon NEF, and the others LibRaw knows) into a
// working Image, linear ProPhoto RGB.
//
// For now LibRaw does all of it: demosaicing, the camera's white balance and its
// built-in colour matrix. Phase 2 replaces the matrix with one fitted to a ColorChecker
// shot.

#pragma once

#include <QString>

class Image;

namespace RawDecoder {

// True if the file name has a raw extension (.nef, .nrw, .cr2, .arw, .dng, ...).
bool isRawFile(const QString &path);

// Decodes the file into `out`. Returns false and sets *error if it cannot.
bool decode(const QString &path, Image &out, QString *error);

} // namespace RawDecoder
