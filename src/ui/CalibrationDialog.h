// CalibrationDialog: the result of calibrating from a ColorChecker shot. A table of
// the 24 patches shows each one as the card is and as the profile renders it, with the
// difference (CIEDE2000); the photographer then saves the profile, applies it, or both.

#pragma once

#include "engine/CameraProfile.h"

#include <QDialog>

class CalibrationDialog : public QDialog
{
    Q_OBJECT

public:
    // `fit` is the fitted profile; `camera` is the camera's own profile measured on the
    // same patches, for comparison. `suggestedPath` is where Save Profile first looks.
    CalibrationDialog(const ProfileFit &fit, const ProfileFit &camera,
                      const ColorChecker::Sample samples[ColorChecker::kPatches],
                      const QByteArray &displayProfile, const QString &suggestedPath,
                      QWidget *parent = nullptr);

    QString savedPath() const { return m_savedPath; }   // empty if not saved

private:
    void saveProfile();

    ProfileFit m_fit;
    QString m_suggestedPath;
    QString m_savedPath;
};
