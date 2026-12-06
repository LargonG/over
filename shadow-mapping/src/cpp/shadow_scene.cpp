#include <fmt/base.h>
#include <owlet/3d/orthogonal_camera.h>
#include <owlet/debug/log.h>
#include <owlet/debug/require.h>
#include <owlet/gl/utils/material.h>
#include <shm/app.h>
#include <shm/shadow_scene.h>

#include <filesystem>
#include <glm/ext/vector_float3.hpp>
#include <ostream>
#include <tuple>

#include <owlet/utils/files.h>

#include <owlet/3d/shape.h>
#include <owlet/gl/allocator.h>
#include <owlet/gl/buffer.h>
#include <owlet/gl/context.h>
#include <owlet/gl/targets/index_buffer.h>
#include <owlet/gl/texture.h>

#include <fmt/core.h>

#include <glm/ext/matrix_transform.hpp>

namespace shm {

using namespace owlet;

ShadowScene::ShadowScene(owlet::gl::Context* gl)
    : owlet::engine::Scene(gl),
      m_settings(owlet::d3::SpaceSettings{
          .global_up = glm::vec3(0.0f, 1.0f, 0.0f),
          .global_right = glm::vec3(1.0f, 0.0f, 0.0f),
      }),
      // sunlight
      m_depth_map(gl),
      m_depth_map_tbuf(gl),
      m_light_camera(
          d3::OrthogonalCamera::Settings{
              .position = glm::vec3(-10.0f, 10.0f, -10.0f),
              .target = glm::vec3(0, 0, 0),
              .box_1 = {-10.0f, -7.f},
              .box_2 = {10.0f, 4.0f},
              .clip = {1.0f, 50.0f},
          },
          m_settings),
      // cube object
      m_cube(gl),
      m_vcube(gl),
      m_icube(gl),
      m_tcube(),
      // plance object
      m_plane(gl),
      m_vplane(gl),
      m_iplane(gl),
      m_tplane(),
      // shaders
      m_vertex_shader(gl),
      m_fragment_shader(gl),
      m_prog(gl),
      m_material(m_prog),
      m_state(gl),
      // shadow shaders
      m_shadow_vertex_shader(gl),
      m_shadow_fragment_shader(gl),
      m_shadow_program(gl),
      m_shadow_material(m_shadow_program),
      // other
      m_player_camera(m_settings, owlet::objects::Camera::Settings{
                                      .forward_speed = 10.0f,
                                      .backward_speed = 2.0f,
                                      .side_speed = 5.0f,
                                      .sensitivity = 1.0f,
                                      .vertical_border = 0.001f,
                                  }) {
    glfwSetInputMode(App::Instance()->MainWindow().Raw(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    gl->ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
}

void ShadowScene::Load() {
    const std::tuple<int32, int32> depth_map_size = std::make_tuple(1024, 1024);

    m_depth_map_tbuf    // light shadow texture buffer
        .Alloc(GL_DEPTH_COMPONENT32F, depth_map_size)
        .Filter(gpu::TextureMinFilter::Near, gpu::TextureMagFilter::Near)
        .Wrap(gpu::TextureWrap::ToBorder, gpu::TextureWrap::ToBorder)
        .Border(1.0f, 1.0f, 1.0f, 1.0f)    //
        ;

    m_depth_map    // light shadow frame buffer
        .Attach(GL_DEPTH_ATTACHMENT, 0, m_depth_map_tbuf)
        .DrawBuffer(GL_NONE)
        .ReadBuffer(GL_NONE)    //
        ;

    debug::Require(m_depth_map.IsValid(GL_FRAMEBUFFER), "Shadow framebuffer is not valid");

    auto shp = d3::Cube();

    std::vector<glm::vec2> cube_uv = {
        {0, 0},    // 0
        {1, 0},    // 1
        {1, 1},    // 2
        {0, 1},    // 3
        {1, 0},    // 4
        {0, 0},    // 5
        {0, 1},    // 6
        {1, 1},    // 7
    };

    std::vector<glm::vec2> plane_uv = {
        {0, 0},    //
        {1, 0},    //
        {1, 1},    //
        {0, 1}     //
    };

    auto normals = d3::GenerateNormals(shp);

    m_vcube                                                 //
        .Alloc(shp.VerticesInBytes()                        //
                   + cube_uv.size() * sizeof(glm::vec2)     // uv
                   + normals.size() * sizeof(glm::vec3),    // normals
               nullptr, gl::Buffer::Usage::StaticDraw)
        .Write(0, shp.VerticesInBytes(), shp.vertices.data())
        .Write(shp.VerticesInBytes(), cube_uv.size() * sizeof(glm::vec2), cube_uv.data())
        .Write(shp.VerticesInBytes() + cube_uv.size() * sizeof(glm::vec2), normals.size() * sizeof(glm::vec3),
               normals.data());

    m_icube    //
        .Alloc(shp.ElementsInBytes(), shp.elements.data(), gl::Buffer::Usage::StaticDraw);

    m_cube    //
        .Attach(0, m_vcube, 0, sizeof(glm::vec3))
        .Attach(1, m_vcube, shp.VerticesInBytes(), sizeof(glm::vec2))
        .Attach(2, m_vcube, shp.VerticesInBytes() + cube_uv.size() * sizeof(glm::vec2), sizeof(glm::vec3))
        .AttachIndex(m_icube.As<gpu::IndexBuffer>());

    m_cube
        .Format(0, GL_FLOAT, 3, 0)    //
        .Format(1, GL_FLOAT, 2, 0)
        .Format(2, GL_FLOAT, 3, 0)
        .BindFormat(0, 0)
        .BindFormat(1, 1)
        .BindFormat(2, 2)
        .Enable(0)
        .Enable(1)
        .Enable(2);

    auto plane_shape = d3::Plane();

    auto plane_normals = d3::GenerateNormals(plane_shape);

    m_vplane.Alloc(
        plane_shape.VerticesInBytes() + plane_uv.size() * sizeof(glm::vec2) + plane_normals.size() * sizeof(glm::vec3),
        nullptr, gpu::Buffer::Usage::StaticDraw);
    m_vplane.Write(0, plane_shape.VerticesInBytes(), plane_shape.vertices.data());
    m_vplane.Write(plane_shape.VerticesInBytes(), plane_uv.size() * sizeof(glm::vec2), plane_uv.data());
    m_vplane.Write(plane_shape.VerticesInBytes() + plane_uv.size() * sizeof(glm::vec2),
                   plane_normals.size() * sizeof(glm::vec3), plane_normals.data());
    m_iplane.Alloc(plane_shape.ElementsInBytes(), plane_shape.elements.data(), gpu::Buffer::Usage::StaticDraw);

    m_plane    //
        .Attach(0, m_vplane, 0, sizeof(glm::vec3))
        .Attach(1, m_vplane, plane_shape.VerticesInBytes(), sizeof(glm::vec2))
        .Attach(2, m_vplane,    //
                plane_shape.VerticesInBytes() + plane_uv.size() * sizeof(glm::vec2), sizeof(glm::vec3))
        .AttachIndex(m_iplane.As<gpu::IndexBuffer>());

    m_plane    //
        .Format(0, GL_FLOAT, 3, 0)
        .Format(1, GL_FLOAT, 2, 0)
        .Format(2, GL_FLOAT, 3, 0)
        .BindFormat(0, 0)
        .BindFormat(1, 1)
        .BindFormat(2, 2)
        .Enable(0)
        .Enable(1)
        .Enable(2);

    m_tplane.position -= glm::vec3(0, 2, 0);
    m_tplane.scale *= 5.0;
    // compile shaders
    using owlet::utils::ReadFile;
    using std::filesystem::current_path;

    m_vertex_shader.Sources({ReadFile(current_path() / "glsl/cube.vert")});
    m_fragment_shader.Sources({ReadFile(current_path() / "glsl/cube.frag")});

    m_vertex_shader.Compile();
    m_fragment_shader.Compile();
    debug::Require(m_vertex_shader.IsCompiled() && m_fragment_shader.IsCompiled(),
                   fmt::format("Shaders should be compiled\nVertex: {}\nFragment:{}", m_vertex_shader.InfoLog(),
                               m_fragment_shader.InfoLog()));

    m_prog    //
        .Attach(m_vertex_shader)
        .Attach(m_fragment_shader)
        .Link();

    debug::Require(m_prog.IsLinked(), fmt::format("Link error: {}", m_prog.InfoLog()));

    m_material.Refresh()
        .Track("u_mvp.model")
        .Track("u_mvp.view")
        .Track("u_mvp.projection")
        .Track("u_depth_map_material", false)
        .Track("u_light_space", false)
        .Track("u_light_position", false)
        .Track("u_camera_position", false);

    m_shadow_vertex_shader.Sources({ReadFile(current_path() / "glsl/depth_map.vert")});
    m_shadow_fragment_shader.Sources({ReadFile(current_path() / "glsl/depth_map.frag")});

    m_shadow_vertex_shader.Compile();
    m_shadow_fragment_shader.Compile();
    debug::Require(m_shadow_vertex_shader.IsCompiled() && m_shadow_fragment_shader.IsCompiled(),
                   fmt::format(                                                   //
                       "Shaders should be compiled\nVertex: {}\nFragment: {}",    //
                       m_shadow_vertex_shader.InfoLog(),                          //
                       m_shadow_fragment_shader.InfoLog()));

    m_shadow_program    //
        .Attach(m_shadow_vertex_shader)
        .Attach(m_shadow_fragment_shader)
        .Link();

    debug::Require(m_shadow_program.IsLinked(), fmt::format("Link error: {}", m_shadow_program.InfoLog()));

    m_shadow_material    //
        .Refresh()
        .Track("u_mvp.model")
        .Track("u_mvp.view")
        .Track("u_mvp.projection");

    m_state.Enable({GL_DEPTH_TEST, GL_CULL_FACE});
}

void ShadowScene::Unload() {}

void ShadowScene::Update(float dt) {
    m_player_camera.Commit(dt);

    auto draw = [&](gpu::Material& mat) {
        mat.UpdateUniform("u_mvp.model", m_tcube.Matrix(m_settings));

        m_cube.Bind();
        m_cube.GL()->DrawElements(GL_TRIANGLES, static_cast<GLsizei>(m_icube.Size<int32>()), GL_UNSIGNED_INT, nullptr);
        m_cube.Unbind();

        mat.UpdateUniform("u_mvp.model", m_tplane.Matrix(m_settings));

        m_plane.Bind();
        m_plane.GL()->DrawElements(GL_TRIANGLES, static_cast<GLsizei>(m_iplane.Size<int32>()), GL_UNSIGNED_INT,
                                   nullptr);
        m_plane.Unbind();
    };

    {
        m_shadow_program.Use();
        auto [width, height] = m_depth_map_tbuf.Size();
        m_shadow_program.GL()->Viewport(0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height));

        m_depth_map.Bind(nullptr, GL_FRAMEBUFFER);
        m_shadow_program.GL()->Clear(GL_DEPTH_BUFFER_BIT);

        m_shadow_material.UpdateUniform("u_mvp.view", m_light_camera.ViewMatrix());
        m_shadow_material.UpdateUniform("u_mvp.projection", m_light_camera.ProjectionMatrix());

        m_state.Begin(nullptr);
        m_state.GL()->CullFace(GL_FRONT);
        draw(m_shadow_material);
        m_state.GL()->CullFace(GL_BACK);
        m_state.End();

        m_depth_map.Unbind();
    }

    {
        m_prog.Use();
        auto [window_width, window_height] = App::Instance()->MainWindow().Size();
        m_prog.GL()->Viewport(0, 0, window_width, window_height);

        m_prog.GL()->Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        m_material.UpdateUniform("u_mvp.view", m_player_camera.GetCamera().ViewMatrix());
        m_material.UpdateUniform("u_mvp.projection", m_player_camera.GetCamera().ProjectionMatrix());
        m_material.UpdateSampler("u_depth_map_material", 0);
        m_material.UpdateUniform("u_light_space", m_light_camera.ViewProjectionMatrix());
        auto light_pos = m_light_camera.position;
        m_material.UpdateUniform("u_light_position", light_pos.x, light_pos.y, light_pos.z);
        auto pos = m_player_camera.GetTransform().position;
        m_material.UpdateUniform("u_camera_position", pos.x, pos.y, pos.z);

        m_depth_map_tbuf.AttachUniform(0);

        m_state.Begin(nullptr);
        draw(m_material);
        m_state.End();
    }
}

void ShadowScene::OnCursorPositionChanged(float dx, float dy) {
    auto [width, height] = App::Instance()->MainWindow().Size();

    m_player_camera.ObserveMouseMovement(dx, dy, width, height);
}

void ShadowScene::OnInput(int32 key_code, int32 scan_code, int32 action, int32 mode) {
    m_player_camera.ObserveKeyEvents(key_code, scan_code, action, mode);

    if (key_code == GLFW_KEY_ESCAPE) {
        App::Instance()->MainWindow().SetShouldClose(true);
    }
}

}    // namespace shm
