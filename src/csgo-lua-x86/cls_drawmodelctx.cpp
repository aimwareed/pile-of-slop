#include "cls_drawmodelctx.hpp"
#include "cls_material.hpp"
#include "../aw-core-x86/errorhandler.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"

namespace aw::csgo::lua {
using aw::lua::State;
using mod::DrawChamsModel;
class ClsEntity;

void ClsDrawModelContext::Init(aw::lua::Context* owner) {
    Class::Init(owner);
    name = "DrawModelContext";
    AddMethod<&ClsDrawModelContext::GetEntity>("GetEntity");
    AddMethod<&ClsDrawModelContext::ForcedMaterialOverride>("ForcedMaterialOverride");
    AddMethod<&ClsDrawModelContext::DrawExtraPass>("DrawExtraPass");
    AddMethod<&ClsDrawModelContext::SetDrawOriginal>("SetDrawOriginal");
    studio = sdk::StudioRender::Get();
    renderer = GetModuleSystem()->FindModule<hk::StudioRender>();
    if (!renderer) ErrorHandler("Generic");
}

void ClsDrawModelContext::GetEntity(DrawChamsModel* model, State& state) {
    if (auto* renderable = model->info->clientEntity) {
        auto* unknown = renderable->vtable->getUnknown(renderable);
        if (auto* entity = unknown->vtable->getBaseEntity(unknown))
            aw::lua::Class<ClsEntity, sdk::BaseHandle, true>::Push(state, entity->vtable->getRefEHandle(entity));
    }
}

void ClsDrawModelContext::ForcedMaterialOverride(DrawChamsModel*, State& state) {
    if (state.GetArgCount() < 2) return;
    if (auto* material = ClsMaterial::GetInstance()->Get(state.L(), state.GetRetCount() + 2)) {
        auto& override = studio->materialOverride;
        override.materials[0] = material;
        override.materialIndices[0] = 0;
        override.count = 1;
        override.overrideType = 0;
    }
}

void ClsDrawModelContext::DrawExtraPass(DrawChamsModel* model, State&) {
    auto draw = renderer->GetOrgDrawModel();
    draw(sdk::StudioRender::Get(), 0, model->results, model->info, model->bones,
         model->flexWeights, model->delayedFlexWeights, *model->origin, model->flags);
}
void ClsDrawModelContext::SetDrawOriginal(DrawChamsModel* model, State& state) {
    if (state.GetArgCount() >= 2) model->drawOriginal = state.GetBoolean(2);
}
}
