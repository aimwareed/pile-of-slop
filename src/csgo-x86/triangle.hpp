#pragma once
#include "vector2.hpp"

#include <cstddef>

namespace dt {

struct Triangle {
    Vector2* a;
    Vector2* b;
    Vector2* c;
    std::byte reserved[4]; // Inferred storage. The constructor leaves these bytes untouched.
    bool bad = false;

    Triangle(Vector2& a, Vector2& b, Vector2& c);
    bool circumCircleContains(const Vector2& point) const;
    bool containsVertex(const Vector2& point) const;
};

static_assert(sizeof(void*) != 4 || (sizeof(Triangle) == 20 && offsetof(Triangle, bad) == 16));

}
