#include <owlet/gl/allocator.h>
#include <owlet/gl/frame_buffer.h>
#include <owlet/gl/texture.h>
#include <shm/shadow_scene.h>

#include <array>
#include <cstddef>
#include <filesystem>
#include <glm/gtc/quaternion.hpp>
#include <random>
#include <tuple>

#include <owlet/3d/camera.h>
#include <owlet/3d/orthogonal_camera.h>
#include <owlet/3d/shape.h>
#include <owlet/3d/transform.h>
#include <owlet/debug/log.h>
#include <owlet/debug/require.h>
#include <owlet/gl/core.h>
#include <owlet/gl/targets/index_buffer.h>
#include <owlet/gl/utils/material.h>
#include <owlet/types.h>
#include <owlet/utils/files.h>

#include <fmt/core.h>

#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/trigonometric.hpp>

#include <shm/app.h>

namespace shm {

using namespace owlet;

using glm::vec3;

struct PointLightSettings {
    vec3 position = {2, 2, 0};
    float near_plane = 1.0f;
    float far_plane = 10.0f;
};

const PointLightSettings point_light;

const std::array<d3::Camera, 6> point_light_views(PointLightSettings pt) {
    auto pos = pt.position;

    std::array<vec3, 6> dirs = {
        vec3(1, 0, 0),     //
        vec3(-1, 0, 0),    //
        vec3(0, 1, 0),     //
        vec3(0, -1, 0),    //
        vec3(0, 0, 1),     //
        vec3(0, 0, -1)     //
    };

    std::array<vec3, 6> ups = {
        vec3(0, -1, 0),    //
        vec3(0, -1, 0),    //
        vec3(0, 0, 1),     //
        vec3(0, 0, -1),    //
        vec3(0, -1, 0),    //
        vec3(0, -1, 0)     //
    };

    auto angle = glm::radians(90.0f);

    std::array<d3::Camera, 6> res;
    for (int32 i = 0; i < 6; i++) {
        res[i] = d3::Camera(1.0f, pos, pos + dirs[i], ups[i], angle, pt.near_plane, pt.far_plane);
    }
    return res;
}

void LoadShader(Shader& shader, std::filesystem::path directory, std::string_view filename, bool geometry = false) {
    using owlet::utils::ReadFile;

    auto vertex_filename = directory / fmt::format("{}.vert", filename);
    auto fragment_filename = directory / fmt::format("{}.frag", filename);
    auto geometry_filename = directory / fmt::format("{}.geom", filename);

    shader
        .vertex    //
        .Sources({ReadFile(vertex_filename)})
        .RequireCompile(fmt::format("Vertex shader {}", vertex_filename.string()));

    shader
        .fragment    //
        .Sources({ReadFile(fragment_filename)})
        .RequireCompile(fmt::format("Fragment shader {}", fragment_filename.string()));

    if (geometry) {
        shader
            .geometry    //
            .Sources({ReadFile(geometry_filename)})
            .RequireCompile(fmt::format("Geometry shader: {}", geometry_filename.string()));
    }

    shader.Apply(fmt::format("Shader program {}", filename), geometry);
}

void RandomVector(std::vector<glm::vec3>& values,    //
                  std::mt19937& gen,                 //
                  std::uniform_real_distribution<float>& dst,
                  float mul    //
) {
    for (usize i = 0; i < values.size(); i++) {
        values[i] = glm::normalize(                        //
                        glm::vec3(dst(gen) * 2.0 - 1.0,    //
                                  dst(gen) * 2.0 - 1.0,    //`
                                  dst(gen) * mul           //
                                  )) *
                    dst(gen);
    }
}

ShadowScene::ShadowScene(owlet::gl::Context* gl)
    : owlet::engine::Scene(gl),
      m_settings(owlet::d3::SpaceSettings{
          .global_up = glm::vec3(0.0f, 1.0f, 0.0f),
          .global_right = glm::vec3(1.0f, 0.0f, 0.0f),
      }),
      m_brick({
          .diffuse_map = gpu::Texture2D(gl),
          .normal_map = gpu::Texture2D(gl),
          .displacement_map = gpu::Texture2D(gl),
          .roughness_map = gpu::Texture2D(gl),
      }),
      // sunlight
      m_cube({
          .self = gpu::VertexArray(gl),
          .vbuffer = gpu::Buffer(gl),
          .transform = d3::Transform(),
          .cnt = 0,
      }),
      m_plane({
          .self = gpu::VertexArray(gl),
          .vbuffer = gpu::Buffer(gl),
          .transform = d3::Transform(),
          .cnt = 0,
      }),
      m_state(gl),
      m_sun({
          .camera = d3::OrthogonalCamera(
              d3::OrthogonalCamera::Settings{
                  .position = glm::vec3(-10.0f, 10.0f, -10.0f),
                  .target = glm::vec3(0, 0, 0),
                  .box_1 = {-10.0f, -7.f},
                  .box_2 = {10.0f, 4.0f},
                  .clip = {1.0f, 50.0f},
              },
              m_settings),
          .shadow =
              {
                  .frame = gpu::FrameBuffer(gl),
                  .texture = gpu::Texture2D(gl),
                  .shader = Shader(gl),    // move ctor
              },
      }),
      m_lamp({
          .views = point_light_views(point_light),
          .shadow =
              {
                  .frame = gpu::FrameBuffer(gl),
                  .texture = gpu::CubeMap(gl),
                  .shader = Shader(gl),
              },
      }),
      m_main_camera(m_settings,
                    objects::Camera::Settings{
                        .forward_speed = 10.0f,
                        .backward_speed = 2.0f,
                        .side_speed = 5.0f,
                        .sensitivity = 1.0f,
                        .vertical_border = 0.001f,
                    }),
      m_screen({
          .rect = gpu::VertexArray(gl),
          .vbuf = gpu::Buffer(gl),
          .ibuf = gpu::Buffer(gl),
      }),
      m_gbuffer({
          .frame = gpu::FrameBuffer(gl),
          .positions = gpu::Texture2D(gl),
          .normals = gpu::Texture2D(gl),
          .albedos = gpu::Texture2D(gl),
          .visuals = gpu::Texture2D(gl),
          .depth = gpu::RenderBuffer(gl),
          .shader = Shader(gl),
      }),
      m_ssao({
          .samples = std::vector<glm::vec3>(),
          .noise = gpu::Texture2D(gl),
          .frame = gpu::FrameBuffer(gl),
          .texture = gpu::Texture2D(gl),
          .shader = Shader(gl),
      }),
      m_lbuffer({
          .frame = gpu::FrameBuffer(gl),
          .light = gpu::Texture2D(gl),
          .brightness = gpu::Texture2D(gl),
          .shader = Shader(gl),
      }),
      m_blur({
          .frame = gpu::FrameBuffer(gl),
          .result = gpu::FrameBuffer(gl),
          .ping = gpu::Texture2D(gl),
          .pong = gpu::Texture2D(gl),
          .shader = Shader(gl),
      }),
      m_accumulator({
          .shader = Shader(gl),
      }) {
    glfwSetInputMode(App::Instance()->MainWindow().Raw(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    gl->ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
}

void ShadowScene::Load() {
    // Brick texture material initialization
    {
        using owlet::utils::ReadImage;
        using std::filesystem::current_path;
        auto diffuse_map_texture = ReadImage(current_path() / "resources" / "diffuse_map_3.jpg");
        auto normal_map_texture = ReadImage(current_path() / "resources" / "normal_map_3.jpg");
        auto displacement_map_texture = ReadImage(current_path() / "resources" / "displacement_map_3.jpg");
        auto roughness_map_texture = ReadImage(current_path() / "resources" / "roughness_map_3.jpg");

        m_brick
            .diffuse_map    //
            .Alloc(GL_RGB32F, {diffuse_map_texture.width, diffuse_map_texture.height}, 5)
            .Filter(gpu::TextureMinFilter::Linear2, gpu::TextureMagFilter::Linear)
            .Wrap(gpu::TextureWrap::ToBorder, gpu::TextureWrap::ToBorder)
            .Write(0,                                                          //
                   {0, 0},                                                     //
                   {diffuse_map_texture.width, diffuse_map_texture.height},    //
                   GL_RGB,                                                     //
                   GL_UNSIGNED_BYTE,                                           //
                   diffuse_map_texture.data.data()                             //
                   )
            .Bake();

        m_brick
            .normal_map    //
            .Alloc(GL_RGB32F, {normal_map_texture.width, normal_map_texture.height}, 5)
            .Filter(gpu::TextureMinFilter::Linear2, gpu::TextureMagFilter::Linear)
            .Wrap(gpu::TextureWrap::ToBorder, gpu::TextureWrap::ToBorder)
            .Write(0,                                                        //
                   {0, 0},                                                   //
                   {normal_map_texture.width, normal_map_texture.height},    //
                   GL_RGB,                                                   //
                   GL_UNSIGNED_BYTE,                                         //
                   normal_map_texture.data.data()                            //
                   )
            .Bake();

        m_brick
            .displacement_map    //
            .Alloc(GL_RGB32F, {displacement_map_texture.width, displacement_map_texture.height}, 3)
            .Filter(gpu::TextureMinFilter::Linear2, gpu::TextureMagFilter::Linear)
            .Wrap(gpu::TextureWrap::ToEdge, gpu::TextureWrap::ToEdge)
            .Write(0,                                                                    //
                   {0, 0},                                                               //
                   {displacement_map_texture.width, displacement_map_texture.height},    //
                   GL_RED,                                                               //
                   GL_UNSIGNED_BYTE,                                                     //
                   displacement_map_texture.data.data()                                  //
                   )
            .Bake();

        m_brick
            .roughness_map    //
            .Alloc(GL_RGB32F, {roughness_map_texture.width, roughness_map_texture.height})
            .Filter(gpu::TextureMinFilter::Linear2, gpu::TextureMagFilter::Linear)
            .Wrap(gpu::TextureWrap::ToEdge, gpu::TextureWrap::ToEdge)
            .Write(0,                                                              //
                   {0, 0},                                                         //
                   {roughness_map_texture.width, roughness_map_texture.height},    //
                   GL_RED,                                                         //
                   GL_UNSIGNED_BYTE,                                               //
                   roughness_map_texture.data.data()                               //
            );
    }

    // Cube geometry initialization
    {
        auto positions = d3::Flatten(d3::Cube());
        auto normals = d3::GenerateNormals(positions);

        std::vector<Vertex> vertices(positions.size());
        for (usize i = 0; i < vertices.size(); i++) {
            vertices[i] = {
                .position = positions[i],
                .tangent = glm::vec3(0.0f),
                .normal = normals[i],
                .uv = glm::vec2(0.0),
            };
        }

        m_cube.vbuffer.Alloc<Vertex>(vertices.size(), vertices.data(), gpu::Buffer::Usage::StaticDraw);

        m_cube
            .self    //
            .Attach(0, m_cube.vbuffer, 0, sizeof(Vertex))
            .Format(0, GL_FLOAT, 3, offsetof(Vertex, position))
            .Format(2, GL_FLOAT, 3, offsetof(Vertex, normal))
            .BindFormat(0, 0)
            .BindFormat(0, 2)
            .Enable(0)
            .Enable(2);

        m_cube.cnt = vertices.size();
    }

    // Plane geometry initialization
    {
        auto positions = d3::Flatten(d3::Plane());
        auto normals = d3::GenerateNormals(positions);
        std::vector<glm::vec2> uv = {
            {0, 0},    //
            {1, 0},    //
            {1, 1},    //
            {1, 1},    //
            {0, 1},    //
            {0, 0}     //
        };

        auto [tangents, _bitangents] = d3::GenerateTangents(positions, uv);

        std::vector<Vertex> vertices(positions.size());

        for (usize i = 0; i < vertices.size(); i++) {
            vertices[i] = {
                .position = positions[i],
                .tangent = tangents[i],
                .normal = normals[i],
                .uv = uv[i],
            };
        }

        m_plane.vbuffer.Alloc<Vertex>(vertices.size(), vertices.data(), gpu::Buffer::Usage::StaticDraw);

        m_plane
            .self    //
            .Attach(0, m_plane.vbuffer, 0, sizeof(Vertex))
            .Format(0, GL_FLOAT, 3, offsetof(Vertex, position))
            .Format(1, GL_FLOAT, 2, offsetof(Vertex, uv))
            .Format(2, GL_FLOAT, 3, offsetof(Vertex, normal))
            .Format(3, GL_FLOAT, 3, offsetof(Vertex, tangent))
            .BindFormat(0, 0)
            .BindFormat(0, 1)
            .BindFormat(0, 2)
            .BindFormat(0, 3)
            .Enable(0)
            .Enable(1)
            .Enable(2)
            .Enable(3);

        m_plane.transform.position -= glm::vec3(0, 2, 0);
        m_plane.transform.scale *= 5.0;

        m_plane.cnt = vertices.size();
    }

    m_state.Enable({GL_DEPTH_TEST, GL_CULL_FACE});

    // Sun light initialization
    {
        const std::tuple<int32, int32> depth_map_size = std::make_tuple(1024, 1024);

        m_sun.shadow
            .texture    // light shadow texture buffer
            .Alloc(GL_DEPTH_COMPONENT32F, depth_map_size)
            .Filter(gpu::TextureMinFilter::Near, gpu::TextureMagFilter::Near)
            .Wrap(gpu::TextureWrap::ToBorder, gpu::TextureWrap::ToBorder)
            .Border(1.0f, 1.0f, 1.0f, 1.0f);

        m_sun.shadow
            .frame    // light shadow frame buffer
            .Attach(GL_DEPTH_ATTACHMENT, 0, m_sun.shadow.texture)
            .DrawBuffer(GL_NONE)
            .ReadBuffer(GL_NONE);

        debug::Require(m_sun.shadow.frame.IsValid(GL_FRAMEBUFFER), "Shadow framebuffer is not valid");

        LoadShader(m_sun.shadow.shader,    //
                   std::filesystem::current_path() / "glsl" / "shadowing", "sun");

        m_sun.shadow.shader
            .material    //
            .Track("u_mvp.model")
            .Track("u_mvp.view")
            .Track("u_mvp.projection");
    }

    // Lamp light intialization
    {
        auto& self = m_lamp;

        self.shadow.texture.Alloc(GL_DEPTH_COMPONENT32F, 1000)
            .Wrap(gpu::TextureWrap::ToBorder, gpu::TextureWrap::ToBorder, gpu::TextureWrap::ToBorder)
            .Filter(gpu::TextureMinFilter::Near2, gpu::TextureMagFilter::Near)
            .Border(0.0f, 0.0f, 0.0f, 1.0f);

        self.shadow
            .frame    //
            .Attach(GL_DEPTH_ATTACHMENT, 0, self.shadow.texture)
            .DrawBuffer(GL_NONE)
            .ReadBuffer(GL_NONE);

        debug::Require(self.shadow.frame.IsValid(GL_FRAMEBUFFER), "Point light with cubemap bounded");

        LoadShader(self.shadow.shader,                                        //
                   std::filesystem::current_path() / "glsl" / "shadowing",    //
                   "lamp", true);

        self.shadow.shader
            .material    //
            .Track("u_light_position")
            .Track("u_far_plane");
    }

    // Screen rect initialization
    {
        auto& self = m_screen;

        auto rect = d3::Quad();

        std::vector<glm::vec2> uvs = {
            {0, 0},    //
            {1, 0},    //
            {1, 1},    //
            {0, 1},    //
        };

        std::vector<Vertex> vertices(rect.vertices.size());

        for (usize i = 0; i < vertices.size(); i++) {
            vertices[i] = {
                .position = rect.vertices[i],
                .tangent = glm::vec3(0.0),
                .normal = glm::vec3(0.0),
                .uv = uvs[i],
            };
        }

        self.vbuf.Alloc<Vertex>(vertices.size(), vertices.data(), gpu::Buffer::Usage::StaticDraw);

        self.ibuf                                  //
            .Alloc<int32>(rect.elements.size(),    //
                          rect.elements.data(),    //
                          gpu::Buffer::Usage::StaticDraw);

        self.rect    //
            .Format(0, GL_FLOAT, 3, offsetof(Vertex, position))
            .Format(1, GL_FLOAT, 2, offsetof(Vertex, uv))
            .Attach(0, self.vbuf, 0, sizeof(Vertex))
            .BindFormat(0, 0)
            .BindFormat(0, 1)
            .Enable(0)
            .Enable(1)
            .AttachIndex(self.ibuf.As<gpu::IndexBuffer>());
    }

    auto window_size = std::make_tuple<usize, usize>(usize(1920 * 1.5), usize(1080 * 1.5));
    // GBuffer initialization
    {
        auto& self = m_gbuffer;

        self.frame.Attach(GL_COLOR_ATTACHMENT0, 0, self.positions)
            .Attach(GL_COLOR_ATTACHMENT1, 0, self.normals)
            .Attach(GL_COLOR_ATTACHMENT2, 0, self.albedos)
            .Attach(gpu::FrameBuffer::ColorAttachment(3), self.visuals)
            .Attach(GL_DEPTH_ATTACHMENT, self.depth)
            .DrawBuffers({
                gpu::FrameBuffer::ColorAttachment(0),
                gpu::FrameBuffer::ColorAttachment(1),
                gpu::FrameBuffer::ColorAttachment(2),
                gpu::FrameBuffer::ColorAttachment(3),
            });

        self.positions.Alloc(GL_RGB32F, window_size)
            .Filter(gpu::TextureMinFilter::Near, gpu::TextureMagFilter::Near)
            .Wrap(gpu::TextureWrap::ToEdge, gpu::TextureWrap::ToEdge);

        self.normals.Alloc(GL_RGB32F, window_size)
            .Filter(gpu::TextureMinFilter::Near, gpu::TextureMagFilter::Near)
            .Wrap(gpu::TextureWrap::ToEdge, gpu::TextureWrap::ToEdge);

        self.albedos.Alloc(GL_RGBA16F, window_size)
            .Filter(gpu::TextureMinFilter::Near, gpu::TextureMagFilter::Near)
            .Wrap(gpu::TextureWrap::ToEdge, gpu::TextureWrap::ToEdge);

        self.visuals.Alloc(GL_RGB16F, window_size)
            .Filter(gpu::TextureMinFilter::Near, gpu::TextureMagFilter::Near)
            .Wrap(gpu::TextureWrap::ToEdge, gpu::TextureWrap::ToEdge);

        self.depth.Alloc(GL_DEPTH_COMPONENT24, window_size);

        debug::Require(self.frame.IsValid(GL_FRAMEBUFFER), "GBuffer frame should be valid");

        LoadShader(self.shader,                                             //
                   std::filesystem::current_path() / "glsl" / "shading",    //
                   "geometry");
    }

    // SSAO kernel initialization
    {
        auto& self = m_ssao;

        auto width = 4;
        auto height = 4;
        std::tuple<usize, usize> size = {width, height};

        std::random_device key;
        std::mt19937 generator(key());
        std::uniform_real_distribution<float> random;

        std::vector<glm::vec3> noise(width * height, {0, 0, 0});
        RandomVector(noise, generator, random, 0.0f);

        self.noise    //
            .Alloc(GL_RGB32F, size)
            .Filter(gpu::TextureMinFilter::Linear, gpu::TextureMagFilter::Linear)
            .Wrap(gpu::TextureWrap::Repeat, gpu::TextureWrap::Repeat)
            .Write(0, {0, 0}, size, GL_RGB, GL_FLOAT, noise.data());

        self.frame    //
            .Attach(GL_COLOR_ATTACHMENT0, 0, self.texture)
            .DrawBuffer(GL_COLOR_ATTACHMENT0);

        self.texture    //
            .Alloc(GL_R16F, window_size)
            .Filter(gpu::TextureMinFilter::Linear, gpu::TextureMagFilter::Linear)
            .Wrap(gpu::TextureWrap::ToEdge, gpu::TextureWrap::ToEdge);

        LoadShader(self.shader, std::filesystem::current_path() / "glsl" / "shading", "ssao");

        const usize samples_size = 8;
        self.samples = std::vector<glm::vec3>(samples_size, {0, 0, 0});
        RandomVector(self.samples, generator, random, 1.0f);
    }

    // LBuffer initialization
    {
        auto& self = m_lbuffer;

        self.frame.Attach(GL_COLOR_ATTACHMENT0, 0, self.light)
            .Attach(GL_COLOR_ATTACHMENT1, 0, self.brightness)
            .DrawBuffers({GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1});

        self.light.Alloc(GL_RGB32F, window_size, 3)
            .Filter(gpu::TextureMinFilter::Linear2, gpu::TextureMagFilter::Linear)
            .Wrap(gpu::TextureWrap::ToEdge, gpu::TextureWrap::ToEdge);
        self.brightness.Alloc(GL_RGB16F, window_size)
            .Filter(gpu::TextureMinFilter::Near, gpu::TextureMagFilter::Near)
            .Wrap(gpu::TextureWrap::ToEdge, gpu::TextureWrap::ToEdge);

        LoadShader(self.shader,                                             //
                   std::filesystem::current_path() / "glsl" / "shading",    //
                   "lighting");
    }

    // Blur initialization
    {
        auto& self = m_blur;
        auto& frame = self.frame;

        frame    //
            .Attach(GL_COLOR_ATTACHMENT0, 0, self.ping)
            .Attach(GL_COLOR_ATTACHMENT1, 0, self.pong)
            .DrawBuffer(GL_COLOR_ATTACHMENT0);

        auto [width, height] = window_size;
        const float coefficient = 0.5f;
        width = usize(width * coefficient);
        height = usize(height * coefficient);

        self.ping    //
            .Alloc(GL_RGB32F, {width, height})
            .Filter(gpu::TextureMinFilter::Linear, gpu::TextureMagFilter::Linear)
            .Wrap(gpu::TextureWrap::ToEdge, gpu::TextureWrap::ToEdge);

        self.pong    //
            .Alloc(GL_RGB32F, {width, height})
            .Filter(gpu::TextureMinFilter::Linear, gpu::TextureMagFilter::Linear)
            .Wrap(gpu::TextureWrap::ToEdge, gpu::TextureWrap::ToEdge);

        LoadShader(self.shader,                                          //
                   std::filesystem::current_path() / "glsl" / "blur",    //
                   "gauss");

        self.result.DrawBuffer(GL_COLOR_ATTACHMENT0);
    }

    // Accumulator initialization
    {
        auto& self = m_accumulator;

        LoadShader(self.shader,                                             //
                   std::filesystem::current_path() / "glsl" / "shading",    //
                   "accumulator");
    }
}

void ShadowScene::Unload() {}

void ShadowScene::Update(float dt) {
    auto [window_width, window_height] = App::Instance()->MainWindow().Size();

    m_main_camera.Commit(dt);

    auto draw = [&](gpu::Material& mat) {
        mat    //
            .UpdateUniform("u_mvp.model", m_cube.transform.Matrix(m_settings))
            .UpdateUniform("u_material.is_active", 0)
            .UpdateUniform("u_material.roughness", 0.2f)
            .UpdateUniform("u_material.metalness", 1.0f);
        m_cube.self.Bind();
        m_cube.self.GL()->DrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(m_cube.cnt));
        m_cube.self.Unbind();

        mat    //
            .UpdateUniform("u_mvp.model", m_plane.transform.Matrix(m_settings))
            .UpdateUniform("u_material.is_active", 1)
            .UpdateUniform("u_material.metalness", 0.3f);
        m_cube.self.Bind();
        m_plane.self.Bind();
        m_plane.self.GL()->DrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(m_plane.cnt));
        m_plane.self.Unbind();
    };

    // point light depth map
    if (not m_lamp.shadow.calculated) {
        auto& self = m_lamp;
        auto& program = self.shadow.shader.program;
        auto& material = self.shadow.shader.material;

        program.Use();
        auto size = static_cast<GLsizei>(self.shadow.texture.Size());
        program.GL()->Viewport(0, 0, size, size);

        self.shadow.frame.Bind(nullptr, GL_FRAMEBUFFER);
        program.GL()->Clear(GL_DEPTH_BUFFER_BIT);

        for (usize i = 0; i < self.views.size(); i++) {
            // UniformLocation in material cannot locate arrays yet
            // Actually can, but whole array in one location
            auto location = program.UniformLocation(fmt::format("u_shadow_matrices[{}]", i));
            program.UpdateUniform(location, false, self.views[i].ViewProjectionMatrix());
        }

        material    //
            .UpdateUniform("u_light_position", point_light.position)
            .UpdateUniform("u_far_plane", point_light.far_plane);

        m_state.Begin(nullptr);
        m_state.GL()->CullFace(GL_FRONT);
        draw(material);
        m_state.GL()->CullFace(GL_BACK);
        m_state.End();

        self.shadow.frame.Unbind();
        self.shadow.calculated = true;
    }

    // directional light depth map
    if (not m_sun.shadow.calculated) {
        auto& self = m_sun;
        auto& prog = self.shadow.shader.program;
        auto& mat = self.shadow.shader.material;

        prog.Use();
        auto [width, height] = self.shadow.texture.Size();
        prog.GL()->Viewport(0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height));

        self.shadow.frame.Bind(nullptr, GL_FRAMEBUFFER);
        prog.GL()->Clear(GL_DEPTH_BUFFER_BIT);

        mat    //
            .UpdateUniform("u_mvp.view", self.camera.ViewMatrix())
            .UpdateUniform("u_mvp.projection", self.camera.ProjectionMatrix());

        m_state.Begin(nullptr);
        m_state.GL()->CullFace(GL_FRONT);
        draw(mat);
        m_state.GL()->CullFace(GL_BACK);
        m_state.End();

        self.shadow.frame.Unbind();
        self.shadow.calculated = true;
    }

