// CameraProfile: how PX turns a raw file's camera colours into linear ProPhoto RGB.
//
// Two steps: white balance, a multiplier for each of the camera's red, green and blue
// (green is 1), then a 3x3 matrix from the balanced camera colours to ProPhoto. The
// camera's own profile comes from the raw file (its white balance as shot and LibRaw's
// matrix for the camera); a calibrated one is fitted to a ColorChecker shot.

#pragma once

#include "engine/ColorChecker.h"
#include "engine/ColorMath.h"

#include <QString>

class Image;

struct CameraProfile {
    QString camera;                  // the camera it was made for, "Nikon D5600"
    double whiteBalance[3] = {1.0, 1.0, 1.0};
    ColorMath::Matrix3 matrix = ColorMath::identity();
};

// Camera colours (as RawDecoder gives them) to linear ProPhoto, through `profile`.
// Pixels where any channel reached the sensor's maximum come out white, not pink.
void develop(const Image &camera, const CameraProfile &profile, Image &out);

// What fitting a profile to a ColorChecker shot gives, with how well it fits.
struct ProfileFit {
    CameraProfile profile;
    ColorMath::Vec3 resultLab[ColorChecker::kPatches];   // each patch, through the profile
    double deltaE[ColorChecker::kPatches];               // and its CIEDE2000 error
    double meanDeltaE = 0.0;
    double maxDeltaE = 0.0;
    bool ok = false;
    QString problem;                                     // if not ok, why
};

// Fits white balance to the gray patches, then the matrix to all patches by least
// squares, keeping neutrals neutral. `samples` are the camera colours of the patches.
ProfileFit fitProfile(const ColorChecker::Sample samples[ColorChecker::kPatches],
                      const QString &camera);

// How well a given profile renders the patches: for comparing the camera's own profile
// with a fitted one. Exposure is matched on the gray patches first.
ProfileFit evaluateProfile(const ColorChecker::Sample samples[ColorChecker::kPatches],
                           const CameraProfile &profile);
