#pragma once

namespace aw::ui {

class Dpi {
public:
    Dpi();

    int Get();
    void Set(int dpi);
    int PhysicalToVirtual(int px);
    int VirtualToPhysical(int px);

private:
    int m_dpi = 96;
};

} // namespace aw::ui
