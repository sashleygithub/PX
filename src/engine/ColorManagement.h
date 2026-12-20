// ColorManagement: ICC profiles and conversions into PX's working space, through
// Little CMS.
//
// PX works in linear ProPhoto RGB. Pixels arrive in other spaces (a JPEG in sRGB, a
// TIFF with its own embedded profile), and leave in others (a ProPhoto TIFF with the
// standard 1.8 curve, the screen's own profile). An ICC profile is a block of bytes,
// kept here in a QByteArray, Qt's growable byte buffer (like NSData).

#pragma once

#include <QByteArray>
#include <QString>

class Image;

namespace ColorManagement {

// ICC profiles PX makes for itself.
QByteArray linearProPhotoProfile();   // the working space: ProPhoto primaries, gamma 1
QByteArray proPhotoProfile();         // ProPhoto RGB (ROMM), the 1.8 curve, as Photoshop's
QByteArray srgbProfile();

// Converts 8- or 16-bit RGB pixels (r g b, interleaved, native byte order) in the
// colour space of `icc` (sRGB if empty) into `out`, linear ProPhoto. `bytesPerLine` is
// the distance from one row to the next. Returns false and sets *error if the profile
// cannot be used (for instance a CMYK or grayscale one).
bool toWorking(const void *pixels, int width, int height, qsizetype bytesPerLine,
               int bitsPerSample, const QByteArray &icc, Image &out, QString *error);

} // namespace ColorManagement
