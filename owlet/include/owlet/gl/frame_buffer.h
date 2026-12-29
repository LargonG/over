#pragma once

#include <tuple>
#include <vector>

#include <owlet/gl/memory.h>
#include <owlet/types.h>
#include "owlet/gl/context.h"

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
    FrameBuffer(Context*, FrameBufferAllocator* = nullptr);

    FrameBuffer& Attach(GLenum target, RenderBuffer&);
    FrameBuffer& Attach(GLenum target, int32 level, Texture2D&);
    FrameBuffer& Attach(GLenum target, int32 level, CubeMap&);
    FrameBuffer& Attach(GLenum target, Texture2DMultiSample&);

    FrameBuffer& DrawBuffer(GLenum target);
    FrameBuffer& DrawBuffers(std::vector<GLenum> draw_buffers);
    FrameBuffer& ReadBuffer(GLenum target);

    [[nodiscard]] bool IsValid(GLenum target);

    FrameBuffer& Bind(FrameBuffer* previous, GLenum target);
    FrameBuffer& Unbind();

    GLenum Status(GLenum target);

    GLenum ReadBuffer() const noexcept { return m_read_buffer; }

    static void Blit(FrameBuffer& from, FrameBuffer& to,            //
                     Rect<int32> from_rect, Rect<int32> to_rect,    //
                     GLbitfield mask, GLenum filter);

  private:
    void Bind(GLenum target, GLuint raw_id);

    GLenum m_read_buffer;
    std::vector<GLenum> m_draw_buffers;

    mutable FrameBuffer* m_tmp_previous;
    mutable GLenum m_tmp_previous_target;
};
}    // namespace owlet::gl
