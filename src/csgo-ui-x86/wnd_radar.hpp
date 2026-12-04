#pragma once
#include "../aw-ui-x86/window.hpp"
#include "../aw-core-x86/vector2.hpp"
#include "../aw-gfx-x86/texture.hpp"

namespace aw::csgo::ui {
void KV_ReadString(const char* text, const char* key, char* destination, int capacity);

class Radar : public aw::ui::Object<Radar> {
public:
    static constexpr unsigned int typeId = 1799653327;
    using Object::Object;
    ~Radar() override;
    void LoadMap(const char* name);
    void DrawBomb(aw::ui::ObjectUpdate& update, float x, float y, gfx::Color color);
    void DrawPoint(aw::ui::ObjectUpdate& update, float x, float y, gfx::Color color);
    void DrawMapTexture(aw::ui::ObjectUpdate& update, int centerX, int centerY);
    void Update(aw::ui::ObjectUpdate& update) override;
private:
    float yaw = 0;
    Vector2 playerOrigin, pixelsPerUnit;
    gfx::ResourceRef<gfx::Texture> mapTexture;
    Vector2 mapOrigin;
    float mapScale = 0;
};

class RadarWindow : public aw::ui::Window {
public:
    explicit RadarWindow(aw::ui::Context* context);
    ~RadarWindow() override;
    Radar* GetRadar() const { return radar.get(); }
    void OnResize() override;
    std::string Save() override;
    void Load(std::string_view value) override;
    void Reset() override;
private:
    std::unique_ptr<Radar> radar;
};
}
