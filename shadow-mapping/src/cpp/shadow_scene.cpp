#include <owlet/3d/camera.h>
#include <owlet/3d/transform.h>
#include <owlet/gl/frame_buffer.h>
#include <owlet/gl/program.h>
#include <owlet/gl/shader.h>
#include <owlet/gl/targets/index_buffer.h>
#include <owlet/gl/vertex_array.h>
#include <owlet/types.h>
#include <shm/shadow_scene.h>

#include <array>
#include <filesystem>
#include <glm/trigonometric.hpp>
#include <tuple>

#include <owlet/3d/orthogonal_camera.h>
#include <owlet/3d/shape.h>
#include <owlet/debug/log.h>
#include <owlet/debug/require.h>
#include <owlet/gl/allocator.h>
#include <owlet/gl/buffer.h>
#include <owlet/gl/context.h>
#include <owlet/gl/texture.h>
#include <owlet/gl/utils/material.h>
#include <owlet/utils/files.h>

#include <fmt/core.h>

#include <glm/ext/matrix_transform.hpp>
#include <glm/ext/vector_float3.hpp>

#include <shm/app.h>

namespace shm {

using namespace owlet;

using glm::vec3;
struct PointLight_ {
    vec3 position = {2, 2, 0};
    float near_plane = 1.0f;
    float far_plane = 10.0f;
};

const PointLight_ point_light;

const std::array<d3::Camera, 6> point_light_views(PointLight_ pt) {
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

    std::array<d3::Camera, 6> res;
    for (int32 i = 0; i < 6; i++) {
        res[i] = d3::Camera(1.0f, pos, pos + dirs[i], ups[i], glm::radians(90.0f), pt.near_plane, pt.far_plane);
    }
    return res;
}

ShadowScene::ShadowScene(owlet::gl::Context* gl)
    : owlet::engine::Scene(gl),
      m_settings(owlet::d3::SpaceSettings{
          .global_up = glm::vec3(0.0f, 1.0f, 0.0f),
          .global_right = glm::vec3(1.0f, 0.0f, 0.0f),
      }),
      // sunlight
      m_cube({
          .self = gpu::VertexArray(gl),
          .vbuffer = gpu::Buffer(gl),
          .transform = d3::Transform(),
          .normal_map = gpu::Texture2D(gl),
          .displacement_map = gpu::Texture2D(gl),
          .cnt = 0,
      }),
      m_plane({
          .self = gpu::VertexArray(gl),
          .vbuffer = gpu::Buffer(gl),
          .transform = d3::Transform(),
          .normal_map = gpu::Texture2D(gl),
          .displacement_map = gpu::Texture2D(gl),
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
          .depth_frame = gpu::FrameBuffer(gl),
          .depth_texture = gpu::Texture2D(gl),
          .shader = Shader(gl),    // move ctor
          .calculated = false,
      }),
      m_point_light({
          // non-comfort:
          // - create 6 different positions that are actually one
          // - 6 different projection matrices instead of 1
          // - parameters' copying
          .views = point_light_views(point_light),
          .depth_frame = gpu::FrameBuffer(gl),
          .depth_map = gpu::CubeMap(gl),

          .shader = Shader(gl),
          .calculated = false,
      }),
      m_player({
          .camera = owlet::objects::Camera(m_settings,
                                           owlet::objects::Camera::Settings{
                                               .forward_speed = 10.0f,
                                               .backward_speed = 2.0f,
                                               .side_speed = 5.0f,
                                               .sensitivity = 1.0f,
                                               .vertical_border = 0.001f,
                                           }),
          .shader = Shader(gl),
      }),
      m_screen({
          .frame = gpu::FrameBuffer(gl),
          .light_buffer = gpu::Texture2D(gl),
          .brightness_buffer = gpu::Texture2D(gl),
          .depth_buffer = gpu::RenderBuffer(gl),

          .rect = gpu::VertexArray(gl),
          .vbuf = gpu::Buffer(gl),
          .ibuf = gpu::Buffer(gl),
      }),
      m_accumulator_shader(gl),
      m_blur({
          .frame = gpu::FrameBuffer(gl),
          .ping = gpu::Texture2D(gl),
          .pong = gpu::Texture2D(gl),
          .shader = Shader(gl),
      }) {
    glfwSetInputMode(App::Instance()->MainWindow().Raw(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    gl->ClearColor(0.0f, 0.0f, 0.0f, 1.0f);
}

void ShadowScene::Load() {
    // cube
    {
        auto vertices = d3::Flatten(d3::Cube());
        auto normals = d3::GenerateNormals(vertices);

        using d3::bufsize;

        m_cube
            .vbuffer                                        //
            .Alloc(bufsize(vertices) + bufsize(normals),    //
                   nullptr, gl::Buffer::Usage::StaticDraw)
            .Write(0, bufsize(vertices), vertices.data())
            .Write(bufsize(vertices), bufsize(normals), normals.data());

        m_cube
            .self    //
            .Attach(0, m_cube.vbuffer, 0, sizeof(glm::vec3))
            .Attach(2, m_cube.vbuffer, bufsize(vertices), sizeof(glm::vec3));

        m_cube.self
            .Format(0, GL_FLOAT, 3, 0)    //
            .Format(2, GL_FLOAT, 3, 0)
            .BindFormat(0, 0)
            .BindFormat(2, 2)
            .Enable(0)
            .Enable(2);

        m_cube.cnt = vertices.size();
    }

    // plane
    {
        auto vertices = d3::Flatten(d3::Plane());
        auto normals = d3::GenerateNormals(vertices);
        std::vector<glm::vec2> uv = {
            {0, 0},    //
            {1, 0},    //
            {1, 1},    //
            {1, 1},    //
            {0, 1},    //
            {0, 0}     //
        };

        auto [tangents, _bitangents] = d3::GenerateTangents(vertices, uv);

        using d3::bufsize;

        m_plane.vbuffer
            .Alloc(bufsize(vertices)         //
                       + bufsize(uv)         //
                       + bufsize(normals)    //
                       + bufsize(tangents),
                   nullptr, gpu::Buffer::Usage::StaticDraw)
            .Write(0, bufsize(vertices), vertices.data())
            .Write(bufsize(vertices), bufsize(uv), uv.data())
            .Write(bufsize(vertices) + bufsize(uv), bufsize(normals), normals.data())
            .Write(bufsize(vertices) + bufsize(uv) + bufsize(normals), bufsize(tangents), tangents.data());

        m_plane
            .self    //
            .Attach(0, m_plane.vbuffer, 0, sizeof(glm::vec3))
            .Attach(1, m_plane.vbuffer, bufsize(vertices), sizeof(glm::vec2))
            .Attach(2, m_plane.vbuffer,    //
                    bufsize(vertices) + bufsize(uv), sizeof(glm::vec3))
            .Attach(3, m_plane.vbuffer, bufsize(vertices) + bufsize(uv) + bufsize(normals), sizeof(glm::vec3));

        m_plane
            .self    //
            .Format(0, GL_FLOAT, 3, 0)
            .Format(1, GL_FLOAT, 2, 0)
            .Format(2, GL_FLOAT, 3, 0)
            .Format(3, GL_FLOAT, 3, 0)
            .BindFormat(0, 0)
            .BindFormat(1, 1)
            .BindFormat(2, 2)
            .BindFormat(3, 3)
            .Enable(0)
            .Enable(1)
            .Enable(2)
            .Enable(3);

        m_plane.transform.position -= glm::vec3(0, 2, 0);
        m_plane.transform.scale *= 5.0;

        m_plane.cnt = vertices.size();

        {
            using owlet::utils::ReadImage;
            using std::filesystem::current_path;
            auto img = ReadImage(current_path() / "resources" / "normal_map_3.jpg");

            m_plane
                .normal_map    //
                .Alloc(GL_RGB32F, {img.width, img.height}, 5)
                .Filter(gpu::TextureMinFilter::Linear2, gpu::TextureMagFilter::Linear)
                .Wrap(gpu::TextureWrap::ToBorder, gpu::TextureWrap::ToBorder)
                .Write(0,                          //
                       {0, 0},                     //
                       {img.width, img.height},    //
                       GL_RGB,                     //
                       GL_UNSIGNED_BYTE,           //
                       img.data.data()             //
                       )
                .Bake();
        }

        {
            using owlet::utils::ReadImage;
            using std::filesystem::current_path;
            auto w = ReadImage(current_path() / "resources" / "displacement_map_3.jpg");

            m_plane
                .displacement_map    //
                .Alloc(GL_RGB32F, {w.width, w.height})
                .Filter(gpu::TextureMinFilter::Linear2, gpu::TextureMagFilter::Linear)
                .Wrap(gpu::TextureWrap::ToEdge, gpu::TextureWrap::ToEdge)
                .Write(0,                      //
                       {0, 0},                 //
                       {w.width, w.height},    //
                       GL_RED,                 //
                       GL_UNSIGNED_BYTE,       //
                       w.data.data()           //
                );
        }
    }

    // player shaders
    {
        using owlet::utils::ReadFile;
        using std::filesystem::current_path;

        m_player.shader
            .vertex    //
            .Sources({ReadFile(current_path() / "glsl" / "main.vert")})
            .RequireCompile();
        m_player.shader
            .fragment    //
            .Sources({ReadFile(current_path() / "glsl" / "main.frag")})
            .RequireCompile();

        m_player.shader
            .program    //
            .Attach(m_player.shader.vertex)
            .Attach(m_player.shader.fragment)
            .RequireLink();

        m_player.shader.material.Refresh()
            .Track("u_mvp.model")
            .Track("u_mvp.view")
            .Track("u_mvp.projection")
            .Track("u_camera.position", false)
            .Track("u_directional_light.space", false)
            .Track("u_directional_light.depth_map", false)
            .Track("u_directional_light.direction", false)
            .Track("u_material.displacement_map");
    }

    // sun light
    {
        const std::tuple<int32, int32> depth_map_size = std::make_tuple(1024, 1024);

        m_sun
            .depth_texture    // light shadow texture buffer
            .Alloc(GL_DEPTH_COMPONENT32F, depth_map_size)
            .Filter(gpu::TextureMinFilter::Near, gpu::TextureMagFilter::Near)
            .Wrap(gpu::TextureWrap::ToBorder, gpu::TextureWrap::ToBorder)
            .Border(1.0f, 1.0f, 1.0f, 1.0f);

        m_sun
            .depth_frame    // light shadow frame buffer
            .Attach(GL_DEPTH_ATTACHMENT, 0, m_sun.depth_texture)
            .DrawBuffer(GL_NONE)
            .ReadBuffer(GL_NONE);

        debug::Require(m_sun.depth_frame.IsValid(GL_FRAMEBUFFER), "Shadow framebuffer is not valid");

        using owlet::utils::ReadFile;
        using std::filesystem::current_path;

        m_sun.shader
            .vertex    //
            .Sources({ReadFile(current_path() / "glsl/depth_map.vert")})
            .RequireCompile();
        m_sun.shader
            .fragment    //
            .Sources({ReadFile(current_path() / "glsl/depth_map.frag")})
            .RequireCompile();

        m_sun.shader
            .program    //
            .Attach(m_sun.shader.vertex)
            .Attach(m_sun.shader.fragment)
            .RequireLink();

        m_sun.shader
            .material    //
            .Refresh()
            .Track("u_mvp.model")
            .Track("u_mvp.view")
            .Track("u_mvp.projection");
    }

    m_state.Enable({GL_DEPTH_TEST, GL_CULL_FACE});

    // point light intialization
    {
        auto& light = m_point_light;

        light.depth_map.Alloc(GL_DEPTH_COMPONENT32F, 1000)
            .Wrap(gpu::TextureWrap::ToBorder, gpu::TextureWrap::ToBorder, gpu::TextureWrap::ToBorder)
            .Filter(gpu::TextureMinFilter::Near2, gpu::TextureMagFilter::Near)
            .Border(0.0f, 0.0f, 0.0f, 1.0f);

        light
            .depth_frame    //
            .Attach(GL_DEPTH_ATTACHMENT, 0, light.depth_map)
            .DrawBuffer(GL_NONE)
            .ReadBuffer(GL_NONE);

        debug::Require(light.depth_frame.IsValid(GL_FRAMEBUFFER), "Point light with cubemap bounded");

        {
            using owlet::utils::ReadFile;
            using std::filesystem::current_path;

            light.shader
                .vertex    //
                .Sources({ReadFile(current_path() / "glsl" / "point_light.vert")})
                .RequireCompile();
            light.shader
                .geometry    //
                .Sources({ReadFile(current_path() / "glsl" / "point_light.geom")})
                .RequireCompile();
            light.shader
                .fragment    //
                .Sources({ReadFile(current_path() / "glsl" / "point_light.frag")})
                .RequireCompile();
        }

        light.shader
            .program    //
            .Attach(light.shader.vertex)
            .Attach(light.shader.fragment)
            .Attach(light.shader.geometry)
            .RequireLink();

        light.shader
            .material    //
            .Refresh()
            .Track("u_light_position")
            .Track("u_far_plane");
    }

    // screen
    {
        auto& self = m_screen;

        self.frame    //
            .Attach(GL_COLOR_ATTACHMENT0, 0, self.light_buffer)
            .Attach(GL_COLOR_ATTACHMENT1, 0, self.brightness_buffer)
            .Attach(GL_DEPTH_ATTACHMENT, self.depth_buffer)
            .DrawBuffers({GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1});

        std::tuple<int32, int32> window_size = {int32(1920 * 1.5), int32(1080 * 1.5)};

        self.light_buffer    //
            .Alloc(GL_RGBA32F, window_size, 4)
            .Filter(gpu::TextureMinFilter::Linear2, gpu::TextureMagFilter::Near)
            .Wrap(gpu::TextureWrap::ToEdge, gpu::TextureWrap::ToEdge);

        self.brightness_buffer    //
            .Alloc(GL_RGB32F, window_size)
            .Filter(gpu::TextureMinFilter::Linear2, gpu::TextureMagFilter::Linear)
            .Wrap(gpu::TextureWrap::ToEdge, gpu::TextureWrap::ToEdge);

        self.depth_buffer    //
            .Alloc(GL_DEPTH_COMPONENT16, window_size);

        debug::Require(self.frame.IsValid(GL_FRAMEBUFFER),    //
                       "Off-screen framebuffer should be valid");

        auto rect = d3::Quad();

        std::vector<glm::vec2> uvs = {
            {0, 0},    //
            {1, 0},    //
            {1, 1},    //
            {0, 1},    //
        };

        self.vbuf                                //
            .Alloc(d3::bufsize(rect.vertices)    //
                       + d3::bufsize(uvs),
                   nullptr,    //
                   gpu::Buffer::Usage::StaticDraw)
            .Write(0, d3::bufsize(rect.vertices), rect.vertices.data())
            .Write(d3::bufsize(rect.vertices), d3::bufsize(uvs), uvs.data());

        self.ibuf                                 //
            .Alloc(d3::bufsize(rect.elements),    //
                   rect.elements.data(),          //
                   gpu::Buffer::Usage::StaticDraw);

        self.rect    //
            .Format(0, GL_FLOAT, 3, 0)
            .Format(1, GL_FLOAT, 2, 0)
            .Attach(0, self.vbuf, 0, sizeof(glm::vec3))
            .Attach(1, self.vbuf, d3::bufsize(rect.vertices), sizeof(glm::vec2))
            .BindFormat(0, 0)
            .BindFormat(1, 1)
            .Enable(0)
            .Enable(1)
            .AttachIndex(self.ibuf.As<gpu::IndexBuffer>());
    }

    // post processing
    {
        auto& self = m_accumulator_shader;

        using owlet::utils::ReadFile;
        using std::filesystem::current_path;

        self.vertex    //
            .Sources({ReadFile(current_path() / "glsl" / "simple.vert")})
            .RequireCompile("Accumulator vertex");
        self.fragment    //
            .Sources({ReadFile(current_path() / "glsl" / "accumulator.frag")})
            .RequireCompile("Accumulator fragment");

        self.program    //
            .Attach(self.vertex)
            .Attach(self.fragment)
            .RequireLink("Post procession accumulator");

        self.material.Refresh();
    }

    // Bloom effect init
    {
        auto& self = m_blur;

        self.frame.Attach(GL_COLOR_ATTACHMENT0, 0, self.pong);
        self.frame.Attach(GL_COLOR_ATTACHMENT1, 0, self.ping);

        self.frame.DrawBuffer(GL_COLOR_ATTACHMENT0);

        auto [width, height] = m_screen.brightness_buffer.Size();
        self.ping    //
            .Alloc(GL_RGB32F, {width / 20, height / 20})
            .Filter(gpu::TextureMinFilter::Linear, gpu::TextureMagFilter::Linear)
            .Wrap(gpu::TextureWrap::ToEdge, gpu::TextureWrap::ToEdge);

        self.pong    //
            .Alloc(GL_RGB32F, self.ping.Size())
            .Filter(gpu::TextureMinFilter::Linear, gpu::TextureMagFilter::Linear)
            .Wrap(gpu::TextureWrap::ToEdge, gpu::TextureWrap::ToEdge);

        {
            using std::filesystem::current_path;
            using utils::ReadFile;
            self.shader
                .vertex    //
                .Sources({ReadFile(current_path() / "glsl" / "simple.vert")})
                .RequireCompile("Bloom vertex");
            self.shader
                .fragment    //
                .Sources({ReadFile(current_path() / "glsl" / "blur" / "gauss.frag")})
                .RequireCompile("Bloom fragment");

            self.shader.Apply("Bloom shader");
        }
    }
}

void ShadowScene::Unload() {}

void ShadowScene::Update(float dt) {
    auto [window_width, window_height] = App::Instance()->MainWindow().Size();

    m_player.camera.Commit(dt);

    auto draw = [&](gpu::Material& mat) {
        mat.UpdateUniform("u_mvp.model", m_cube.transform.Matrix(m_settings));

        m_cube.self.Bind();
        m_cube.self.GL()->DrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(m_cube.cnt));
        m_cube.self.Unbind();

        mat.UpdateUniform("u_mvp.model", m_plane.transform.Matrix(m_settings));

        m_plane.self.Bind();
        m_plane.self.GL()->DrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(m_plane.cnt));
        m_plane.self.Unbind();
    };

    // point light depth map
    if (not m_point_light.calculated) {
        auto& light = m_point_light;

        light.shader.program.Use();
        auto size = static_cast<GLsizei>(m_point_light.depth_map.Size());
        light.shader.program.GL()->Viewport(0, 0, size, size);

        light.depth_frame.Bind(nullptr, GL_FRAMEBUFFER);
        light.shader.program.GL()->Clear(GL_DEPTH_BUFFER_BIT);

        for (usize i = 0; i < light.views.size(); i++) {
            // UniformLocation in material cannot locate arrays yet
            auto location = light.shader.program.UniformLocation(fmt::format("u_shadow_matrices[{}]", i));
            light.shader.program.UpdateUniform(location, false, light.views[i].ViewProjectionMatrix());
        }
        light.shader
            .material    //
            .UpdateUniform("u_light_position", point_light.position)
            .UpdateUniform("u_far_plane", point_light.far_plane)
            .UpdateUniform("u_mvp.view", light.views[0].ViewMatrix())
            .UpdateUniform("u_mvp.projection", light.views[0].ProjectionMatrix());

        m_state.Begin(nullptr);
        m_state.GL()->CullFace(GL_FRONT);
        draw(light.shader.material);
        m_state.GL()->CullFace(GL_BACK);
        m_state.End();

        light.depth_frame.Unbind();

        light.calculated = true;
    }

    // directional light depth map
    if (not m_sun.calculated) {
        m_sun.shader.program.Use();
        auto [width, height] = m_sun.depth_texture.Size();
        m_sun.shader.program.GL()->Viewport(0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height));

        m_sun.depth_frame.Bind(nullptr, GL_FRAMEBUFFER);
        m_sun.shader.program.GL()->Clear(GL_DEPTH_BUFFER_BIT);

        m_sun.shader.material.UpdateUniform("u_mvp.view", m_sun.camera.ViewMatrix());
        m_sun.shader.material.UpdateUniform("u_mvp.projection", m_sun.camera.ProjectionMatrix());

        m_state.Begin(nullptr);
        m_state.GL()->CullFace(GL_FRONT);
        draw(m_sun.shader.material);
        m_state.GL()->CullFace(GL_BACK);
        m_state.End();

        m_sun.depth_frame.Unbind();
        m_sun.calculated = true;
    }

