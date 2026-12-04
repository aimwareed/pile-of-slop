#include "debugoverlay.hpp"
#include "interface.hpp"

namespace aw::csgo::sdk {
DebugOverlay* DebugOverlay::s_ptr = GetDynamic();
DebugOverlay* DebugOverlay::Get() { return s_ptr; }
DebugOverlay* DebugOverlay::GetDynamic() {
    return static_cast<DebugOverlay*>(GetModuleInterface(0x65b679de, 0xeadb39f2));
}
}
