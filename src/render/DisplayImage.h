// DisplayImage: turns a working Image into a QImage the screen can draw, through the
// display's own ICC profile, so colours on screen match Photoshop's.
//
// The pixels are converted from linear ProPhoto to the display's colour space here,
// so the QImage must be drawn as it is, with no further colour conversion.

#pragma once

#include <QByteArray>
#include <QColor>
#include <QImage>

class Image;   // a forward declaration, as in C: the header needs only the name

// `displayProfile` is the display's ICC profile; empty means sRGB. Values brighter than
// white are clipped. The result is Format_RGBX8888 (r g b and an unused byte).
QImage toDisplayImage(const Image &image, const QByteArray &displayProfile = QByteArray());

// One Lab colour (D50), as the display shows it: for swatches.
QColor labToDisplayColor(double L, double a, double b, const QByteArray &displayProfile);
