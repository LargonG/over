#pragma once

#include <span>
#include <tuple>
#include <vector>

#include <owlet/gl/allocator.h>
#include <owlet/gl/context.h>
#include <owlet/gl/memory.h>
#include <owlet/types.h>

namespace owlet::gl {

struct Texture2D;
struct CubeMap;
struct Texture2DMultiSample;

struct SimpleFrameBufferAllocator : FrameBufferAllocator {
    SimpleFrameBufferAllocator() = default;

    FrameBufferId Alloc(Context*) override;

    void Dealloc(Context*, FrameBufferId) noexcept override;
};

struct SimpleRenderBufferAllocator : RenderBufferAllocator {
    RenderBufferId Alloc(Context*) override;

    void Dealloc(Context*, RenderBufferId) noexcept override;
};

struct RenderBuffer : Object<RenderBufferId> {
  public:
    RenderBuffer(Context*, RenderBufferAllocator* = nullptr);

    RenderBuffer& Alloc(GLenum internal_format, std::tuple<usize, usize> size);

  private:
    GLenum m_format;
    std::tuple<usize, usize> m_size;
    bool m_initialized;
};

struct FrameBuffer : Object<FrameBufferId> {
  public:
    enum struct Target : GLenum {
        Both = GL_FRAMEBUFFER,
        Read = GL_READ_FRAMEBUFFER,
        Draw = GL_DRAW_FRAMEBUFFER,
    };

    enum struct ReadyStatus : GLenum {
        Complete = GL_FRAMEBUFFER_COMPLETE,
        Undefined = GL_FRAMEBUFFER_UNDEFINED,
        IncompleteAttachment = GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT,
        IncompleteMissingAttachment = GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT,
        IncompleteDrawBuffer = GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER,
        IncompleteReadBuffer = GL_FRAMEBUFFER_INCOMPLETE_READ_BUFFER,
        Unsupported = GL_FRAMEBUFFER_UNSUPPORTED,
        IncompleteMultisample = GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE,
        IncompleteLayerTargets = GL_FRAMEBUFFER_INCOMPLETE_LAYER_TARGETS,
    };

    enum struct Attachment : GLenum {
        Color = GL_COLOR_ATTACHMENT0,
        Depth = GL_DEPTH_ATTACHMENT,
        Stencil = GL_STENCIL_ATTACHMENT,
        DepthStencil = GL_DEPTH_STENCIL_ATTACHMENT,
    };

    enum struct BlitFilter : GLenum {
        Near = GL_NEAREST,
        Linear = GL_LINEAR,
    };

    [[nodiscard]] static constexpr Attachment ColorAttachment(usize i) noexcept {
        return static_cast<Attachment>(GL_COLOR_ATTACHMENT0 + i);
    }

  public:
    FrameBuffer(Context*, FrameBufferAllocator* = nullptr);

    FrameBuffer& Attach(GLenum target, RenderBuffer&);
    FrameBuffer& Attach(Attachment target, RenderBuffer& value) { return Attach(static_cast<GLenum>(target), value); }

    FrameBuffer& Attach(GLenum target, int32 level, Texture2D&);
    FrameBuffer& Attach(Attachment target, Texture2D& texture, int32 level = 0) {
        return Attach(static_cast<GLenum>(target), level, texture);
    }

    FrameBuffer& Attach(GLenum target, int32 level, CubeMap&);
    FrameBuffer& Attach(Attachment target, CubeMap& cube_map, int32 level = 0) {
        return Attach(static_cast<GLenum>(target), level, cube_map);
    }

    FrameBuffer& Attach(GLenum target, Texture2DMultiSample&);
    FrameBuffer& Attach(Attachment target, Texture2DMultiSample& texture) {
        return Attach(static_cast<GLenum>(target), texture);
    }

    FrameBuffer& DrawBuffer(GLenum target);
    FrameBuffer& DrawBuffer(Attachment target) { return DrawBuffer(static_cast<GLenum>(target)); }

    FrameBuffer& DrawBuffers(std::vector<GLenum> draw_buffers);
    FrameBuffer& DrawBuffers(std::span<const Attachment> draw_buffers);
    FrameBuffer& DrawBuffers(std::initializer_list<Attachment> draw_buffers) {
        return DrawBuffers(std::span<const Attachment>(draw_buffers.begin(), draw_buffers.end()));
    }

    FrameBuffer& ReadBuffer(GLenum target);
    FrameBuffer& ReadBuffer(Attachment target) { return ReadBuffer(static_cast<GLenum>(target)); }

    [[nodiscard]] bool IsValid(GLenum target);
    [[nodiscard]] bool IsValid(Target target) { return IsValid(static_cast<GLenum>(target)); }

    FrameBuffer& Bind(FrameBuffer* previous, GLenum target);
    FrameBuffer& Bind(FrameBuffer* previous, Target target) { return Bind(previous, static_cast<GLenum>(target)); }
    FrameBuffer& Unbind();

    GLenum Status(GLenum target);
    ReadyStatus Status(Target target) { return ReadyStatus(Status(static_cast<GLenum>(target))); }

    GLenum ReadBuffer() const noexcept { return m_read_buffer; }
    Attachment ReadBufferT() const noexcept { return static_cast<Attachment>(m_read_buffer); }

    static void Blit(FrameBuffer& from, FrameBuffer& to,            //
                     Rect<int32> from_rect, Rect<int32> to_rect,    //
                     GLbitfield mask, BlitFilter filter);

  private:
    GLenum m_read_buffer;
    std::vector<GLenum> m_draw_buffers;

    mutable FrameBuffer* m_tmp_previous;
    mutable GLenum m_tmp_previous_target;
};
}    // namespace owlet::gl
