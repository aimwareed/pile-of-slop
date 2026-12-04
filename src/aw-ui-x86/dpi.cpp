#include "dpi.hpp"
#include "../aw-core-x86/processmodule.hpp"

namespace aw::ui {

Dpi::Dpi() {
    using GetDpiForSystemFn = unsigned int(__stdcall*)();
    static GetDpiForSystemFn s_getDpiForSystem = nullptr;

    if (!s_getDpiForSystem) {
        const unsigned int user32 = aw::GetModuleBase(0x2489AABu, false, true);
        if (user32) {
            s_getDpiForSystem = reinterpret_cast<GetDpiForSystemFn>(
                aw::GetModuleExport(user32, 0xB438CD96u, false));
        }
    }

    if (s_getDpiForSystem) {
        m_dpi = static_cast<int>(s_getDpiForSystem());
    } else {
        m_dpi = 96;
    }
}

int Dpi::Get() {
    return m_dpi;
}

void Dpi::Set(int dpi) {
    m_dpi = dpi;
}

int Dpi::PhysicalToVirtual(int px) {
    return static_cast<int>(96u * px) / m_dpi;
}

int Dpi::VirtualToPhysical(int px) {
    return static_cast<int>(static_cast<unsigned>(px) * m_dpi) / 96;
}

} // namespace aw::ui
