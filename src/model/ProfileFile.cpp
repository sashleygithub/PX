#include "model/ProfileFile.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>

namespace ProfileFile {

QJsonObject toJson(const CameraProfile &profile)
{
    QJsonObject json;
    json["camera"] = profile.camera;
    json["whiteBalance"] = QJsonArray{profile.whiteBalance[0], profile.whiteBalance[1],
                                      profile.whiteBalance[2]};
    QJsonArray matrix;
    for (int r = 0; r < 3; ++r)
        matrix.append(QJsonArray{profile.matrix.m[r][0], profile.matrix.m[r][1],
                                 profile.matrix.m[r][2]});
    json["matrix"] = matrix;   // rows: balanced camera RGB to linear ProPhoto RGB
    return json;
}

bool fromJson(const QJsonObject &json, CameraProfile &out)
{
    const QJsonArray wb = json["whiteBalance"].toArray();
    const QJsonArray matrix = json["matrix"].toArray();
    if (wb.size() != 3 || matrix.size() != 3)
        return false;
    CameraProfile profile;
    profile.camera = json["camera"].toString();
    for (int c = 0; c < 3; ++c) {
        profile.whiteBalance[c] = wb[c].toDouble();
        if (profile.whiteBalance[c] <= 0.0)
            return false;
    }
    for (int r = 0; r < 3; ++r) {
        const QJsonArray row = matrix[r].toArray();
        if (row.size() != 3)
            return false;
        for (int c = 0; c < 3; ++c)
            profile.matrix.m[r][c] = row[c].toDouble();
    }
    out = profile;
    return true;
}

bool save(const CameraProfile &profile, const QString &path, QString *error)
{
    QJsonObject json = toJson(profile);
    json["format"] = "PX camera profile";
    json["version"] = 1;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    file.write(QJsonDocument(json).toJson());
    if (!file.commit()) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
}

bool load(const QString &path, CameraProfile &out, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }
    const QJsonObject json = QJsonDocument::fromJson(file.readAll()).object();
    if (json["format"].toString() != "PX camera profile" || !fromJson(json, out)) {
        if (error)
            *error = QStringLiteral("This is not a PX camera profile.");
        return false;
    }
    return true;
}

} // namespace ProfileFile
