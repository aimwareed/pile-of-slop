#pragma once
#include "library.hpp"
#include "../aw-core-x86/perftimer.hpp"

namespace aw::lua {
class LibCommon : public Library<LibCommon> {
public:
    void Init(Context* owner) override;
protected:
    void Time(State& state);
    void DecodePNG(State& state);
    void DecodeJPEG(State& state);
    void RasterizeSVG(State& state);
    PerfTimer timer;
};
} // namespace aw::lua