    // Deffered shading geometry pass
    {
        auto& self = m_gbuffer;
        auto& frame = self.frame;
        auto& program = self.shader.program;
        auto& material = self.shader.material;
        auto* gl = program.GL();
        auto [width, height] = self.positions.SizeT<GLsizei>();

        program.Use();
        gl->Viewport(0, 0, width, height);
        frame.Bind(nullptr, GL_FRAMEBUFFER);
        gl->Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        material    //
            .UpdateUniform("u_mvp.view", m_main_camera.GetCamera().ViewMatrix())
            .UpdateUniform("u_mvp.projection", m_main_camera.GetCamera().ProjectionMatrix())
            .UpdateSampler("u_material.diffuse_map", 0)
            .UpdateSampler("u_material.normal_map", 1)
            .UpdateSampler("u_material.displacement_map", 2)
            .UpdateSampler("u_material.roughness_map", 3)
            .UpdateUniform("u_material.max_height", 0.03f)
            .UpdateUniform("u_camera.position", m_main_camera.GetTransform().position);

        m_brick.diffuse_map.AttachUniform(0);
        m_brick.normal_map.AttachUniform(1);
        m_brick.displacement_map.AttachUniform(2);
        m_brick.roughness_map.AttachUniform(3);

        m_state.Begin(nullptr);
        draw(material);
        m_state.End();

        frame.Unbind();
    }

