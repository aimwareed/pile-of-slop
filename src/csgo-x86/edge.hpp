#pragma once
#include "vector2.hpp"

namespace dt {

struct Edge {
    Vector2* a;
    Vector2* b;
    bool bad = false;

    Edge(Vector2& a, Vector2& b);
};

bool almost_equal(const Edge& a, const Edge& b);

}
