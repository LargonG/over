#pragma once

#include <span>
#include <vector>

#include <owlet/types.h>

#include <glm/glm.hpp>

namespace owlet::d3 {

// it was a mistake...
using span3 = std::span<glm::vec3>;
using span2 = std::span<glm::vec2>;
using ispan = std::span<int32>;
using ispan3 = std::span<glm::ivec3>;

using vecs3 = std::vector<glm::vec3>;
using vecs2 = std::vector<glm::vec2>;
using ivecs = std::vector<int32>;
using ivecs3 = std::vector<glm::ivec3>;

struct Shape {
    std::vector<glm::vec3> vertices;
    std::vector<int32> elements;
    bool strip = false;
};

template <typename T>
usize bufsize(const std::vector<T>& values) {
    return values.size() * sizeof(T);
}

template <typename T>
usize bufsize(std::span<T> values) {
    return values.size() * sizeof(T);
}

Shape Quad();
Shape Cube();
Shape Plane();

vecs3 Flatten(const Shape& shape);
ivecs ConvertElements(ispan3 elements);

vecs3 GenerateNormals(const span3 vertices);
std::tuple<vecs3, vecs3> GenerateTangents(const span3 vertices, const span2 uvs);

}    // namespace owlet::d3