    // SSAO
    {
        auto& self = m_ssao;
        auto& frame = self.frame;
        auto& program = self.shader.program;
        auto& material = self.shader.material;
        auto [width, height] = self.texture.SizeT<GLsizei>();
        auto* gl = program.GL();

        program.Use();
        frame.Bind(nullptr, GL_FRAMEBUFFER);
        gl->Viewport(0, 0, width, height);
        gl->ClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        gl->Clear(GL_COLOR_BUFFER_BIT);
        gl->ClearColor(0.0f, 0.0f, 0.0f, 1.0f);

        material    //
            .UpdateUniform("u_mvp.view", m_main_camera.GetCamera().ViewMatrix())
            .UpdateUniform("u_mvp.projection", m_main_camera.GetCamera().ProjectionMatrix())

            .UpdateUniform("u_camera.position", m_main_camera.GetTransform().position)

            .UpdateSampler("u_gbuffer.position", 0)
            .UpdateSampler("u_gbuffer.normal", 1)

            .UpdateSampler("u_ssao.noise", 2)
            .UpdateUniform("u_ssao.samples[0]", static_cast<int32>(self.samples.size()), self.samples.data())
            .UpdateUniform("u_ssao.radius", 0.1f)
            .UpdateUniform("u_ssao.bias", 0.025f);

        m_gbuffer.positions.AttachUniform(0);
        m_gbuffer.normals.AttachUniform(1);
        self.noise.AttachUniform(2);

        if (use_ssao) {
            m_screen.rect.Bind();
            gl->DrawElements(GL_TRIANGLES,                             //
                             m_screen.ibuf.SizeT<int32, GLsizei>(),    //
                             GL_UNSIGNED_INT, nullptr);
            m_screen.rect.Unbind();
        }
        frame.Unbind();
    }

