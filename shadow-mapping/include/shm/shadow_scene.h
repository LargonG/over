#pragma once

#include <owlet/3d/core.h>
#include <owlet/3d/orthogonal_camera.h>
#include <owlet/3d/transform.h>
#include <owlet/controllers/fpv_controller.h>
#include <owlet/engine/scene.h>
#include <owlet/gl/buffer.h>
#include <owlet/gl/frame_buffer.h>
#include <owlet/gl/program.h>
#include <owlet/gl/shader.h>
#include <owlet/gl/state.h>
#include <owlet/gl/texture.h>
#include <owlet/gl/utils/material.h>
#include <owlet/gl/vertex_array.h>
#include <owlet/objects/camera.h>

#include <owlet/light/phong/core.h>

namespace shm {

using owlet::int32;

namespace gpu = owlet::gl;

struct ShadowScene : owlet::engine::Scene {
  public:
    ShadowScene(owlet::gl::Context* gl);

    void Load() override;
    void Unload() override;

    void Update(float dt) override;

    void OnCursorPositionChanged(float dx, float dy) override;
    void OnInput(int32 key_code, int32 scan_code, int32 action, int32 mode) override;

  protected:
    owlet::d3::SpaceSettings m_settings;

    gpu::FrameBuffer m_depth_map;
    gpu::Texture2D m_depth_map_tbuf;

    owlet::d3::OrthogonalCamera m_light_camera;

    gpu::VertexArray m_cube;
    gpu::Buffer m_vcube;
    gpu::Buffer m_icube;
    owlet::d3::Transform m_tcube;

    gpu::VertexArray m_plane;
    gpu::Buffer m_vplane;
    gpu::Buffer m_iplane;
    owlet::d3::Transform m_tplane;

    gpu::VertexShader m_vertex_shader;
    gpu::FragmentShader m_fragment_shader;

    gpu::Program m_prog;
    gpu::Material m_material;
    gpu::State m_state;

    gpu::VertexShader m_shadow_vertex_shader;
    gpu::FragmentShader m_shadow_fragment_shader;
    gpu::Program m_shadow_program;
    gpu::Material m_shadow_material;

    owlet::objects::Camera m_player_camera;
};
}    // namespace shm
