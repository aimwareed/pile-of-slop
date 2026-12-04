#include "lib_common.hpp"
#include "../aw-gfx-x86/jpegloader.hpp"
#include "../aw-gfx-x86/pngloader.hpp"
#include "../aw-gfx-x86/svgloader.hpp"
#include <climits>

namespace aw::lua {
void LibCommon::Init(Context* owner) {
    LibraryBase::Init(owner);
    timer.Start(PerfTimer::GetCounter());
    BeginTable("common");
    AddCFunction("Time", BindThunk<&LibCommon::Time>);
    AddCFunction("DecodePNG", BindThunk<&LibCommon::DecodePNG>);
    AddCFunction("DecodeJPEG", BindThunk<&LibCommon::DecodeJPEG>);
    AddCFunction("RasterizeSVG", BindThunk<&LibCommon::RasterizeSVG>);
    EndTable();
}

namespace {
void pushImage(State& state, const std::vector<unsigned char>& pixels, int width, int height) {
    state.Push(pixels);
    state.PushInteger(width);
    state.PushInteger(height);
}

template<class Loader>
void decode(State& state) {
    if (state.GetArgCount() < 1) return;
    const auto bytes = state.GetString(1);
    Loader image;
    if (!bytes.empty() && image.LoadFromBuffer(reinterpret_cast<const unsigned char*>(bytes.data()), bytes.size())) {
        pushImage(state, image.pixels, image.width, image.height);
    }
}
}

void LibCommon::Time(State& state) { state.PushNumber(timer.GetElapsedSeconds()); }
void LibCommon::DecodePNG(State& state) { decode<gfx::PNGLoader>(state); }
void LibCommon::DecodeJPEG(State& state) { decode<gfx::JPEGLoader>(state); }

void LibCommon::RasterizeSVG(State& state) {
    if (state.GetArgCount() < 1) return;
    auto xml = state.Get<std::string>(1);
    if (xml.empty()) return;
    const float scale = state.GetArgCount() >= 2 ? state.Get<float>(2) : 1.0f;
    gfx::SVGLoader image;
    float width, height;
    if (!image.LoadFromBuffer(xml.data()) || !image.GetImageSize(&width, &height)) return;
    width *= scale;
    height *= scale;
    if (!(width >= 1 && width < float(INT_MAX) && height >= 1 && height < float(INT_MAX))) return;
    const int w = static_cast<int>(width);
    const int h = static_cast<int>(height);
    if (w > INT_MAX / 4 / h) return;
    std::vector<unsigned char> pixels(4 * w * h);
    if (image.Rasterize(pixels.data(), w, h, scale)) pushImage(state, pixels, w, h);
}
} // namespace aw::lua
