#pragma once
#include "localmove.hpp"
#include "../aw-core-x86/simplerandom.hpp"

namespace aw::csgo::mod {
struct EnemyAttackCheckRequest;
struct ServerStateEarlyRequest;

class FakeLag : public Module<FakeLag> {
public:
    virtual bool IsActive() = 0;
};
extern FakeLag* g_fakelag;

namespace impl {
class FakeLag : public mod::FakeLag {
public:
    FakeLag();
    bool IsActive() override;
protected:
    void OnEnemyAttackRequest(EnemyAttackCheckRequest&);
    void OnFinishMove(LocalFinishMove&);
    void OnPostMove(LocalPostMove&);
    void OnServerStateRequest(ServerStateEarlyRequest&);
private:
    void RegisterCallbacks();
    int field8 = 0;
    bool checkDistance = false;
    Vector3 lastSentOrigin;
    int randomTarget = 0;
    SimpleRandomBase64 random;
};
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(FakeLag) == 0x38);
#endif
}
}

namespace aw {
template<> csgo::mod::FakeLag* ModuleWithFactory<csgo::mod::FakeLag>::CreateModule();
}