    // Blur SSAO
    BlurTexture(m_ssao.texture, 4);

    // Deffered shading lighting pass
    {
        auto& self = m_lbuffer;
        auto& frame = self.frame;
        auto& program = self.shader.program;
        auto& material = self.shader.material;
        auto* gl = program.GL();
        auto [width, height] = self.light.SizeT<GLsizei>();

        program.Use();
        gl->Viewport(0, 0, width, height);
        frame.Bind(nullptr, GL_FRAMEBUFFER);
        gl->Clear(GL_COLOR_BUFFER_BIT);

        material    //
            .UpdateSampler("u_gbuffer.position", 0)
            .UpdateSampler("u_gbuffer.normal", 1)
            .UpdateSampler("u_gbuffer.albedo", 2)
            .UpdateSampler("u_gbuffer.visual", 3)
            .UpdateSampler("u_gbuffer.ssao", 4)

            .UpdateSampler("u_sun.depth_map", 5)
            .UpdateUniform("u_sun.light", glm::vec3(1.1, 1.01, 1.0) * 150.0f)
            .UpdateUniform("u_sun.direction", m_sun.camera.position - m_sun.camera.target)
            .UpdateUniform("u_sun.space", m_sun.camera.ViewProjectionMatrix())
            .UpdateUniform("u_sun.far_plane", m_sun.camera.clip.y)

            .UpdateSamplerCube("u_lamp.depth_map", 6)
            .UpdateUniform("u_lamp.light", glm::vec3(0.0, 0.2, 1.0) * 50.0f)
            .UpdateUniform("u_lamp.position", point_light.position)
            .UpdateUniform("u_lamp.far_plane", point_light.far_plane)

            .UpdateUniform("u_camera.position", m_main_camera.GetTransform().position)

            .UpdateUniform("u_brightness_border", 100.0f);

        m_gbuffer.positions.AttachUniform(0);
        m_gbuffer.normals.AttachUniform(1);
        m_gbuffer.albedos.AttachUniform(2);
        m_gbuffer.visuals.AttachUniform(3);
        m_ssao.texture.AttachUniform(4);

        m_sun.shadow.texture.AttachUniform(5);
        m_lamp.shadow.texture.AttachUniform(6);

        m_screen.rect.Bind();
        gl->DrawElements(GL_TRIANGLES,                             //
                         m_screen.ibuf.SizeT<int32, GLsizei>(),    //
                         GL_UNSIGNED_INT,                          //
                         nullptr);
        m_screen.rect.Unbind();

        frame.Unbind();

        m_lbuffer.light.Bake();
    }

