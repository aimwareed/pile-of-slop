#include "clientmode.hpp"
#include "csplayer.hpp"
#include "demoplayer.hpp"
#include "drawmodel.hpp"
#include "effect_events.hpp"
#include "gameevent.hpp"
#include "gamemovement.hpp"
#include "netchan.hpp"
#include "prediction.hpp"
#include "prediction_events.hpp"
#include "recvproxy.hpp"
#include "replication_events.hpp"
#include "spatial.hpp"
#include "splitscreen.hpp"
#include "steamgc.hpp"
#include "steamsocketmgr.hpp"
#include "view_events.hpp"
#include <new>

namespace aw::csgo::mod {
hk::CSPlayer* g_csplayerHook;
extern hk::D3D9Device* g_d3d9DeviceHook;
extern hk::StudioRender* g_studioRenderHook;
}

namespace aw::csgo::hk {
class ConVarHooks : public Module<ConVarHooks> {};
}

namespace aw {
template<> csgo::hk::ConVarHooks* ModuleWithFactory<csgo::hk::ConVarHooks>::CreateModule() {
    return new (std::nothrow) csgo::hk::ConVarHooks();
}
}

namespace aw::csgo::hk {
void RegisterModules(ModuleMgr* manager) {
    manager->RegisterModule<ClientMode>();
    manager->RegisterModule<Prediction>();
    manager->RegisterModule<BaseEntityList>();
    mod::g_csplayerHook = manager->RegisterModule<CSPlayer>();
    manager->RegisterModule<SplitScreen>();
    manager->RegisterModule<Input>();
    mod::g_d3d9DeviceHook = manager->RegisterModule<D3D9Device>();
    manager->RegisterModule<ViewRender>();
    manager->RegisterModule<Render>();
    manager->RegisterModule<NetChan>();
    manager->RegisterModule<VGuiSurface>();
    mod::g_studioRenderHook = manager->RegisterModule<StudioRender>();
    manager->RegisterModule<BaseClientState>();
    manager->RegisterModule<RecvProxies>();
    manager->RegisterModule<GameMovement>();
    manager->RegisterModule<Panel>();
    manager->RegisterModule<GameRules>();
    manager->RegisterModule<SpatialQuery>();
    manager->RegisterModule<SpatialPartition>();
    manager->RegisterModule<DemoPlayer>();
    manager->RegisterModule<GameEventManager>();
    manager->RegisterModule<ConVarHooks>();
    manager->RegisterModule<Engine>();
    manager->RegisterModule<SteamSocketMgr>();
    manager->RegisterModule<SteamGameCoordinator>();
}
}
