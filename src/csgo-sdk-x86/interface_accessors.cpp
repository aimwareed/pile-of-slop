#include "interface.hpp"

namespace aw::csgo::sdk {
ModelRender* ModelRender::s_ptr = GetDynamic();
ModelRender* ModelRender::GetDynamic() {
    return static_cast<ModelRender*>(GetModuleInterface(0x65b679de, 0x64c2ec81));
}

RenderToRTHelper* RenderToRTHelper::s_ptr = GetDynamic();
RenderToRTHelper* RenderToRTHelper::GetDynamic() {
    return static_cast<RenderToRTHelper*>(GetModuleInterface(0xc9f4e76b, 0x8fad490c));
}

RenderView* RenderView::s_ptr = GetDynamic();
RenderView* RenderView::GetDynamic() {
    return static_cast<RenderView*>(GetModuleInterface(0x65b679de, 0xea1d027e));
}

Panel* Panel::s_ptr = GetDynamic();
Panel* Panel::Get() { return s_ptr; }
Panel* Panel::GetDynamic() {
    return static_cast<Panel*>(GetModuleInterface(0x77abff82, 0x79b08c8b));
}

VGuiSurface* VGuiSurface::s_ptr = GetDynamic();
VGuiSurface* VGuiSurface::Get() { return s_ptr; }
VGuiSurface* VGuiSurface::GetDynamic() {
    return static_cast<VGuiSurface*>(GetModuleInterface(0x6278fe94, 0x187a5459));
}

SpatialPartition* SpatialPartition::s_ptr = GetDynamic();
SpatialPartition* SpatialPartition::Get() { return s_ptr; }
SpatialPartition* SpatialPartition::GetDynamic() {
    return static_cast<SpatialPartition*>(GetModuleInterface(0x65b679de, 0x75d2e854));
}

GameMovement* GameMovement::s_ptr = GetDynamic();
GameMovement* GameMovement::Get() { return s_ptr; }
GameMovement* GameMovement::GetDynamic() {
    return static_cast<GameMovement*>(GetModuleInterface(0xc9f4e76b, 0xf410b20b));
}

GameEventManager* GameEventManager::s_ptr = GetDynamic();
GameEventManager* GameEventManager::Get() { return s_ptr; }
GameEventManager* GameEventManager::GetDynamic() {
    return static_cast<GameEventManager*>(GetModuleInterface(0x65b679de, 0x3f50a0ec));
}
}
