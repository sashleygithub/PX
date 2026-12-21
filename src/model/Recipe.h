// Recipe: a PX document's list of steps over the untouched raw file.
//
// For now it holds the source file and, for a raw file, the camera profile made from a
// ColorChecker shot, if one has been applied; tone and colour adjustments, masks and
// retouching join it phase by phase. It is saved as JSON inside the .px file.

#pragma once

#include "engine/CameraProfile.h"

#include <QJsonObject>
#include <QString>

class Recipe
{
public:
    QString sourcePath;   // the raw (or TIFF, JPEG) file the recipe applies to

    // The calibrated profile, in place of the camera's own. Raw files only.
    bool hasProfile = false;
    CameraProfile profile;
    QString profileName;  // where it came from: the card shot or .pxprofile file

    QJsonObject toJson() const;
    // C++ idiom: a static method belongs to the class, not to one object, like a +
    // class method in Objective-C: Recipe::fromJson(json).
    static Recipe fromJson(const QJsonObject &json);

    // The version of the recipe format, written into every file so a later PX can read
    // an older one.
    static constexpr int kFormatVersion = 1;
};
