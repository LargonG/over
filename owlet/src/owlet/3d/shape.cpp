#include <owlet/3d/shape.h>

#include <span>
#include <vector>

#include <owlet/debug/assert.h>
#include <owlet/debug/require.h>
#include <owlet/types.h>

#include <glm/geometric.hpp>

namespace owlet::d3 {
std::vector<int32> ConvertElements(std::span<glm::ivec3> elements) {
    std::vector<int32> result;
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
    std::vector<glm::vec3> vbuf = {
        {-1, -1, 0},
        {1, -1, 0},
        {1, 1, 0},
        {-1, 1, 0},
    };
    std::vector<glm::ivec3> ibuf = {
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
    std::vector<glm::vec3> vbuf = {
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

    std::vector<glm::ivec3> ibuf = {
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
    std::vector<glm::vec3> vbuf = {
        {-1, 0, 1},    // 0 left forward
        {1, 0, 1},     // 1 right forward
        {1, 0, -1},    // 2 right backward
        {-1, 0, -1}    // 3 left backward
    };

    std::vector<glm::ivec3> ibuf = {{0, 1, 2}, {2, 3, 0}};

    return Shape{
        .vertices = std::move(vbuf),          //
        .elements = ConvertElements(ibuf),    //
        .strip = false                        //
    };
}
std::vector<glm::vec3> GenerateNormals(const Shape& shape) {
    debug::Require(not shape.strip, "Implementation for strip=true is undefined (not implemented & tested)");
    debug::Assert(shape.elements.size() % 3 == 0);

    std::vector<glm::vec3> result(shape.vertices.size());

    for (usize i = 0; i * 3 < shape.elements.size(); i++) {
        auto first = shape.elements[i * 3];
        auto second = shape.elements[i * 3 + 1];
        auto third = shape.elements[i * 3 + 2];

        auto first_vec = shape.vertices[second] - shape.vertices[first];
        auto second_vec = shape.vertices[third] - shape.vertices[second];
        auto third_vec = shape.vertices[first] - shape.vertices[third];

        result[first] += glm::cross(third_vec, first_vec);
        result[second] += glm::cross(first_vec, second_vec);
        result[third] += glm::cross(second_vec, third_vec);
    }

    for (auto& x : result) {
        x = glm::normalize(x);
    }

    return result;
}

}    // namespace owlet::d3
