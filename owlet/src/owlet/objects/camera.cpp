#include <owlet/objects/camera.h>

#include <fmt/core.h>
#include <glm/ext/vector_float2.hpp>
#include <glm/gtc/constants.hpp>

namespace owlet::objects {
Camera::Camera(d3::SpaceSettings& space_settings, Settings settings)
    : m_transform(),
      m_camera(settings.aspect_ratio, settings.start_position, glm::zero<glm::vec3>(), settings.field_of_view,
               settings.near_clamp, settings.far_clamp, space_settings),
      m_controller(settings.forward_speed, settings.side_speed, settings.backward_speed, settings.sensitivity,
                   settings.vertical_border, &m_transform, &m_camera),
      m_movement(glm::zero<glm::vec2>()),
      m_rotation_movement(glm::zero<glm::vec2>()) {}

void Camera::Commit(float dt) {
    m_controller.Move(m_movement, m_rotation_movement, dt);

    m_rotation_movement = glm::zero<glm::vec2>();
}

void Camera::Accumulate(glm::vec2 movement, glm::vec2 rotation_movement) {
    m_movement += movement;
    m_rotation_movement += rotation_movement;
}

void Camera::ObserveKeyEvents(int32 key_code, int32, int32 key_action, int32) {
    auto fn = [](int32 key_code, int32 key_action, int32 flag_key_code) -> float {
        float pressed = static_cast<float>(key_code == flag_key_code);

        switch (key_action) {
            case 0:
                return -pressed;
            case 1:
                return pressed;
            default:
                return 0.0f;
        }
    };

    glm::vec2 movement = glm::zero<glm::vec2>();
    movement += glm::vec2(1.0f, 0.0f) * fn(key_code, key_action, GLFW_KEY_W);
    movement += glm::vec2(-1.0f, 0.0f) * fn(key_code, key_action, GLFW_KEY_S);
    movement += glm::vec2(0.0f, 1.0f) * fn(key_code, key_action, GLFW_KEY_D);
    movement += glm::vec2(0.0f, -1.0f) * fn(key_code, key_action, GLFW_KEY_A);

    Accumulate(movement, glm::zero<glm::vec2>());
}

void Camera::ObserveMouseMovement(float dx, float dy, int32 window_width, int32 window_height) {
    // actual:
    // delta_x > 0 => right
    //         < 0 => left
    // delta_y > 0 => down
    // delta_y < 0 => up

    // yaw axis: up =>
    // < 0 -> rotate right
    // > 0 -> rotate left
    auto hx = -dx / window_width;
    // pitch axis: right =>
    // < 0 -> rotate down
    // > 0 -> rotate up
    auto hy = -dy / window_height;

    Accumulate(glm::zero<glm::vec2>(), glm::vec2(hx, hy));
}

}    // namespace owlet::objects
