#pragma once
#include "context.hpp"
#include "../aw-core-x86/circularbuffer.hpp"
#include "../aw-ui-x86/window.hpp"

namespace aw::lua::ui {
class LuaEditor : public aw::ui::Window {
public:
    LuaEditor(aw::ui::Context* parent, std::string filename, std::string contents);
    void Update(aw::ui::ObjectUpdate& update) override;
    void UpdateWindow(aw::ui::WindowUpdate& frame) override;
    static void RunScriptCallback(LuaEditor* editor);
    static void SaveScriptCallback(LuaEditor* editor);
protected:
    void AddEditHistory();
    bool IsDenoteToken(const char* text);
    bool OnCharTyped(char32_t codepoint);
    void OnRenderSyntax(gfx::CanvasText& canvas);
    void RunScript();
    void SaveScript();
    static bool StaticCharTyped(char32_t codepoint, LuaEditor* editor);
    static void StaticRenderSyntax(gfx::CanvasText& canvas, LuaEditor* editor);
private:
    struct EditHistory { std::string text; unsigned int cursor = 0; };
    enum class Token { None, Comment, BlockComment, DoubleQuote, SingleQuote, Keyword, Table, Function, Number, LongString };
    using Names = std::unordered_set<std::string_view>;
    aw::ui::component::TextEdit edit;
    aw::ui::component::Scroll scroll;
    Token token = Token::None;
    Names* memberNames = nullptr;
    const Names* completionNames = nullptr;
    int delimiterOffset = 0;
    std::vector<std::string_view> completions;
    aw::ui::Coord completionPos;
    CircularBuffer<EditHistory, 128> history{};
    unsigned int undoDepth = 0, editsSinceSnapshot = 0;
    uint64_t lastEditTick = 0;
    unsigned int snapshotLength = 0, previousCursor = ~0u;
    aw::lua::Context* luaContext;
    LuaScriptsTab* scriptsTab;
};
} // namespace aw::lua::ui
