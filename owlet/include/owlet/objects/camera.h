#pragma once

#include <GLFW/glfw3.h>

#include <owlet/3d/camera.h>
#include <owlet/3d/transform.h>
#include <owlet/controllers/fpv_controller.h>

#include <owlet/types.h>

#include <glm/glm.hpp>

namespace owlet::objects {
struct Camera {
  public:
    struct Settings final {
        float forward_speed;
        float backward_speed;
        float side_speed;
        float sensitivity;
        float vertical_border;

        int32 forward_key = GLFW_KEY_W;
        int32 backward_key = GLFW_KEY_S;
        int32 right_key = GLFW_KEY_D;
        int32 left_key = GLFW_KEY_A;

        float aspect_ratio = 16.0f / 9.0f;
        glm::vec3 start_position = glm::zero<glm::vec3>();
        glm::vec3 start_rotation = glm::zero<glm::vec3>();

        float field_of_view = glm::radians(45.0f);
        float near_clamp = 0.01f;
        float far_clamp = 100.0f;
    };

  public:
    Camera(d3::SpaceSettings&, Settings);

    void Commit(float dt);
    void Accumulate(glm::vec2 movement, glm::vec2 rotation_movement);

    void ObserveKeyEvents(int32 key_code, int32 scan_code, int32 key_action, int32 key_mode);
    void ObserveMouseMovement(float dx, float dy, int32 window_width, int32 window_height);

    auto& GetTransform() noexcept { return m_transform; }
    auto& GetCamera() noexcept { return m_camera; }

  protected:
    d3::Transform m_transform;
    d3::Camera m_camera;
    controllers::FpvController m_controller;

    glm::vec2 m_movement;
    glm::vec2 m_rotation_movement;
};
}    // namespace owlet::objects
