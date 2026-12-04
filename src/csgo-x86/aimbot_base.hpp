#pragma once

namespace aw::csgo::sdk { class CSPlayer; }
namespace aw::csgo::mod {
class AimbotBase {
public:
    bool IsValidTarget(sdk::CSPlayer* player, bool requireActive);
};
}
