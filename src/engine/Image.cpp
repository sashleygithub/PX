#include "engine/Image.h"

#include <algorithm>

Image::Image(int width, int height)
    // The member initializer list: fields are set here, before the body runs.
    : m_width(std::max(width, 0)),
      m_height(std::max(height, 0)),
      m_data(std::size_t(m_width) * std::size_t(m_height) * kChannels, 0.0f)
{
}

void Image::fill(float r, float g, float b)
{
    for (std::size_t i = 0; i < m_data.size(); i += kChannels) {
        m_data[i] = r;
        m_data[i + 1] = g;
        m_data[i + 2] = b;
    }
}
