#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/mutex.hpp"
#include "../aw-gfx-x86/color.hpp"
#include "../aw-gfx-x86/font.hpp"
#include <string_view>

namespace aw::gfx { struct RenderFrame; }
namespace aw::ui { struct CallbackGuiConsoleLog; }
namespace aw::csgo::hk { struct GameEvent; }
namespace aw::csgo::sdk { struct PlayerInfo; }

namespace aw::csgo::mod {
enum class EventLogFont : int { Default };

class EventLog : public Module<EventLog> {
public:
    virtual void Msg(gfx::Color color, std::string_view message) = 0;
    virtual void MsgEx(EventLogFont font, gfx::Color color, std::string_view message) = 0;
    virtual void LimitPlayerInfoName(sdk::PlayerInfo* info) = 0;
};
extern EventLog* g_eventLogs;

namespace impl {
struct EventLogItem {
    double expires;
    gfx::Color color;
    std::string message;
    EventLogFont font;
};

class EventLog : public mod::EventLog {
public:
    EventLog();
    void Msg(gfx::Color color, std::string_view message) override;
    void MsgEx(EventLogFont font, gfx::Color color, std::string_view message) override;
    void LimitPlayerInfoName(sdk::PlayerInfo* info) override;
private:
    void OnInit(CommonInit&);
    void OnShutdown(CommonShutdown&);
    void OnFireGameEvent(hk::GameEvent&);
    void OnGuiConsoleLog(aw::ui::CallbackGuiConsoleLog&);
    void OnRender(gfx::RenderFrame&);

    unsigned int fields8[2]{};
    gfx::ResourceRef<gfx::Font> font;
    gfx::FontStyle style{0, 400, false, true, false, false};
    int screenHeight = -1;
    Mutex mutex;
    std::vector<EventLogItem> history;
    std::vector<EventLogItem> visible;
};
#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(EventLogItem) == 40 && sizeof(EventLog) == 68);
#endif
}
}
namespace aw {
template<> csgo::mod::EventLog* ModuleWithFactory<csgo::mod::EventLog>::CreateModule();
}
