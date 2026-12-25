#include "example_scene.h"

#include "example_app.h"

#include <fmt/base.h>
#include <owlet/debug/log.h>
#include <owlet/gl/targets/index_buffer.h>
#include <owlet/gl/utils/material.h>

#include <filesystem>
#include <fstream>
#include <glm/fwd.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/trigonometric.hpp>
#include <ios>

namespace example {

struct ExampleSceneImplementation {
  public:
    ExampleSceneImplementation(gl::Context* gl)
        : m_settings({
              .global_up = glm::vec3(0.0f, 1.0f, 0.0f),
              .global_right = glm::vec3(1.0f, 0.0f, 0.0f),
          }),
          m_camera(owlet::d3::Camera(16.f / 9.f, glm::vec3(0), glm::vec3(0), glm::radians(45.0f), 0.01f, 100.0f,
                                     m_settings)),
          m_camera_transform(),
          m_controller(10.f, 5.f, 2.f, 0.5f, 0.01f, &m_camera_transform, &m_camera),
          m_movement(glm::zero<glm::vec2>()),
          m_rotation_movement(glm::zero<glm::vec2>()),
          m_vertex_shader(gl),
          m_frag_shader(gl),
          m_prog(gl),
          m_shape(d3::Quad()),
          m_shape_transform(),
          m_shape_vao(gl),
          m_shape_vbo(gl),
          m_shape_ibo(gl),
          m_mat(m_prog) {
        gl->ClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    }

    void Load() {
        std::ifstream vert_file_src, frag_file_src;

        std::string vert_src, frag_src;

        try {
            vert_file_src.open(std::filesystem::path("shaders/glsl/identity_3d_pos.vert"), std::ios_base::in);
            frag_file_src.open(std::filesystem::path("shaders/glsl/identity_uv.frag"), std::ios_base::in);

            std::stringstream in;

            in << vert_file_src.rdbuf();
            vert_src = in.str();
            in.str("");

            in << frag_file_src.rdbuf();
            frag_src = in.str();

        } catch (std::exception& e) {
            debug::Log(fmt::format("File error: {}", e.what()));
            debug::Unreachable("No error requirement");
        }

        m_vertex_shader.Sources({vert_src});
        m_frag_shader.Sources({frag_src});

        m_vertex_shader.Compile();
        debug::Require(m_vertex_shader.IsCompiled(),
                       fmt::format("Vertex shader not compiled: {}", m_vertex_shader.InfoLog()));

        m_frag_shader.Compile();
        debug::Require(m_frag_shader.IsCompiled(),
                       fmt::format("Fragment shader not compiled: {}", m_frag_shader.InfoLog()));

        m_prog.Attach(m_vertex_shader);
        m_prog.Attach(m_frag_shader);
        m_prog.Link();

        m_mat.Refresh();

        m_mat.Track("world.view_projection");
        m_mat.Track("obj.model");

        using d3::bufsize;

        m_shape_vbo.Alloc(bufsize(m_shape.vertices), m_shape.vertices.data(), gl::Buffer::Usage::StaticDraw);
        m_shape_ibo.Alloc(bufsize(m_shape.elements), m_shape.elements.data(), gl::Buffer::Usage::StaticDraw);

        m_shape_vao.Attach(0, m_shape_vbo, 0, sizeof(glm::vec3));
        m_shape_vao.AttachIndex(m_shape_ibo.As<gl::IndexBuffer>());

        m_shape_vao.Format(0, GL_FLOAT, 3, 0);
        m_shape_vao.BindFormat(0, 0);
        m_shape_vao.Enable(0);
    }

    void Unload() {}

    void Update(float dt) {
        m_controller.Move(m_movement, m_rotation_movement, dt);

        m_rotation_movement = glm::zero<glm::vec2>();

        m_mat.UpdateUniform("obj.model", m_shape_transform.Matrix(m_settings));
        m_mat.UpdateUniform("world.view_projection", m_camera.ViewProjectionMatrix());

        m_prog.Use();
        m_shape_vao.Bind();
        m_shape_vao.GL()->DrawElements(GL_TRIANGLES, static_cast<GLsizei>(m_shape_ibo.Size<int32>()), GL_UNSIGNED_INT,
                                       nullptr);
        m_shape_vao.Unbind();
    }

    void OnInput(int32 key_code, int32 scan_code, int32 key_action, int32 key_mode) {
        glm::vec2 movement = glm::vec2(0.0f);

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

        movement += glm::vec2(1.0f, 0.0f) * fn(key_code, key_action, GLFW_KEY_W);
        movement += glm::vec2(-1.0f, 0.0f) * fn(key_code, key_action, GLFW_KEY_S);
        movement += glm::vec2(0.0f, 1.0f) * fn(key_code, key_action, GLFW_KEY_D);
        movement += glm::vec2(0.0f, -1.0f) * fn(key_code, key_action, GLFW_KEY_A);

        m_movement += movement;
    }

    void OnCursorPositionChanged(float delta_x, float delta_y) {
        // actual:
        // delta_x > 0 => right
        //         < 0 => left
        // delta_y > 0 => down
        // delta_y < 0 => up
        auto [width, height] = example::App::Instance()->MainWindow().Size();

        // fmt::println("delta_x, delta_y: {} {}", delta_x, delta_y);

        // yaw axis: up =>
        // < 0 -> rotate right
        // > 0 -> rotate left
        float hx = -delta_x / width;

        // pitch axis: right =>
        // < 0 -> rotate down
        // > 0 -> rotate up
        float hy = -delta_y / height;

        m_rotation_movement += glm::vec2(hx, hy);
    }

  private:
    d3::SpaceSettings m_settings;
    d3::Camera m_camera;
    d3::Transform m_camera_transform;
    controllers::FpvController m_controller;
    glm::vec2 m_movement;
    glm::vec2 m_rotation_movement;

    gl::VertexShader m_vertex_shader;
    gl::FragmentShader m_frag_shader;
    gl::Program m_prog;

    d3::Shape m_shape;
    d3::Transform m_shape_transform;
    gl::VertexArray m_shape_vao;
    gl::Buffer m_shape_vbo;
    gl::Buffer m_shape_ibo;

    gl::Material m_mat;
};

ExampleScene::ExampleScene(gl::Context* gl)
    : engine::Scene(gl), m_impl(std::make_unique<ExampleSceneImplementation>(gl)) {}

// Inherited via Scene
void ExampleScene::Load() {
    m_impl->Load();
}

void ExampleScene::Unload() {
    m_impl->Unload();
}

void ExampleScene::Update(float dt) {
    m_impl->Update(dt);
}

void ExampleScene::OnInput(int32 key_code, int32 scan_code, int32 key_action, int32 key_mode) {
    m_impl->OnInput(key_code, scan_code, key_action, key_mode);
}

void ExampleScene::OnCursorPositionChanged(float delta_x, float delta_y) {
    m_impl->OnCursorPositionChanged(delta_x, delta_y);
}

}    // namespace example
