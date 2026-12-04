#include "vector2.hpp"
#include "numeric.hpp"

namespace dt {

Vector2::Vector2(float x, float y) : x(x), y(y) {}

float Vector2::dist2(const Vector2& other) const {
    const float dx = x - other.x;
    const float dy = y - other.y;
    return dx * dx + dy * dy;
}

float Vector2::norm2() const {
    return x * x + y * y;
}

bool almost_equal(const Vector2& a, const Vector2& b, int ulp) {
    return almost_equal(a.x, b.x, ulp) && almost_equal(a.y, b.y, ulp);
}

}
