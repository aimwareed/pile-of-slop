#include "jpegloader.hpp"
#include "jpeg_decoder.h"
#include "../aw-core-x86/memhook.hpp"

#include <cstring>
#include <memory>

namespace aw::gfx {

bool JPEGLoader::LoadFromBuffer(const unsigned char* buffer, unsigned int size) {
    auto decoder = std::make_unique<Jpeg::Decoder>(buffer, static_cast<int>(size));
    if (decoder->GetResult() != Jpeg::Decoder::OK) {
        return false;
    }

    width = static_cast<unsigned int>(decoder->GetWidth());
    height = static_cast<unsigned int>(decoder->GetHeight());
    const unsigned int count = width * height;
    pixels.resize(static_cast<size_t>(count) * 4u, 0);

    if (!decoder->IsColor()) {
        const unsigned char* gray = decoder->GetImage();
        for (unsigned int i = 0; i < count; ++i) {
            pixels[4u * i + 0] = gray[i];
            pixels[4u * i + 1] = gray[i];
            pixels[4u * i + 2] = gray[i];
            pixels[4u * i + 3] = 255;
        }
    } else {
        const unsigned char* rgb = decoder->GetImage();
        for (unsigned int i = 0; i < count; ++i) {
            pixels[4u * i + 0] = rgb[3u * i + 0];
            pixels[4u * i + 1] = rgb[3u * i + 1];
            pixels[4u * i + 2] = rgb[3u * i + 2];
            pixels[4u * i + 3] = 255;
        }
    }
    return true;
}

} // namespace aw::gfx
