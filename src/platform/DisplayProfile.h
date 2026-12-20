// DisplayProfile: the ICC profile of the display a window is on.
//
// Each system keeps it in its own way, so each has its own file here:
// DisplayProfile_mac.mm on the Mac; DisplayProfile.cpp elsewhere, which for now returns
// nothing, meaning sRGB.

#pragma once

#include <QByteArray>

class QWidget;

// The profile of the display that `widget`'s window is on, or an empty array if it
// cannot be found.
QByteArray displayProfile(QWidget *widget);
