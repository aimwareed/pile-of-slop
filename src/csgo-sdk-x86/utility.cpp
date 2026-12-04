#include "enginetrace.hpp"

namespace aw::csgo::sdk {
Ray::Ray(const Vector3& from, const Vector3& to)
    : start{from, 0}, delta{{to.x - from.x, to.y - from.y, to.z - from.z}, 0},
      startOffset{}, extents{}, worldAxisTransform(nullptr), isRay(true), isSwept(delta.xyz.LengthSqr() != 0) {}

bool (__cdecl *LineGoesThroughSmoke)(Vector3, Vector3, bool);
EngineTrace* EngineTrace::Get() { return s_ptr; }
TraceFilter* TraceFilterSimple::GetBase() { return this; }

int GetPointContents(const Vector3& position, int mask) {
    auto* engine = EngineTrace::Get();
    return engine->vtable->getPointContents(engine, position, mask, nullptr);
}
void TraceRay(const Ray& ray, unsigned int mask, void* filter, Trace* out) {
    auto* engine = EngineTrace::Get();
    engine->vtable->traceRay(engine, ray, mask, filter, out);
}
void TraceLine(const Vector3& from, const Vector3& to, unsigned int mask, void* filter, Trace* out) {
    TraceRay(Ray(from, to), mask, filter, out);
}
void TraceHull(const Vector3& from, const Vector3& to, const Vector3& mins, const Vector3& maxs,
               unsigned int mask, void* filter, Trace* out) {
    TraceRay(Ray(from, to, mins, maxs), mask, filter, out);
}
Trace TraceHull(const Vector3& from, const Vector3& to, const Vector3& mins, const Vector3& maxs,
                unsigned int mask, void* filter) {
    Trace out;
    TraceHull(from, to, mins, maxs, mask, filter, &out);
    return out;
}
Ray::Ray(const Vector3& from, const Vector3& to, const Vector3& mins, const Vector3& maxs) {
    delta = {{to.x - from.x, to.y - from.y, to.z - from.z}, 0.0f};
    isSwept = delta.xyz.LengthSqr() != 0.0f;
    extents = {{(maxs.x - mins.x) * 0.5f, (maxs.y - mins.y) * 0.5f, (maxs.z - mins.z) * 0.5f}, 0.0f};
    worldAxisTransform = nullptr;
    isRay = extents.xyz.LengthSqr() < 0.000001f;
    const Vector3 center{(mins.x + maxs.x) * 0.5f, (mins.y + maxs.y) * 0.5f, (mins.z + maxs.z) * 0.5f};
    start = {{center.x + from.x, center.y + from.y, center.z + from.z}, 0.0f};
    startOffset = {{-center.x, -center.y, -center.z}, 0.0f};
}
} // namespace aw::csgo::sdk
