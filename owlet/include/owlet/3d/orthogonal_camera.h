#pragma once

#include <owlet/3d/core.h>
#include <glm/glm.hpp>

namespace owlet::d3 {
using glm::vec2;
using glm::vec3;

struct OrthogonalCamera final {
  public:
    struct Settings {
        glm::vec3 position;
        glm::vec3 target;

        glm::vec2 box_1;
        glm::vec2 box_2;

        glm::vec2 clip;
    };

    OrthogonalCamera(Settings, SpaceSettings&);

    glm::mat4 ViewMatrix() const noexcept;
    glm::mat4 ProjectionMatrix() const noexcept;
    glm::mat4 ViewProjectionMatrix() const noexcept;

    glm::vec3 position;
    glm::vec3 target;

    glm::vec2 box_1;
    glm::vec2 box_2;
    glm::vec2 clip;

  private:
    SpaceSettings* m_settings;
};

}    // namespace owlet::d3
