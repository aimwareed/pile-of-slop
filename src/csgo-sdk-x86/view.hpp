#pragma once
#include "../aw-core-x86/eulerangles.hpp"
#include "../aw-core-x86/vector3.hpp"
#include <cstddef>

namespace aw::csgo::sdk {
class Render;
Render* GetRender();
class ViewRender {
public:
    static ViewRender* Get();
};
class Input {
public:
    struct VTable {
        void* slots0to31[32];
        bool (__thiscall *isThirdPerson)(Input*, int);
        void* slots33to34[2];
        void (__thiscall *toThirdPerson)(Input*);
        void (__thiscall *toFirstPerson)(Input*);
    };
    const VTable* vtable;
    static unsigned int __init_m_pCommands(), m_pCommands;
    static unsigned int __init_s_input();
    static Input* s_input;
};
class ViewSetup {
public:
    std::byte fields0[16];
    int width, unscaledWidth, height;
    std::byte fields28[148];
    float fov, viewModelFov;
    Vector3 origin;
    EulerAngles angles;
};
}
