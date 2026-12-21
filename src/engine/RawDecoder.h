// RawDecoder: reads a camera raw file (Nikon NEF, and the others LibRaw knows) into
// camera colours, along with the camera's own profile for them.
//
// LibRaw does the demosaicing (filling in the two colours each sensor pixel does not
// see). PX does the rest itself, in develop() (engine/CameraProfile.h): white balance,
// then a matrix into linear ProPhoto RGB, so a profile from a ColorChecker shot can
// take the place of the camera's own.

#pragma once

#include "engine/CameraProfile.h"
#include "engine/Image.h"

#include <QString>

struct RawImage {
    Image camera;                 // linear camera RGB, 0..1, where 1 is the sensor's maximum
    CameraProfile cameraProfile;  // the white balance as shot and LibRaw's matrix
};

namespace RawDecoder {

// True if the file name has a raw extension (.nef, .nrw, .cr2, .arw, .dng, ...).
bool isRawFile(const QString &path);

// Decodes the file into `out`. Returns false and sets *error if it cannot.
bool decode(const QString &path, RawImage &out, QString *error);

} // namespace RawDecoder
