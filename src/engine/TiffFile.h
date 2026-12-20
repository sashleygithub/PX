// TiffFile: PX's own reader and writer for the TIFF files it needs, so that PX does
// not depend on libtiff.
//
// Writing: 16-bit RGB in ProPhoto RGB (the 1.8 curve), uncompressed, with the ProPhoto
// ICC profile embedded, which Photoshop and Lightroom open as they would their own.
// Reading: uncompressed 8- or 16-bit RGB, with or without an alpha channel, converted
// through its embedded profile (sRGB if it has none). That covers PX's own exports and
// Photoshop's TIFFs saved with "Image Compression: None"; LZW and ZIP are not read yet.

#pragma once

#include <QString>

class Image;

namespace TiffFile {

bool write16(const Image &image, const QString &path, QString *error);
bool read(const QString &path, Image &out, QString *error);

} // namespace TiffFile