    BlurTexture(m_lbuffer.brightness, 10);

    // Post-process accumulator
    {
        auto& self = m_accumulator.shader;
        auto& prog = self.program;

        prog.Use();
        prog.GL()->Viewport(0, 0, window_width, window_height);
        prog.GL()->Clear(GL_COLOR_BUFFER_BIT);

        self.material    //
            .UpdateSampler("u_channels.color", 0)
            .UpdateSampler("u_channels.brightness", 1);

        m_lbuffer.light.AttachUniform(0);
        m_lbuffer.brightness.AttachUniform(1);

        // draw rect
        m_screen.rect.Bind();
        prog.GL()->DrawElements(GL_TRIANGLES,                                         //
                                static_cast<GLsizei>(m_screen.ibuf.Size<int32>()),    //
                                GL_UNSIGNED_INT,                                      //
                                nullptr);
        m_screen.rect.Unbind();
    }

    m_time_passed += dt;
    m_fps++;
    bool out = false;
    while (m_time_passed >= 1.0f) {
        m_time_passed -= 1.0f;
        out = true;
    }
    if (out) {
        fmt::println("fps: {}", m_fps);
        m_fps = 0;
    }
}

void ShadowScene::OnCursorPositionChanged(float dx, float dy) {
    auto [width, height] = App::Instance()->MainWindow().Size();

    m_main_camera.ObserveMouseMovement(dx, dy, width, height);
}

