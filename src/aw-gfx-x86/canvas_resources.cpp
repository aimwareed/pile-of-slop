#include "canvas_resources.hpp"
#include "renderresources.hpp"

#include <array>

namespace aw::rsrc {
struct Resource;
extern Resource gfx_rsrc_box_shadow_outline_png;
extern Resource gfx_rsrc_box_shadow_inset_png;
extern Resource gfx_rsrc_box_round_fill_png;
extern Resource gfx_rsrc_box_round_outline_png;
extern Resource gfx_rsrc_circle_shadow_outline_png;
} // namespace aw::rsrc

namespace aw::gfx {

void CanvasResources::LoadResources(RenderResources* resources) {
    boxShadowOutline = resources->LoadTexture(&aw::rsrc::gfx_rsrc_box_shadow_outline_png, 3u);
    boxShadowInset = resources->LoadTexture(&aw::rsrc::gfx_rsrc_box_shadow_inset_png, 3u);
    boxRoundFill = resources->LoadTexture(&aw::rsrc::gfx_rsrc_box_round_fill_png, 3u);
    boxRoundOutline = resources->LoadTexture(&aw::rsrc::gfx_rsrc_box_round_outline_png, 3u);
    circleShadowOutline = resources->LoadTexture(&aw::rsrc::gfx_rsrc_circle_shadow_outline_png, 3u);

    std::array<unsigned char, 32 * 32 * 4> whitePixels{};
    whitePixels.fill(0xFFu);

    white = resources->CreateTexture(32u, 32u, 1u);
    if (white) {
        white->SetName("white");
        white->QueueUpdate(whitePixels.data());
    }
}

} // namespace aw::gfx
