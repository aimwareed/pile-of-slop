#include "wnd_radar.hpp"
#include "menu_pages.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/d3d9_texture.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/renderresources.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-ui-x86/context.hpp"
#include "../aw-ui-x86/objectupdate.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/interface.hpp"
#include "../csgo-sdk-x86/plantedc4.hpp"
#include "../csgo-sdk-x86/playerresource.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include "../csgo-x86/common_ui.hpp"
#include "../csgo-x86/esp_entity_base.hpp"
#include "../csgo-x86/esp_overlay.hpp"
#include "../csgo-x86/weaponiconatlas.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fmt/format.h>

namespace aw::csgo::mod { extern WeaponIconAtlas* g_weaponIconAtlas; }

namespace aw::csgo::ui {
RadarWindow::RadarWindow(aw::ui::Context* context) : Window(context) {
    SetName("Radar", "radar");
    SetFlag(aw::ui::ObjectFlag::OmitFromFullName, true, false);
    SetRect(16, 16, 256, 256);
    headerHeight = 18;
    showFooter = showBackground = false;
    resizable = true;
    OnResize();
    radar = std::make_unique<Radar>(this);
    radar->SetRect(0, 0, 32, 32);
}
RadarWindow::~RadarWindow() = default;
Radar::~Radar() = default;

void RadarWindow::OnResize() {
    if (rect.w + 28 <= rect.h) rect.w = rect.h - 28;
    else rect.h = rect.w + 28;
}
std::string RadarWindow::Save() {
    return fmt::format("{} {} {} {}", rect.x, rect.y, rect.w, rect.h);
}
void RadarWindow::Load(std::string_view value) {
    aw::ui::Rect parsed;
    if (std::sscanf(std::string(value).c_str(), "%i %i %i %i", &parsed.x, &parsed.y, &parsed.w, &parsed.h) == 4) {
        SetRect(parsed);
        OnResize();
    }
}
void RadarWindow::Reset() {}

void KV_ReadString(const char* text, const char* key, char* destination, int capacity) {
    if (capacity <= 0) return;
    destination[0] = '\0';
    const char* value = std::strstr(text, key);
    if (!value) return;
    value += std::strlen(key);
    value += std::strspn(value, " \t\"");
    const auto length = std::min(std::strcspn(value, "\"\r\n"), static_cast<std::size_t>(capacity - 1));
    std::memcpy(destination, value, length);
    destination[length] = '\0';
}

void Radar::LoadMap(const char* name) {
    auto& files = sdk::IFileSystem::Get()->files;
    auto read = [&](const std::string& path, auto& buffer, bool terminate) {
        auto* handle = files.vtable->open(&files, path.c_str(), "rb", "GAME");
        if (!handle) return false;
        const unsigned size = files.vtable->size(&files, handle);
        buffer.resize(static_cast<std::size_t>(size) + terminate);
        files.vtable->read(&files, buffer.data(), size, handle);
        files.vtable->close(&files, handle);
        return true;
    };
    std::vector<unsigned char> image;
    read(fmt::format("resource/overviews/{}_radar.dds", name), image, false);
    std::vector<char> overview;
    if (read(fmt::format("resource/overviews/{}.txt", name), overview, true)) {
        auto number = [&](const char* key) {
            char value[128];
            KV_ReadString(overview.data(), key, value, sizeof(value));
            return static_cast<float>(std::atof(value));
        };
        mapOrigin = {number("pos_x"), number("pos_y")};
        mapScale = number("scale");
    }
    if (!image.empty()) {
        mapTexture = context->GetRenderSystem()->GetResources()->CreateTexture(32, 32, 1);
        static_cast<gfx::D3D9Texture*>(mapTexture.Get())->LoadFromDDS(std::move(image));
    }
}

void Radar::DrawMapTexture(aw::ui::ObjectUpdate& update, int centerX, int centerY) {
    auto& list = update.render->GetRenderList();
    const auto alpha = static_cast<unsigned char>(mod::g_menuVisualsOther->radarAlpha->GetValue());
    const gfx::Color white{255, 255, 255, alpha};
    const float angle = DegToRad(yaw - 90.0f);
    const float sin = std::sin(angle), cos = std::cos(angle);
    const Vector2 uv[] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    gfx::Vertex2D corners[4];
    for (int i = 0; i < 4; ++i) {
        const float x = (1024 * uv[i].x * mapScale - (playerOrigin.x - mapOrigin.x)) * pixelsPerUnit.x;
        const float y = (1024 * uv[i].y * mapScale + (playerOrigin.y - mapOrigin.y)) * pixelsPerUnit.y;
        Vector2 pos{centerX + x * cos - y * sin, centerY + y * cos + x * sin};
        if (!list.HasIdentityTransform2D()) pos = pos.Transform(list.GetTransform2D());
        corners[i] = {pos.x, pos.y, uv[i].x, uv[i].y, white};
    }
    list.BindTexture(mapTexture.Get());
    void* data;
    list.DrawDynamicVertexPtr(gfx::PrimitiveType::Triangles, gfx::kVertex2DFormat, data, 6, sizeof(gfx::Vertex2D));
    auto* output = static_cast<gfx::Vertex2D*>(data);
    for (int index : {0, 1, 2, 0, 2, 3}) *output++ = corners[index];
}

void Radar::DrawBomb(aw::ui::ObjectUpdate& update, float x, float y, gfx::Color color) {
    const float scale = update.CalcDpi(0.5f);
    auto* icon = mod::g_weaponIconAtlas->GetIcon(update.renderResources, 49, true);
    if (!icon) return;
    const float halfWidth = icon->width * scale * 0.5f, halfHeight = icon->height * scale * 0.5f;
    gfx::CanvasRect canvas(&update.render->GetRenderList(), icon->texture.Get());
    canvas.SetColor(color);
    canvas.SetUVScale(float(icon->width) / icon->texture->GetWidth(), float(icon->height) / icon->texture->GetHeight());
    canvas.DrawFilled(x - halfWidth, y - halfHeight, x + halfWidth, y + halfHeight);
}

void Radar::DrawPoint(aw::ui::ObjectUpdate& update, float x, float y, gfx::Color color) {
    const float radius = static_cast<float>(update.CalcDpi(4));
    gfx::CanvasRoundRect point(&update.render->GetRenderList());
    point.SetColor(color);
    point.SetRoundFactor(radius);
    point.Draw(x - radius + 1, y - radius + 1, x + radius, y + radius, true);
}

void Radar::Update(aw::ui::ObjectUpdate& update) {
    const auto alpha = static_cast<unsigned char>(mod::g_menuVisualsOther->radarAlpha->GetValue());
    auto* window = static_cast<RadarWindow*>(parent);
    rect.w = window->GetRect().w;
    rect.h = window->GetRect().h - window->GetHeaderHeight();
    auto bounds = CalcRect(update);
    ++bounds.x;
    bounds.w -= 2;
    --bounds.h;
    const int centerX = bounds.x + bounds.w / 2, centerY = bounds.y + bounds.h / 2;
    {
        gfx::AutoScissorScope clip(update.render, gfx::Scissor(bounds));
        gfx::CanvasRect background(&update.render->GetRenderList(), nullptr);
        background.SetColor({0, 0, 0, alpha});
        background.DrawFilled(bounds);
        DrawMapTexture(update, centerX, centerY);
    }
    auto* local = sdk::GetLocalPlayer();
    if (!local) return;
    const auto& position = local->vtable->getAbsOrigin(local);
    playerOrigin = {position.x, position.y};
    yaw = mod::g_espOverlay->GetViewAngles().yaw;
    const float angle = DegToRad(yaw - 90.0f);
    const float sin = std::sin(angle), cos = std::cos(angle);
    const float halfWidth = bounds.w * 0.5f;
    const float scale = halfWidth / mod::g_menuVisualsOther->radarRange->GetValue();
    pixelsPerUnit = {scale, scale};
    auto* resource = static_cast<sdk::CSPlayerResource*>(sdk::PlayerResource::Get());
    const int carrier = resource ? resource->PlayerC4() : 0;
    const int localIndex = local->networkable.vtable->entityIndex(&local->networkable);
    const gfx::Color white{255, 255, 255, 255};
    if (carrier == localIndex) DrawBomb(update, centerX, centerY, white);
    else DrawPoint(update, centerX, centerY, white);

    for (const auto& entry : mod::g_espOverlay->GetDrawnEntities()) {
        auto* entity = entry.entity;
        const auto& origin = entity->vtable->getAbsOrigin(entity);
        const float dx = origin.x - playerOrigin.x, dy = playerOrigin.y - origin.y;
        float x = (dx * cos - dy * sin) * scale;
        float y = (dy * cos + dx * sin) * scale;
        const float distance = std::max(std::abs(x), std::abs(y));
        if (distance > halfWidth) {
            x *= halfWidth / distance;
            y *= halfWidth / distance;
        }
        x = (x + 0.5f) + centerX;
        y = (y + 0.5f) + centerY;
        if (entity->IsA<sdk::CSPlayer>(true)) {
            auto* player = static_cast<sdk::CSPlayer*>(entity);
            auto color = mod::g_menuVisualsEsp->GetEntityFriendly()->GetBoxColor(player);
            if (player->IsEnemyTo(local)) color = mod::g_menuVisualsEsp->GetEntityEnemy()->GetBoxColor(player);
            if (entry.alpha < 1.0f) color.a = 127;
            auto* network = player->vtable->getNetworkable(player);
            if (network->vtable->entityIndex(network) == carrier && carrier != localIndex)
                DrawBomb(update, x, y, color);
            else
                DrawPoint(update, x, y, color);
        } else if (entity->IsA<sdk::WeaponCSBase>(true)) {
            if (reinterpret_cast<sdk::WeaponCSBase*>(entity)->GetItemDefinitionIndex() == 49)
                DrawBomb(update, x, y, white);
        } else if (entity->IsBaseClass(sdk::PlantedC4::__table_DT_PlantedC4, true)) {
            DrawBomb(update, x, y, {255, 66, 0, 255});
        }
    }
}
}
