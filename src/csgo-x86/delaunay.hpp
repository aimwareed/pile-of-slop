#pragma once
#include "triangle.hpp"

#include <vector>

namespace dt {

class Delaunay {
public:
    // Returned triangles borrow their vertices from the caller's vector.
    std::vector<Triangle>& triangulate(std::vector<Vector2>& points);

private:
    std::vector<Triangle> triangles_;
    std::vector<Vector2>* vertices_ = nullptr;
};

}
