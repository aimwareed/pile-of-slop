#include "modelinfo.hpp"
#include "interface.hpp"

namespace aw::csgo::sdk {
ModelInfo* ModelInfo::GetDynamic() { return static_cast<ModelInfo*>(GetModuleInterface(0x65b679de, 0x53e434f8)); }
ModelInfo* ModelInfo::s_ptr = GetDynamic();
ModelInfo* ModelInfo::Get() { return s_ptr; }
}
