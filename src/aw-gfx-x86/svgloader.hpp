#pragma once

struct NSVGimage;
struct NSVGrasterizer;

namespace aw::gfx {

class SVGLoader {
public:
    SVGLoader() = default;
    SVGLoader(const SVGLoader&) = delete;
    SVGLoader& operator=(const SVGLoader&) = delete;
    ~SVGLoader();

    bool GetImageSize(float* outWidth, float* outHeight);
    bool LoadFromBuffer(char* svgXml);
    bool Rasterize(unsigned char* dstRgba, unsigned int width, unsigned int height, float scale);

private:
    NSVGimage* m_image = nullptr;
    NSVGrasterizer* m_rasterizer = nullptr;
};

} // namespace aw::gfx
