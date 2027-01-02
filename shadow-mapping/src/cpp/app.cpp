#include <owlet/gl/allocator.h>
#include <owlet/gl/shader.h>
#include <shm/app.h>

#include <memory>

#include <owlet/gl/core.h>
#include <owlet/gl/texture.h>

#include <shm/shadow_scene.h>

namespace shm {

App::App() : owlet::utils::DefaultApp() {
    CreateWindow(
        {
            .width = 1000,
            .height = 562,
            .title = "Shadow mapping",
            .gl = std::make_optional(owlet::gl::Version{
                .major = 4,
                .minor = 6,
            }),
        },
        {
            .default_buffer_allocator = std::make_unique<owlet::gl::SimpleBufferAllocator>(),
            .default_texture_2d_allocator =
                std::make_unique<owlet::gl::SimpleTextureAllocator>(owlet::gl::TextureType::Texture2D),
            .default_cube_map_allocator =
                std::make_unique<owlet::gl::SimpleTextureAllocator>(owlet::gl::TextureType::CubeMap),
            .default_render_buffer_allocator = std::make_unique<owlet::gl::SimpleRenderBufferAllocator>(),
            .default_frame_buffer_allocator = std::make_unique<owlet::gl::SimpleFrameBufferAllocator>(),
            .default_vertex_array_allocator = std::make_unique<owlet::gl::SimpleVertexArrayAllocator>(),
            .default_vertex_shader_allocator = std::make_unique<owlet::gl::SimpleShaderAllocator>(GL_VERTEX_SHADER),
            .default_geometry_shader_allocator = std::make_unique<owlet::gl::SimpleShaderAllocator>(GL_GEOMETRY_SHADER),
            .default_fragment_shader_allocator = std::make_unique<owlet::gl::SimpleShaderAllocator>(GL_FRAGMENT_SHADER),
            .default_program_allocator = std::make_unique<owlet::gl::SimpleProgramAllocator>(),
        });

    MainWindow().SetSwapInterval(0);

    Scenes().Add(std::make_unique<ShadowScene>(MainWindow().GL()));
}

}    // namespace shm
