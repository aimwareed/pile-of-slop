#include "physicssurfaceprops.hpp"
#include "interface.hpp"

namespace aw::csgo::sdk {
IPhysicsSurfaceProps* IPhysicsSurfaceProps::s_ptr = GetDynamic();
IPhysicsSurfaceProps* IPhysicsSurfaceProps::Get() { return s_ptr; }
IPhysicsSurfaceProps* IPhysicsSurfaceProps::GetDynamic() {
    return static_cast<IPhysicsSurfaceProps*>(GetModuleInterface(0x5e2c4b05, 0x7b94d8a7));
}
}
