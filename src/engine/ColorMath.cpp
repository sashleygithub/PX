#include "engine/ColorMath.h"

#include <cmath>

namespace ColorMath {

float srgbEncode(float v)
{
    if (v <= 0.0031308f)
        return 12.92f * v;
    return 1.055f * std::pow(v, 1.0f / 2.4f) - 0.055f;
}

float srgbDecode(float v)
{
    if (v <= 0.04045f)
        return v / 12.92f;
    return std::pow((v + 0.055f) / 1.055f, 2.4f);
}

// ROMM RGB: a straight line near black, then a gamma of 1.8.
float prophotoEncode(float v)
{
    if (v < 1.0f / 512.0f)
        return 16.0f * v;
    return std::pow(v, 1.0f / 1.8f);
}

float prophotoDecode(float v)
{
    if (v < 16.0f / 512.0f)
        return v / 16.0f;
    return std::pow(v, 1.8f);
}

} // namespace ColorMath