void ShadowScene::OnInput(int32 key_code, int32 scan_code, int32 action, int32 mode) {
    m_main_camera.ObserveKeyEvents(key_code, scan_code, action, mode);

    if (key_code == GLFW_KEY_ESCAPE) {
        App::Instance()->MainWindow().SetShouldClose(true);
    }

    if (key_code == GLFW_KEY_LEFT_SHIFT && action == GLFW_PRESS) {
        use_ssao = !use_ssao;
    }
}

void ShadowScene::BlurTexture(gpu::Texture2D& texture, int32 steps) {
    gpu::Texture2D* ping_pong[] = {&m_blur.ping, &m_blur.pong};

    auto& self = m_blur;
    auto& frame = self.frame;
    auto& result = self.result;
    auto& program = self.shader.program;
    auto& material = self.shader.material;
    auto* gl = program.GL();

    program.Use();
    frame.Bind(nullptr, GL_FRAMEBUFFER);

    auto [width, height] = self.ping.SizeT<int32>();
    gl->Viewport(0, 0, width, height);

    material.UpdateSampler("u_texture", 0);

    for (int32 i = 0; i < steps; i++) {
        int32 from = i % 2;
        int32 to = (i + 1) % 2;
        float x = i % 2 == 0;

        material.UpdateUniform("u_offset", {x, 1.0f - x});

        if (i == 0) {
            texture.AttachUniform(0);
        } else {
            ping_pong[from]->AttachUniform(0);
        }

        frame.DrawBuffer(GL_COLOR_ATTACHMENT0 + to);
        gl->Clear(GL_COLOR_BUFFER_BIT);

        m_screen.rect.Bind();
        gl->DrawElements(GL_TRIANGLES,                           //
                         m_screen.ibuf.SizeT<int32, int32>(),    //
                         GL_UNSIGNED_INT,                        //
                         nullptr);
        m_screen.rect.Unbind();
    }
    frame.Unbind();

    // (i + 1) % 2 == steps % 2, i = steps - 1
    frame.ReadBuffer(GL_COLOR_ATTACHMENT0 + steps % 2);

    auto [result_width, result_height] = texture.SizeT<int32>();

    result.Attach(GL_COLOR_ATTACHMENT0, 0, texture).DrawBuffer(GL_COLOR_ATTACHMENT0);

    gpu::FrameBuffer::Blit(frame, result,                          //
                           {0, 0, width, height},                  //
                           {0, 0, result_width, result_height},    //
                           GL_COLOR_BUFFER_BIT, gpu::FrameBuffer::BlitFilter::Linear);
}

}    // namespace shm
