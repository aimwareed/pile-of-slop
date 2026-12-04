#include "colorimageview.hpp"

namespace aw::gfx {

ColorImageView::ColorImageView(unsigned char* data, int width, int height)
    : m_data(data), m_width(width), m_height(height) {}

void ColorImageView::Downscale2x(ColorImageView* src, ColorImageView* dst) {
    for (int x = 0; x < dst->m_width; ++x) {
        for (int y = 0; y < dst->m_height; ++y) {
            ColorF accum(0.0f, 0.0f, 0.0f, 0.0f);
            for (int sx = 0; sx < 2; ++sx) {
                for (int sy = 0; sy < 2; ++sy) {
                    const Color* sample = src->GetPixel(2 * x + sx, 2 * y + sy, false);
                    accum += sample->ToColorF();
                }
            }
            accum *= 0.25f;
            *dst->GetPixel(x, y, false) = accum.ToColor();
        }
    }
}

Color* ColorImageView::GetPixel(int x, int y, bool boundsCheck) {
    if (boundsCheck && (x < 0 || y < 0 || x >= m_width || y >= m_height)) {
        return nullptr;
    }
    return reinterpret_cast<Color*>(m_data) + (x + y * m_width);
}

} // namespace aw::gfx
