#include <owlet/controllers/fpv_controller.h>

#include <owlet/3d/core.h>

#include <glm/ext/quaternion_common.hpp>

#include <fmt/core.h>

namespace owlet::controllers {

FpvController::FpvController(float forward_speed, float side_speed, float backward_speed, float sensitivity,
                             d3::Transform* transform, d3::Camera* camera)
    : m_forward_speed(forward_speed),
      m_side_speed(side_speed),
      m_backward_speed(backward_speed),
      m_sensitivity(sensitivity),
      m_transform(transform),
      m_camera(camera),
      m_tmp(glm::zero<glm::vec3>()) {
    fmt::println("{:f}, {:f}. {:f}", m_tmp.x, m_tmp.y, m_tmp.z);
}

void FpvController::Move(glm::vec2 position_direction, glm::vec2 rotation_direction, float dt) {
    auto pos_dir = glm::length2(position_direction) == 0 ? glm::zero<glm::vec3>() : glm::normalize(position_direction);
    auto rot_dir = rotation_direction;

    float d_pitch = rot_dir.y / 2.0f;
    float d_yaw = -rot_dir.x / 2.0f * m_camera->AspectRatio();

    auto dw = glm::vec3(d_pitch, d_yaw, 0) * m_camera->Fov() * m_sensitivity;
    m_tmp += dw;

    float fpi = glm::pi<float>();
    float border = fpi * 4.0f / 9.0f;

    m_tmp.x = glm::clamp(m_tmp.x, -border, border);
    m_tmp.y = glm::mod(m_tmp.y, 2 * fpi);

    m_transform->rotation = glm::quat(m_tmp);

    auto first = m_transform->Forward(m_camera->Space());
    if (pos_dir.x > 0) {
        first *= m_forward_speed;
    } else {
        first *= m_backward_speed;
    }

    auto second = m_transform->Right(m_camera->Space()) * m_side_speed;

    first *= pos_dir.x;
    second *= pos_dir.y;

    m_transform->position += (first + second) * dt;
    m_camera->SetPosition(m_transform->position);

    auto angle = glm::eulerAngles(m_transform->rotation);
    // fmt::println("angle: {:f} {:f} {:f}", angle.x, angle.y, angle.z);

    fmt::println("{:.2f}, {:.2f}, {:.2f}", m_tmp.x, m_tmp.y, m_tmp.z);

    m_camera->SetTarget(m_transform->position + m_transform->Forward(m_camera->Space()));
}

}    // namespace owlet::controllers
