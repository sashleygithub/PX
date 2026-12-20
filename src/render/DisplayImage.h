// DisplayImage: turns a working Image into a QImage the screen can draw.
//
// Provisional: this treats the linear ProPhoto pixels as linear sRGB and only applies
// the sRGB curve, so colours are too dull. Phase 1 replaces it with a Little CMS
// transform from ProPhoto to the display's own profile.

#pragma once

#include <QImage>

class Image;   // a forward declaration, as in C: the header needs only the name

QImage toDisplayImage(const Image &image);
