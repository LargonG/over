#pragma once

#include <glad/gl.h>

namespace owlet::gl {

struct Context;

template <class Id>
struct Allocator {
  public:
    Allocator() noexcept {}

    virtual ~Allocator() {}

    [[nodiscard]] virtual Id Alloc(Context*) = 0;
    virtual void Dealloc(Context*, Id) noexcept = 0;
};

#define WL__DEF_GL_ID(name) enum class name##Id : GLuint{Null = 0};
#define WL__DEF_GL_ALLOC(name)                     \
    struct name##Allocator : Allocator<name##Id> { \
        virtual ~name##Allocator() = default;      \
    };

#define WL__DEF_ALLOC_IMPL(name) WL__DEF_GL_ID(name) WL__DEF_GL_ALLOC(name)

WL__DEF_ALLOC_IMPL(Buffer);
WL__DEF_ALLOC_IMPL(Texture);
WL__DEF_ALLOC_IMPL(RenderBuffer);
WL__DEF_ALLOC_IMPL(FrameBuffer);
WL__DEF_ALLOC_IMPL(VertexArray);
WL__DEF_ALLOC_IMPL(Program);

WL__DEF_GL_ID(Shader);

struct ShaderAllocator : Allocator<ShaderId> {
  public:
    virtual ~ShaderAllocator() = default;

    virtual GLenum ShaderType() const noexcept = 0;
};

}    // namespace owlet::gl
