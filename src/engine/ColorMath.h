// ColorMath: small colour formulas used throughout PX.
//
// C++ idiom: a namespace groups functions under one prefix, as a C library would name
// them colormath_srgbEncode; here they are called ColorMath::srgbEncode.

#pragma once

namespace ColorMath {

// The sRGB transfer curve (IEC 61966-2-1): linear light 0..1 to the encoded value 0..1
// that sRGB files and most screens expect, and back.
float srgbEncode(float linear);
float srgbDecode(float encoded);

// The ProPhoto RGB (ROMM) transfer curve, for 16-bit ProPhoto files.
float prophotoEncode(float linear);
float prophotoDecode(float encoded);

} // namespace ColorMath
