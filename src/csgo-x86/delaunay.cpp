#include "delaunay.hpp"
#include "edge.hpp"
#include "numeric.hpp"

#include <algorithm>
#include <cmath>

namespace dt {

std::vector<Triangle>& Delaunay::triangulate(std::vector<Vector2>& points) {
    vertices_ = &points;
    triangles_.clear();
    if (points.empty()) return triangles_;

    Vector2 low = points.front(), high = low;
    for (const auto& p : points) {
        low.x = std::fmin(low.x, p.x);
        low.y = std::fmin(low.y, p.y);
        high.x = std::fmax(high.x, p.x);
        high.y = std::fmax(high.y, p.y);
    }
    const float span = std::fmax(high.x - low.x, high.y - low.y);
    const Vector2 mid(half(low.x + high.x), half(low.y + high.y));
    Vector2 left(mid.x - 20 * span, mid.y - span);
    Vector2 top(mid.x, mid.y + 20 * span);
    Vector2 right(mid.x + 20 * span, mid.y - span);

    // Keep the intermediate mesh local while it still refers to the supertriangle.
    std::vector<Triangle> mesh;
    mesh.swap(triangles_);
    mesh.push_back(Triangle(left, top, right));
    std::vector<Edge> boundary;
    for (Vector2& point : points) {
        boundary.clear();
        for (auto& t : mesh) {
            if (t.circumCircleContains(point)) {
                t.bad = true;
                boundary.push_back(Edge(*t.a, *t.b));
                boundary.push_back(Edge(*t.b, *t.c));
                boundary.push_back(Edge(*t.c, *t.a));
            }
        }
        std::erase_if(mesh, [](const Triangle& t) { return t.bad; });
        for (auto first = boundary.begin(); first != boundary.end(); ++first) {
            for (auto next = first + 1; next != boundary.end(); ++next) {
                if (almost_equal(*first, *next)) {
                    first->bad = next->bad = true;
                }
            }
        }
        for (const auto& edge : boundary) {
            if (!edge.bad) mesh.push_back(Triangle(*edge.a, *edge.b, point));
        }
    }
    std::erase_if(mesh, [&](const Triangle& t) {
        return t.containsVertex(left) || t.containsVertex(top) || t.containsVertex(right);
    });
    triangles_.swap(mesh);
    return triangles_;
}

}
