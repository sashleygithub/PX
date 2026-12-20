// Image: a picture in memory as PX processes it.
//
// Three channels (red, green, blue), 32-bit float, linear light, in linear ProPhoto
// RGB. Linear light means a value twice as large is twice as much light; 0 is black and
// 1 is the scene's white, though values may go above 1 until the white point is set.
// The pixels are interleaved, row by row: r g b r g b ..., as in a C array
// float pixels[height][width][3].

#pragma once   // like #import in Objective-C: include this header only once

#include <cstddef>
#include <vector>

class Image
{
public:
    // C++ idiom: a constructor is the init method. `= default` asks the compiler to write
    // the obvious one, which makes an empty image (0 by 0).
    Image() = default;
    Image(int width, int height);          // every pixel black

    int width() const { return m_width; }  // `const`: this method does not change the image
    int height() const { return m_height; }
    bool isNull() const { return m_width == 0 || m_height == 0; }

    // The three floats of pixel (x, y), or the first pixel of row y. No bounds check, as
    // with a C array: the caller keeps x and y inside the image.
    float *pixel(int x, int y) { return m_data.data() + index(x, y); }
    const float *pixel(int x, int y) const { return m_data.data() + index(x, y); }
    float *row(int y) { return pixel(0, y); }
    const float *row(int y) const { return pixel(0, y); }

    void fill(float r, float g, float b);

    static constexpr int kChannels = 3;

private:
    std::size_t index(int x, int y) const
    {
        return (std::size_t(y) * std::size_t(m_width) + std::size_t(x)) * kChannels;
    }

    int m_width = 0;
    int m_height = 0;
    // std::vector is a growable C array that frees itself: no malloc or free. A 45
    // megapixel photo takes 45M x 3 x 4 bytes, about 540 MB, here.
    std::vector<float> m_data;
};
