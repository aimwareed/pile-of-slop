#include "eventlog.hpp"
#include "common_modules.hpp"
#include "../aw-core-x86/perftimer.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/renderresources.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-ui-x86/console.hpp"
#include "../csgo-hk-x86/gameevent.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/debugoverlay.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/itemsystem.hpp"
#include "../csgo-sdk-x86/playerinfo.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <algorithm>
#include <climits>
#include <cstring>
#include <fmt/format.h>

namespace aw {
template<> csgo::mod::EventLog* ModuleWithFactory<csgo::mod::EventLog>::CreateModule() {
    return new csgo::mod::impl::EventLog();
}
}

namespace aw::csgo::mod {
EventLog* g_eventLogs;
}
namespace aw::csgo::mod::impl {
EventLog::EventLog() {
    auto* system = GetModuleSystem();
    system->RegisterCallback(this, 0, CallbackFlags::Default, &EventLog::OnInit);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &EventLog::OnShutdown);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &EventLog::OnFireGameEvent);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &EventLog::OnGuiConsoleLog);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &EventLog::OnRender);
}
void EventLog::OnInit(CommonInit&) {}
void EventLog::OnShutdown(CommonShutdown&) { g_eventLogs = nullptr; }

void EventLog::LimitPlayerInfoName(sdk::PlayerInfo* info) {
    if (std::strlen(info->name) > 24) std::memcpy(info->name + 24, "...", 4);
}

void EventLog::Msg(gfx::Color color, std::string_view message) {
    MsgEx(EventLogFont::Default, color, message);
}

void EventLog::MsgEx(EventLogFont which, gfx::Color color, std::string_view message) {
    if (sdk::ConColorMsg) {
        std::string plain;
        for (std::size_t i = 0; i < message.size() && message[i];) {
            const auto c = static_cast<unsigned char>(message[i++]);
            if (c != 0xff) {
                plain.push_back(static_cast<char>(c));
            } else if (i < message.size()) {
                switch (message[i]) {
                case 1: i += 2; break; // Font selector
                case 2: i += 5; break; // RGBA
                case 3: ++i; break;    // Reset
                }
            }
        }
        if (!plain.empty() && plain.back() == '\n') plain.pop_back();
        sdk::ConColorMsg({color.r, color.g, color.b, color.a}, "%s\n", plain.c_str());
    }
    EventLogItem item{GetRealTime() + 5.0, color, std::string(message), which};
    MutexLock lock(mutex);
    history.push_back(item);
    if (history.size() > 128) history.erase(history.begin(), history.end() - 128);
}

void EventLog::OnGuiConsoleLog(aw::ui::CallbackGuiConsoleLog& event) {
    if (g_menuMisc && g_menuMisc->IsMasterEnabled() && g_menuMiscGeneral &&
        g_menuMiscGeneral->logConsole && g_menuMiscGeneral->logConsole->GetValue())
        Msg({255, 255, 255, 255}, event.message);
}

void EventLog::OnFireGameEvent(hk::GameEvent& event) {
    if (!g_menuMisc->IsMasterEnabled()) return;
    auto* local = sdk::GetLocalPlayer();
    if (!local) return;
    auto* engine = sdk::EngineClient::Get();
    if (!g_menuMiscGeneral->purchases->GetValue() || event.nameHash != 219814384u ||
        event.event->GetInt("team", 0) == local->GetTeamNumber()) return;

    sdk::PlayerInfo buyer;
    const int index = engine->vtable->getPlayerForUserID(engine, event.event->GetInt("userid", 0));
    if (!engine->vtable->getPlayerInfo(engine, index, &buyer)) return;
    LimitPlayerInfoName(&buyer);
    std::string item(event.event->GetString("weapon", ""));
    if (auto* definition = sdk::GetItemSystem()->GetItemDefinitionByName(item.c_str())) {
        if (const auto* name = definition->GetLocalizedName()) item = UTF16ToUTF8(name);
    }
    Msg({240, 198, 0, 255}, fmt::format("{} bought \xff\x02\xbe\xc8\xd2\xff{}", buyer.name, item));
}

void EventLog::OnRender(gfx::RenderFrame& frame) {
    {
        MutexLock lock(mutex);
        visible = history;
    }
    const double now = GetRealTime();
    std::erase_if(visible, [now](const EventLogItem& item) { return now > item.expires; });

    auto* ctx = frame.context;
    if (ctx->GetScreenHeight() != screenHeight) {
        screenHeight = ctx->GetScreenHeight();
        style.weight = 700;
        style.height = std::clamp(screenHeight / 52, 16, 32);
        font = g_renderResources->CreateFont("Titillium Web", style);
    }
    const int pad = std::max(4, static_cast<int>(style.height * 0.1f + 0.5f));
    const int line = 3 * pad + style.height;
    const int limit = std::max(4, (3 * screenHeight / 4) / line);
    if (visible.size() > static_cast<std::size_t>(limit))
        visible.erase(visible.begin(), visible.end() - limit);

    int y = 2 * pad;
    auto* list = &ctx->GetRenderList();
    for (const auto& item : visible) {
        const float remaining = static_cast<float>(item.expires - now);
        const float fade = remaining > 4.5f ? 2 * (5.0f - remaining) : std::min(remaining, 1.0f);
        gfx::Color fg = item.color;
        fg.a = static_cast<unsigned char>(fade * 255.0f);
        gfx::CanvasText text(list, font.Get());
        text.SetColor(fg);
        text.SetText(item.message.c_str());
        text.SetRichTextEnabled(true);
        const int height = line - pad;
        gfx::CanvasRoundRect background(list);
        background.SetRoundCorners(false, true, false, true);
        background.SetRoundFactor(pad);
        background.SetColor({20, 25, 30, static_cast<unsigned char>(fade * 210.0f)});
        background.Draw(3 * pad, y, 7 * pad + text.GetWidth(INT_MAX), y + height, true);
        {
            gfx::AutoScissorScope clip(ctx, {2 * pad, y, pad, height});
            gfx::CanvasRoundRect accent(list);
            accent.SetRoundCorners(true, false, true, false);
            accent.SetRoundFactor(pad);
            accent.SetColor(fg);
            accent.Draw(2 * pad, y, 4 * pad, y + height, true);
        }
        text.DrawAlign(5 * pad, y + height / 2, gfx::CanvasTextAlign::Left, gfx::CanvasTextAlign::Center);
        y = static_cast<int>(y + fade * line);
    }
}
}
