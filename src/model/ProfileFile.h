// ProfileFile: a camera profile as JSON, inside a recipe or on its own as a .pxprofile
// file, to apply to other photos taken in the same light.

#pragma once

#include "engine/CameraProfile.h"

#include <QJsonObject>
#include <QString>

namespace ProfileFile {

QJsonObject toJson(const CameraProfile &profile);
bool fromJson(const QJsonObject &json, CameraProfile &out);

bool save(const CameraProfile &profile, const QString &path, QString *error);
bool load(const QString &path, CameraProfile &out, QString *error);

constexpr const char *kSuffix = "pxprofile";

} // namespace ProfileFile
