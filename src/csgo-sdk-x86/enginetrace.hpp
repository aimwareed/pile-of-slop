#pragma once
#include "basehandle.hpp"
#include "../aw-core-x86/matrix3x4.hpp"
#include "../aw-core-x86/vector3.hpp"
#include <cstddef>

namespace aw::csgo::sdk {
class HandleEntity {
public:
    virtual ~HandleEntity() = default;
    virtual void SetRefEHandle(const BaseHandle& handle) = 0;
    virtual const BaseHandle& GetRefEHandle() const = 0;
};

struct Ray {
    Ray(const Vector3& from, const Vector3& to);
    Ray(const Vector3& from, const Vector3& to, const Vector3& mins, const Vector3& maxs);
    struct alignas(16) AlignedVector { Vector3 xyz; float w; };
    AlignedVector start, delta, startOffset, extents;
    const Matrix3x4* worldAxisTransform;
    bool isRay, isSwept;
};
struct cplane_t {
    Vector3 normal;
    float dist;
    char type, signbits;
    char pad[2];
};
struct csurface_t {
    const char* name;
    short surfaceProps;
    unsigned short flags;
};
class Trace {
public:
    bool DidHit() const;
    bool DidHitNonWorldEntity() const;
    bool DidHitWorld() const;
    Vector3 start, end;
    cplane_t plane;
    float fraction;
    int contents;
    uint16_t displacementFlags;
    bool allSolid, startSolid;
    float fractionLeftSolid;
    csurface_t surface;
    int hitgroup;
    short physicsbone;
    unsigned short worldSurfaceIndex;
    HandleEntity* entity;
    int hitbox;
};
class EngineTrace {
public:
    struct VTable {
        int (__thiscall *getPointContents)(EngineTrace*, const Vector3&, int, HandleEntity**);
        int (__thiscall *getPointContentsWorldOnly)(EngineTrace*, const Vector3&, int);
        void* slot2;
        void (__thiscall *clipRayToEntity)(EngineTrace*, const Ray&, unsigned int, BaseEntity*, Trace*);
        void* slot4;
        void (__thiscall *traceRay)(EngineTrace*, const Ray&, unsigned int, void*, Trace*);
    };
    const VTable* vtable;
    static EngineTrace* s_ptr;
    static EngineTrace* Get();
    static EngineTrace* GetDynamic();
};
class TraceFilter { public: const void* vtable; };
class TraceFilterSimple : public TraceFilter {
public:
    TraceFilterSimple(HandleEntity* skip, int collisionGroup);
    TraceFilter* GetBase();
private:
    HandleEntity* skip;
    int collisionGroup;
    void* extraCheck;
};
enum class TraceType : int { Everything, WorldOnly };
class TraceFilterSkipPlayers {
public:
    TraceFilterSkipPlayers(HandleEntity* skip, int collisionGroup);
    virtual bool ShouldHitEntity(HandleEntity* entity, int contents);
    virtual TraceType GetTraceType();
private:
    TraceFilterSimple simple;
};
class TraceFilterWorldAndPropsOnly {
public:
    virtual bool ShouldHitEntity(HandleEntity* entity, int contents);
    virtual TraceType GetTraceType();
};
class TraceFilterWorldOnly {
public:
    virtual bool ShouldHitEntity(HandleEntity* entity, int contents);
    virtual TraceType GetTraceType();
};
class TraceFilterSkipTwoEntities : public TraceFilter {
public:
    TraceFilterSkipTwoEntities(HandleEntity* first, HandleEntity* second);
private:
    HandleEntity* first;
    int collisionGroup;
    void* extraCheck;
    HandleEntity* second;
};
struct StudioHitbox;
int ClipRayToHitbox(const Ray& ray, StudioHitbox* hitbox, Matrix3x4& transform, Trace& trace);
int GetPointContents(const Vector3& position, int mask);
extern bool (__cdecl *LineGoesThroughSmoke)(Vector3, Vector3, bool);
void TraceRay(const Ray& ray, unsigned int mask, void* filter, Trace* out);
void TraceLine(const Vector3& from, const Vector3& to, unsigned int mask, void* filter, Trace* out);
Trace TraceHull(const Vector3& from, const Vector3& to, const Vector3& mins, const Vector3& maxs, unsigned int mask, void* filter);
void TraceHull(const Vector3& from, const Vector3& to, const Vector3& mins, const Vector3& maxs, unsigned int mask, void* filter, Trace* out);
#if INTPTR_MAX == INT32_MAX
static_assert(offsetof(Ray, isSwept) == 69 && offsetof(Trace, entity) == 76);
#endif
} // namespace aw::csgo::sdk
