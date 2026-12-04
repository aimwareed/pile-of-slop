#include "triangle.hpp"
#include "numeric.hpp"

namespace dt {

Triangle::Triangle(Vector2& a, Vector2& b, Vector2& c) : a(&a), b(&b), c(&c) {}

bool Triangle::containsVertex(const Vector2& point) const {
    return almost_equal(*a, point) || almost_equal(*b, point) || almost_equal(*c, point);
}

bool Triangle::circumCircleContains(const Vector2& point) const {
    const float aa = a->norm2(), bb = b->norm2(), cc = c->norm2();
    const float dx1 = c->x - b->x, dx2 = a->x - c->x, dx3 = b->x - a->x;
    const float dy1 = c->y - b->y, dy2 = a->y - c->y, dy3 = b->y - a->y;
    const float x = half((dy1 * aa + dy2 * bb + dy3 * cc) /
                         (dy2 * b->x + dy1 * a->x + dy3 * c->x));
    const float y = half((dx1 * aa + dx2 * bb + dx3 * cc) /
                         (dx2 * b->y + dx1 * a->y + dx3 * c->y));
    const Vector2 center(x, y);
    return point.dist2(center) <= a->dist2(center);
}

}