    // off-screen render
    {
        auto& self = m_player;
        auto& prog = m_player.shader.program;
        auto [width, height] = m_screen.light_buffer.Size();

        prog.Use();
        m_screen.frame.Bind(nullptr, GL_FRAMEBUFFER);

        prog.GL()->Viewport(0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height));
        prog.GL()->Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        auto& mat = self.shader.material;

        mat    //
            .UpdateUniform("u_mvp.view", m_player.camera.GetCamera().ViewMatrix())
            .UpdateUniform("u_mvp.projection", m_player.camera.GetCamera().ProjectionMatrix())
            .UpdateSampler("u_directional_light.depth_map", 0)
            .UpdateUniform("u_directional_light.space", m_sun.camera.ViewProjectionMatrix())
            .UpdateUniform("u_directional_light.direction", m_sun.camera.position - m_sun.camera.target)
            .UpdateUniform("u_camera.position", m_player.camera.GetTransform().position)

            .UpdateSamplerCube("u_point_light.depth_map", 1)
            .UpdateUniform("u_point_light.position", point_light.position)
            .UpdateUniform("u_point_light.far_plane", 10.0f)
            .UpdateSampler("u_material.normal_map", 2)
            .UpdateSampler("u_material.displacement_map", 3)
            .UpdateUniform("u_brightness_border", 100.0f);

