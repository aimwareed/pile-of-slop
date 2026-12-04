#pragma once
#include "tracegrenade.hpp"
#include "../aw-gfx-x86/color.hpp"

namespace aw::gfx { class RenderContext; }
namespace aw::csgo::mod {
class EspGrenadeTrace : public TraceGrenade {
public:
    explicit EspGrenadeTrace(gfx::RenderContext*);
    ~EspGrenadeTrace();
    gfx::Color GetColorFraction(float);
    void OnTravel(const Vector3&, const Vector3&) override;
    void OnBounce(const Vector3&, const Vector3&) override;
    void OnExplode(const Vector3&) override;
    void SetTracer(bool enabled, gfx::Color tint) { drawPath = enabled; color = tint; }
protected:
    void CalcStartParameters(Vector3&, Vector3&) override;
private:
    gfx::RenderContext* context;
    float phase = 0;
    gfx::Color color{255,255,255,255};
    bool drawPath = true;
};
}
