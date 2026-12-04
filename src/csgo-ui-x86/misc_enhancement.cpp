#include "menu_pages.hpp"
#include "menu_controls.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/keybox.hpp"
#include "../aw-ui-x86/multibox.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/gamerules.hpp"

namespace aw::csgo::ui {
using namespace detail;
using aw::ui::Checkbox;
using aw::ui::Keybox;
using aw::ui::Slider;
MiscEnhancement::MiscEnhancement(aw::ui::ObjectBase* parent) : Tab(parent) {
    SetName("Enhancement");
    lag = makeGroup(this, {16, 16, 296, 248}, "Fakelag", "fakelag");
    lagEnabled = makeControl<Checkbox>(lag.get(), "Enable", "enable", "Enable lag effect.");
    lagKey = makeControl<Keybox>(lag.get(), "On Key", "key", "Enable lag only when holding this key.");
    pattern = makeControl<aw::ui::Combobox>(lag.get(), "Type", "type", "Pattern of lag");
    pattern->SetOptions({"Normal", "Adaptive", "Random", "Switch"});
    factor = makeControl<Slider>(lag.get(), "Factor", "factor", "How many commands will be choked.");
    factor->SetRange(3, 17, 1);
    factor->SetDefaultValue(15);
    conditions = makeControl<aw::ui::Multibox>(lag.get(), "Conditions", "condition", "Configure fakelag options.");
    peek = makeControl<Checkbox>(conditions.get(), "Peek", "peek", "Lag your model behind wall when peeking.");
    standing = makeControl<Checkbox>(conditions.get(), "While Standing", "standing");
    setChecked(*standing, false);
    moving = makeControl<Checkbox>(conditions.get(), "While Moving", "moving");
    setChecked(*moving, true);
    inAir = makeControl<Checkbox>(conditions.get(), "While In Air", "inair");
    setChecked(*inAir, true);

    latency = makeGroup(this, {16, automatic, 296, 360}, "Fakelatency", "fakelatency");
    latencyEnabled = makeControl<Checkbox>(latency.get(), "Enable", "enable", "Enable latency modifier.");
    latencyKey = makeControl<Keybox>(latency.get(), "On Key", "key", "Increase latency only when holding this key.");
    latencyAmount = makeControl<Slider>(latency.get(), "Amount", "amount", "Absolute latency to achieve.");
    latencyAmount->SetRange(0, 1000, 5);
    latencyAmount->SetDefaultValue(200);

    appearance = makeGroup(this, {328, 16, 296, 360}, "Appearance");
    stealName = makeControl<Keybox>(appearance.get(), "Steal Name", "stealname", "Steal other player name, limited to 5 times.");
    invisibleName = makeControl<Checkbox>(appearance.get(), "Invisible Name", "invisiblename", "Make your name invisible.");
    chatSpam = makeControl<Checkbox>(appearance.get(), "Chat Spam", "chatspam", "Advertise AIMWARE in chat.");
    clanTag = makeControl<Checkbox>(appearance.get(), "Clantag Changer", "clantag", "Set AIMWARE.pl as your clantag.");

    server = makeGroup(this, {328, automatic, 296, 360}, "Server (Advanced)");
    auto serverSlider = [&](const char* name, const char* description, float initial, float low, float high, float step) {
        auto control = std::make_unique<Slider>(server.get());
        control->SetName(name);
        control->SetDescription(description);
        control->SetDefaultValue(initial);
        control->SetRange(low, high, step);
        return control;
    };
    maxUnlag = serverSlider("sv_maxunlag", "Configure server-side max backtracking factor.", 0.2f, 0, 1, 0.01f);
    maxProcessTicks = serverSlider("sv_maxusrcmdprocessticks", "Configure server-side max lag factor.", 16, 3, 61, 1);
}
MiscEnhancement::~MiscEnhancement() = default;
void MiscEnhancement::Update(aw::ui::ObjectUpdate& update) {
    auto* rules = sdk::CSGameRules::Get();
    bool official = false;
    if (rules && rules->IsValveDS()) {
        auto* engine = sdk::EngineClient::Get();
        official = engine->vtable->isInGame(engine);
    }
    factor->SetRange(3, official ? 8.0f : maxProcessTicks->GetValue() + 1.0f, 1);
    Tab::Update(update);
}
}
