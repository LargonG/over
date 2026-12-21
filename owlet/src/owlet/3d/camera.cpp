#include <owlet/3d/camera.h>

#include <owlet/3d/core.h>

#include <glm/ext/matrix_transform.hpp>
#include <glm/glm.hpp>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/transform.hpp>

namespace owlet::d3 {
Camera::Camera()
    : m_st(nullptr), m_aspect_ratio(0), m_fov(0), m_position(0), m_target(0), m_global_up(0), m_clip(0, 0) {}

Camera::Camera(float aspect_ratio, glm::vec3 position, glm::vec3 target, float fov, float near, float far,
               SpaceSettings& st)
    : m_st(&st),
      m_aspect_ratio(aspect_ratio),
      m_fov(fov),
      m_position(position),
      m_target(target),
      m_global_up(st.global_up),
      m_clip(near, far) {}

Camera::Camera(float aspect_ratio, glm::vec3 position, glm::vec3 target, glm::vec3 global_up, float fov, float near,
               float far)
    : m_st(nullptr),
      m_aspect_ratio(aspect_ratio),
      m_fov(fov),
      m_position(position),
      m_target(target),
      m_global_up(global_up),
      m_clip(near, far) {}

glm::mat4 Camera::ViewMatrix() const noexcept {
    if (not m_st) {
        return glm::lookAt(m_position, m_target, m_global_up);
    }
    return glm::lookAt(m_position, m_target, m_st->global_up);
}

glm::mat4 Camera::ProjectionMatrix() const noexcept {
    return glm::perspective(m_fov, m_aspect_ratio, m_clip.x, m_clip.y);
}

glm::mat4 Camera::ViewProjectionMatrix() const noexcept {
    return ProjectionMatrix() * ViewMatrix();
}

void Camera::SetPosition(glm::vec3 position) {
    m_position = position;
}

void Camera::SetTarget(glm::vec3 target) {
    m_target = target;
}

void Camera::SetSpace(SpaceSettings& st) {
    m_st = &st;
}

void Camera::SetClip(glm::vec2 clip) {
    m_clip = clip;
}

void Camera::SetAspectRatio(float aspect_ratio) {
    m_aspect_ratio = aspect_ratio;
}

void Camera::SetFov(float fov) {
    m_fov = fov;
}

}    // namespace owlet::d3
