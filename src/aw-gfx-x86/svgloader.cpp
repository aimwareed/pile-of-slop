#include "svgloader.hpp"

#include <limits>

#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>
#define NSVG_USE_SSE2
#endif

// NanoSVG upstream 5ed2222a7488849b9c5aca65be9857b470be5f76.
// This version has the fill/stroke rendering order and ten named colors used in svgloader.obj.
#define NANOSVG_IMPLEMENTATION
#include "nanosvg/nanosvg.h"
#define NANOSVGRAST_IMPLEMENTATION
#include "nanosvg/nanosvgrast.h"

namespace aw::gfx {

SVGLoader::~SVGLoader() {
    nsvgDeleteRasterizer(m_rasterizer);
    nsvgDelete(m_image);
}

bool SVGLoader::GetImageSize(float* outWidth, float* outHeight) {
    if (!m_image || !outWidth || !outHeight) {
        return false;
    }
    *outWidth = m_image->width;
    *outHeight = m_image->height;
    return true;
}

bool SVGLoader::LoadFromBuffer(char* svgXml) {
    nsvgDelete(m_image);
    m_image = svgXml ? nsvgParse(svgXml, "px", 96.0f) : nullptr;
    return m_image != nullptr;
}

bool SVGLoader::Rasterize(unsigned char* dstRgba, unsigned int width, unsigned int height, float scale) {
    if (!m_image || !dstRgba) return false;
    if (width == 0 || height == 0) return true;
    constexpr unsigned int maxInt = std::numeric_limits<int>::max();
    if (width > maxInt / 4 || height > maxInt / (4 * width)) return false;

    if (!m_rasterizer) {
        m_rasterizer = nsvgCreateRasterizer();
        if (!m_rasterizer) return false;
    }
    nsvgRasterize(m_rasterizer, m_image, 0.0f, 0.0f, scale, dstRgba, width, height, 4 * width);
    return true;
}

} // namespace aw::gfx
