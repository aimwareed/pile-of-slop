#pragma once
#include "scroll.hpp"
#include "textedit.hpp"
#include "window.hpp"
#include "../aw-core-x86/circularbuffer.hpp"
#include "../aw-core-x86/typedobject.hpp"

namespace aw::ui {
struct CallbackGuiConsoleLog : aw::TypedObject<CallbackGuiConsoleLog, aw::CallbackVars> {
    std::string_view message;
};

class ConsoleLog : public Object<ConsoleLog> {
public:
    static constexpr unsigned int typeId = static_cast<unsigned int>(-1908926912);
    explicit ConsoleLog(ObjectBase* parent);
    void Update(ObjectUpdate& update) override;
private:
    friend class Console;
    component::TextEdit editor;
    component::Scroll scroll;
    unsigned int previousCursor = static_cast<unsigned int>(-1);
};

class ConsoleInput : public Object<ConsoleInput> {
public:
    static constexpr unsigned int typeId = 723380388;
    explicit ConsoleInput(ObjectBase* parent);
    void Update(ObjectUpdate& update) override;
private:
    friend class Console;
    void DrawHelper(ObjectUpdate& update);
    void UpdateHelper(ObjectUpdate& update);
    component::TextEdit editor;
    std::string previousText;
    std::vector<std::string> suggestions;
    std::vector<float> highlight;
    int selected = -1;
    bool drawAbove = false;
};

class Console : public Window {
public:
    explicit Console(Context* context);
    void Clear();
    void Printf(std::string_view message);
    void ExecuteCommand(const char* text, int flags);
    bool OnCharTyped(char32_t character);
    static bool StaticCharTyped(char32_t character, Console* console);
    void Update(ObjectUpdate& update) override;
private:
    std::unique_ptr<ConsoleLog> log;
    std::unique_ptr<ConsoleInput> input;
    CircularBuffer<std::string, 16> history;
    int historyOffset = -1;
};
#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(ConsoleLog) == 376 && sizeof(ConsoleInput) == 372 && sizeof(Console) == 880);
#endif
} // namespace aw::ui
