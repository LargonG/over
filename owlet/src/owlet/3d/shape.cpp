#include <owlet/3d/shape.h>

#include <span>
#include <tuple>
#include <vector>

#include <owlet/debug/assert.h>
#include <owlet/debug/require.h>
#include <owlet/types.h>

#include <glm/geometric.hpp>

namespace owlet::d3 {
ivecs ConvertElements(ispan3 elements) {
    ivecs result;
    result.reserve(elements.size() * 3);

    for (const auto& element : elements) {
        result.push_back(element.x);
        result.push_back(element.y);
        result.push_back(element.z);
    }
    result.shrink_to_fit();

    return result;
}

Shape Quad() {
    vecs3 vbuf = {
        {-1, -1, 0},
        {1, -1, 0},
        {1, 1, 0},
        {-1, 1, 0},
    };
    ivecs3 ibuf = {
        {0, 1, 2},
        {2, 3, 0},
    };

    return Shape{
        .vertices = std::move(vbuf),
        .elements = ConvertElements(ibuf),
        .strip = false,
    };
}

Shape Cube() {
    vecs3 vbuf = {
        // front
        {-1, -1, 1},    // 0
        {1, -1, 1},     // 1
        {1, 1, 1},      // 2
        {-1, 1, 1},     // 3
        // right
        {1, -1, 1},     // 4
        {1, -1, -1},    // 5
        {1, 1, -1},     // 6
        {1, 1, 1},      // 7
        // back
        {1, -1, -1},     // 8
        {-1, -1, -1},    // 9
        {-1, 1, -1},     // 10
        {1, 1, -1},      // 11
        // left
        {-1, -1, -1},    // 12
        {-1, -1, 1},     // 13
        {-1, 1, 1},      // 14
        {-1, 1, -1},     // 15
        // up
        {-1, 1, 1},     // 16
        {1, 1, 1},      // 17
        {1, 1, -1},     // 18
        {-1, 1, -1},    // 19
        // down
        {-1, -1, -1},    // 20
        {1, -1, -1},     // 21
        {1, -1, 1},      // 22
        {-1, -1, 1}      // 23
    };

    ivecs3 ibuf = {
        {0, 1, 2},       // forward 0
        {2, 3, 0},       // forward 1
        {4, 5, 6},       // right 0
        {6, 7, 4},       // right 1
        {8, 9, 10},      // backward 0
        {10, 11, 8},     // backward 1
        {12, 13, 14},    // left 0
        {14, 15, 12},    // left 1
        {16, 17, 18},    // up 0
        {18, 19, 16},    // up 1
        {20, 21, 22},    // down 0
        {22, 23, 20},    // down 1
    };

    return Shape{
        .vertices = std::move(vbuf),          //
        .elements = ConvertElements(ibuf),    //
        .strip = false                        //
    };
}

Shape Plane() {
    vecs3 vbuf = {
        {-1, 0, 1},    // 0 left forward
        {1, 0, 1},     // 1 right forward
        {1, 0, -1},    // 2 right backward
        {-1, 0, -1}    // 3 left backward
    };

    ivecs3 ibuf = {{0, 1, 2}, {2, 3, 0}};

    return Shape{
        .vertices = std::move(vbuf),          //
        .elements = ConvertElements(ibuf),    //
        .strip = false                        //
    };
}
std::vector<glm::vec3> GenerateNormals(const std::span<glm::vec3> vertices) {
    vecs3 result(vertices.size());

    for (usize i = 0; i * 3 < vertices.size(); i++) {
        auto first = i * 3;
        auto second = i * 3 + 1;
        auto third = i * 3 + 2;

        auto first_vec = vertices[second] - vertices[first];
        auto second_vec = vertices[third] - vertices[second];
        auto third_vec = vertices[first] - vertices[third];

        result[first] = glm::normalize(glm::cross(third_vec, first_vec));
        result[second] = glm::normalize(glm::cross(first_vec, second_vec));
        result[third] = glm::normalize(glm::cross(second_vec, third_vec));
    }

    return result;
}

std::tuple<std::vector<glm::vec3>, std::vector<glm::vec3>> GenerateTangents(const std::span<glm::vec3> vertices,
                                                                            const std::span<glm::vec2> uvs) {
    vecs3 tangents(vertices.size());
    vecs3 bitangents(vertices.size());

    // note: draw elements is not supported for this kind of data (or it's meaningless)
    for (usize i = 0; i * 3 < vertices.size(); i++) {
        for (int32 j = 0; j < 3; j++) {
            auto current = i * 3 + j;
            auto next = i * 3 + (j + 1) % 3;
            auto prev = i * 3 + (j + 2) % 3;

            auto next_vec = vertices[next] - vertices[current];
            auto prev_vec = vertices[prev] - vertices[current];

            auto next_uv = uvs[next] - uvs[current];
            auto prev_uv = uvs[prev] - uvs[current];

            glm::mat2x3 dvecs = {next_vec, prev_vec};
            glm::mat2 duvs = {next_uv, prev_uv};

            glm::mat2x3 r = dvecs * glm::inverse(duvs);

            tangents[current] = r[0];
            bitangents[current] = r[1];
        }
    }

    return std::make_tuple(tangents, bitangents);
}

std::vector<glm::vec3> Flatten(const Shape& shape) {
    vecs3 vertices(shape.elements.size());

    for (usize i = 0; i < shape.elements.size(); i++) {
        vertices[i] = shape.vertices[shape.elements[i]];
    }

    return vertices;
}

}    // namespace owlet::d3
