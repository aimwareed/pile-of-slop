#pragma once

namespace dt {

struct Vector2 {
    float x;
    float y;

    Vector2(float x, float y);
    float dist2(const Vector2& other) const;
    float norm2() const;
};

bool almost_equal(const Vector2& a, const Vector2& b, int ulp = 2);

}