        m_sun.depth_texture.AttachUniform(0);
        m_point_light.depth_map.AttachUniform(1);
        m_plane.normal_map.AttachUniform(2);
        m_plane.displacement_map.AttachUniform(3);

        m_state.Begin(nullptr);
        draw(mat);
        m_state.End();

        m_screen.frame.Unbind();

        m_screen.light_buffer.Bake();
    }

    const int32 bloom_count = 4;
    gpu::Texture2D* ping_pong[] = {&m_blur.pong, &m_blur.ping};
    // Bloom effect computation
    {
        auto& self = m_blur;
        auto& frame = self.frame;
        frame.Bind(nullptr, GL_FRAMEBUFFER);

        auto& prog = self.shader.program;
        prog.Use();
        auto [width, height] = self.ping.Size();
        prog.GL()->Viewport(0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height));

        self.shader.material.UpdateSampler("u_brightness", 0);
        for (int32 i = 0; i < bloom_count; i++) {
            frame.DrawBuffer(GL_COLOR_ATTACHMENT0 + i % 2);
            prog.GL()->Clear(GL_COLOR_BUFFER_BIT);

            if (i == 0) {
                m_screen.brightness_buffer.AttachUniform(0);
            } else {
                ping_pong[(i + 1) % 2]->AttachUniform(0);
            }
            float x = i % 2 == 0;
            self.shader.material.UpdateUniform("u_offset", {x, 1.0f - x});

            m_screen.rect.Bind();
            prog.GL()->DrawElements(GL_TRIANGLES,                                         //
                                    static_cast<GLsizei>(m_screen.ibuf.Size<int32>()),    //
                                    GL_UNSIGNED_INT,                                      //
                                    nullptr);
            m_screen.rect.Unbind();
        }

        frame.Unbind();
    }

    // Post-process accumulator
    {
        auto& self = m_accumulator_shader;
        auto& prog = self.program;

        prog.Use();
        prog.GL()->Viewport(0, 0, window_width, window_height);
        prog.GL()->Clear(GL_COLOR_BUFFER_BIT);

        self.material    //
            .UpdateSampler("u_channels.color", 0)
            .UpdateSampler("u_channels.brightness", 1);

        m_screen.light_buffer.AttachUniform(0);
        ping_pong[(bloom_count - 1) % 2]->AttachUniform(1);

        // draw rect
        m_screen.rect.Bind();
        prog.GL()->DrawElements(GL_TRIANGLES,                                         //
                                static_cast<GLsizei>(m_screen.ibuf.Size<int32>()),    //
                                GL_UNSIGNED_INT,                                      //
                                nullptr);
        m_screen.rect.Unbind();
    }
}

void ShadowScene::OnCursorPositionChanged(float dx, float dy) {
    auto [width, height] = App::Instance()->MainWindow().Size();

    m_player.camera.ObserveMouseMovement(dx, dy, width, height);
}

void ShadowScene::OnInput(int32 key_code, int32 scan_code, int32 action, int32 mode) {
    m_player.camera.ObserveKeyEvents(key_code, scan_code, action, mode);

    if (key_code == GLFW_KEY_ESCAPE) {
        App::Instance()->MainWindow().SetShouldClose(true);
    }
}

}    // namespace shm
