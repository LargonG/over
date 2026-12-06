#include <owlet/3d/transform.h>

#include <owlet/3d/core.h>

#include <fmt/core.h>
#include <glm/ext/matrix_transform.hpp>
#include <glm/glm.hpp>

namespace owlet::d3 {
Transform::Transform() noexcept
    : position(0.0f), rotation(glm::quat_identity<float, glm::packed_highp>()), scale(1.0f) {}

glm::vec3 Transform::Forward(SpaceSettings& st) const noexcept {
    auto forward = st.GlobalForward();
    auto m = glm::toMat4(rotation) * glm::vec4(forward, 0.0f);
    auto direction = glm::normalize(glm::vec3(m));
    return direction;
}

glm::vec3 Transform::Backward(SpaceSettings& st) const noexcept {
    return -Forward(st);
}

glm::vec3 Transform::Right(SpaceSettings& st) const noexcept {
    auto m = glm::toMat4(rotation) * glm::vec4(st.global_right, 1.0f);
    auto direction = glm::normalize(glm::vec3(m));
    return direction;
}

glm::vec3 Transform::Left(SpaceSettings& st) const noexcept {
    return -Right(st);
}
glm::mat4 Transform::Matrix(SpaceSettings&) const noexcept {
    auto pos = glm::translate(glm::mat4(1.0f), position);
    auto rot = glm::toMat4(rotation);
    auto sca = glm::scale(glm::mat4(1.0), scale);
    return pos * rot * sca;
}
}    // namespace owlet::d3
