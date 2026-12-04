#pragma once
#include "../aw-core-x86/modulesystem.hpp"

namespace aw::gfx { struct RenderFrame; }
namespace aw::csgo::hk { struct ConnectionStart; struct CreateMove; }
namespace aw::csgo::mod {
class Appearance : public Module<Appearance> {};
namespace impl {
class Appearance : public mod::Appearance {
public:
    Appearance();
protected:
    void OnFrame(gfx::RenderFrame&);
    void OnConnectionStart(hk::ConnectionStart&);
    void OnCreateMove(hk::CreateMove&);
private:
    void SelectPlayerName(int localIndex);
    static void SetDisplayName(const char* value);
    int fields8[2]{};
    double nextChatTime = 0;
    int lastNameIndex = 0;
    bool invisibleName = false, nameInitialized = false, clanTagEnabled = false;
    int clanTagFrame = 0;
};
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(Appearance) == 40);
#endif
}
}
namespace aw {
template<> csgo::mod::Appearance* ModuleWithFactory<csgo::mod::Appearance>::CreateModule();
}
