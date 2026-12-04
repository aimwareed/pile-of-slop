#include "draw_chams_model.hpp"

namespace aw::csgo::mod {
DrawChamsModel::DrawChamsModel(hk::DrawModelVars& input) : hk::DrawModelVars(input), original(&input) {}
DrawChamsModel::~DrawChamsModel() {
    if (original) original->drawOriginal = drawOriginal;
}
}
