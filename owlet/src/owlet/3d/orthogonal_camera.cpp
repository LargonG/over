#include <owlet/3d/core.h>
#include <owlet/3d/orthogonal_camera.h>
#include <glm/ext/matrix_transform.hpp>

namespace owlet::d3 {

OrthogonalCamera::OrthogonalCamera(Settings st, SpaceSettings& space)
    : position(st.position), target(st.target), box_1(st.box_1), box_2(st.box_2), clip(st.clip), m_settings(&space) {}

glm::mat4 OrthogonalCamera::ViewMatrix() const noexcept {
    return glm::lookAt(position, target, m_settings->global_up);
}

glm::mat4 OrthogonalCamera::ProjectionMatrix() const noexcept {
    return glm::ortho(box_1.x, box_2.x, box_1.y, box_2.y, clip.x, clip.y);
}

glm::mat4 OrthogonalCamera::ViewProjectionMatrix() const noexcept {
    return ProjectionMatrix() * ViewMatrix();
}

}    // namespace owlet::d3
