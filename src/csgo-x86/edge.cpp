#include "edge.hpp"

namespace dt {

Edge::Edge(Vector2& a, Vector2& b) : a(&a), b(&b) {}

bool almost_equal(const Edge& a, const Edge& b) {
    return (almost_equal(*a.a, *b.a) && almost_equal(*a.b, *b.b))
        || (almost_equal(*a.a, *b.b) && almost_equal(*a.b, *b.a));
}

}
