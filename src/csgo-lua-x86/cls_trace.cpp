#include "cls_trace.hpp"
#include "../aw-lua-x86/cls_vector3.hpp"

namespace aw::csgo::lua {
using aw::lua::ClsVector3;
using aw::lua::State;
using sdk::cplane_t;
using sdk::csurface_t;
using sdk::Trace;
class ClsEntity;

void ClsPlane::Init(aw::lua::Context* owner) {
    Class::Init(owner);
    name = "Plane";
    AddObjectProperty<ClsVector3, &cplane_t::normal>("normal");
    AddProperty<&cplane_t::dist>("dist");
    AddProperty<&cplane_t::type>("type");
    AddProperty<&cplane_t::signbits>("signbits");
}

void ClsSurface::Init(aw::lua::Context* owner) {
    Class::Init(owner);
    name = "Surface";
    AddProperty<&ClsSurface::GetName, &ClsSurface::SetName>("name");
    AddProperty<&csurface_t::surfaceProps>("surfaceProps");
    AddProperty<&csurface_t::flags>("flags");
}
void ClsSurface::GetName(csurface_t* surface, State& state) { state.PushString(surface->name); }
void ClsSurface::SetName(csurface_t*, State&) {}

void ClsTrace::Init(aw::lua::Context* owner) {
    Class::Init(owner);
    name = "Trace";
    metamethods["__gc"] = Method<ClsTrace, &ClsTrace::__gc>;
    AddObjectProperty<ClsVector3, &Trace::start>("startpos");
    AddObjectProperty<ClsVector3, &Trace::end>("endpos");
    AddObjectProperty<ClsPlane, &Trace::plane>("plane");
    AddProperty<&Trace::fraction>("fraction");
    AddProperty<&Trace::contents>("contents");
    AddProperty<&Trace::displacementFlags>("dispFlags");
    AddProperty<&Trace::allSolid>("allsolid");
    AddProperty<&Trace::startSolid>("startsolid");
    AddProperty<&Trace::fractionLeftSolid>("fractionleftsolid");
    AddObjectProperty<ClsSurface, &Trace::surface>("surface");
    AddProperty<&Trace::hitgroup>("hitgroup");
    AddProperty<&Trace::physicsbone>("physicsbone");
    AddProperty<&ClsTrace::GetEntity, &ClsTrace::SetEntity>("entity");
    AddProperty<&Trace::hitbox>("hitbox");
}

void ClsTrace::GetEntity(Trace* trace, State& state) {
    if (trace->entity)
        aw::lua::Class<ClsEntity, sdk::BaseHandle, true>::Push(state, trace->entity->GetRefEHandle());
}
void ClsTrace::SetEntity(Trace*, State&) {}
void ClsTrace::__gc(Trace* trace, State&) { delete trace; }
} // namespace aw::csgo::lua
