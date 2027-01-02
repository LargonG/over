#pragma once

#include <array>
#include <utility>

#include <owlet/3d/camera.h>
#include <owlet/3d/core.h>
#include <owlet/3d/orthogonal_camera.h>
#include <owlet/3d/transform.h>
#include <owlet/controllers/fpv_controller.h>
#include <owlet/engine/scene.h>
#include <owlet/gl/buffer.h>
#include <owlet/gl/context.h>
#include <owlet/gl/frame_buffer.h>
#include <owlet/gl/program.h>
#include <owlet/gl/shader.h>
#include <owlet/gl/state.h>
#include <owlet/gl/texture.h>
#include <owlet/gl/utils/material.h>
#include <owlet/gl/vertex_array.h>
#include <owlet/objects/camera.h>

namespace shm {

using owlet::int32;
using owlet::usize;

namespace gpu = owlet::gl;
namespace d3 = owlet::d3;

struct TextureMaterial {
    gpu::Texture2D diffuse_map;
    gpu::Texture2D normal_map;
    gpu::Texture2D displacement_map;
    gpu::Texture2D roughness_map;
};

struct Vertex {
    glm::vec3 position;
    glm::vec3 tangent;
    glm::vec3 normal;
    glm::vec2 uv;
};

struct Geometry {
    gpu::VertexArray self;
    gpu::Buffer vbuffer;
    d3::Transform transform;

    usize cnt = 0;
};

struct Shader {
    gpu::VertexShader vertex;
    gpu::GeometryShader geometry;
    gpu::FragmentShader fragment;

    gpu::Program program;
    gpu::Material material;

    explicit Shader(gpu::Context* gl) : vertex(gl), geometry(gl), fragment(gl), program(gl), material(program) {}

    Shader(Shader&& other) noexcept
        : vertex(std::move(other.vertex)),
          geometry(std::move(other.geometry)),
          fragment(std::move(other.fragment)),
          program(std::move(other.program)),
          material(other.material) {
        material.Rebind(&program);
        other.material.Rebind(nullptr);
    }

    Shader& operator=(Shader&& other) noexcept {
        if (this == &other) {
            return *this;
        }

        std::swap(vertex, other.vertex);
        std::swap(geometry, other.geometry);
        std::swap(fragment, other.fragment);
        std::swap(program, other.program);
        std::swap(material, other.material);
        material.Rebind(&program);
        other.material.Rebind(nullptr);

        return *this;
    }

    void Apply(std::string_view label, bool use_geometry = false) {
        program    //
            .Attach(vertex)
            .Attach(fragment);
        if (use_geometry) {
            program.Attach(geometry);
        }

        program.RequireLink(label);

        material.Refresh();
    }
};

template <typename TextureType>
struct ShadowMap {
    gpu::FrameBuffer frame;
    TextureType texture;

    Shader shader;
    bool calculated = false;
};

struct DirectionalLight {
    d3::OrthogonalCamera camera;

    ShadowMap<gpu::Texture2D> shadow;
};

struct PointLight {
    std::array<d3::Camera, 6> views;

    ShadowMap<gpu::CubeMap> shadow;
};

struct GBuffer {
    gpu::FrameBuffer frame;

    gpu::Texture2D positions;
    gpu::Texture2D normals;
    gpu::Texture2D albedos;
    gpu::Texture2D visuals;

    gpu::RenderBuffer depth;

    Shader shader;
};

struct SSAO {
    std::vector<glm::vec3> samples;
    gpu::Texture2D noise;

    gpu::FrameBuffer frame;
    gpu::Texture2D texture;

    Shader shader;
};

struct LBuffer {
    gpu::FrameBuffer frame;

    gpu::Texture2D light;
    gpu::Texture2D brightness;

    Shader shader;
};

struct Blur {
    gpu::FrameBuffer frame;
    gpu::FrameBuffer result;

    gpu::Texture2D ping;
    gpu::Texture2D pong;

    Shader shader;
};

struct Accumulator {
    Shader shader;
};

struct Screen {
    gpu::VertexArray rect;
    gpu::Buffer vbuf;
    gpu::Buffer ibuf;
};

struct ShadowScene : owlet::engine::Scene {
  public:
    ShadowScene(gpu::Context* gl);

    void Load() override;
    void Unload() override;

    void Update(float dt) override;

    void OnCursorPositionChanged(float dx, float dy) override;
    void OnInput(int32 key_code, int32 scan_code, int32 action, int32 mode) override;

  protected:
    void BlurTexture(gpu::Texture2D& texture, int32 steps);

    d3::SpaceSettings m_settings;

    TextureMaterial m_brick;

    Geometry m_cube;
    Geometry m_plane;

    gpu::State m_state;

    DirectionalLight m_sun;
    PointLight m_lamp;

    owlet::objects::Camera m_main_camera;

    Screen m_screen;

    GBuffer m_gbuffer;
    SSAO m_ssao;
    LBuffer m_lbuffer;
    Blur m_blur;
    Accumulator m_accumulator;

    bool use_ssao = true;

    float m_time_passed = 0.0f;
    int32 m_fps = 0;
};
}    // namespace shm
