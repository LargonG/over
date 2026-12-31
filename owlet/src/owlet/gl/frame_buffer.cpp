#include <owlet/debug/assert.h>
#include <owlet/debug/require.h>
#include <owlet/gl/context.h>
#include <owlet/gl/frame_buffer.h>

#include <utility>

#include <owlet/debug/core.h>
#include <owlet/debug/gl.h>
#include <owlet/gl/memory.h>
#include <owlet/gl/texture.h>

#include <glad/gl.h>

namespace owlet::gl {

RenderBuffer::RenderBuffer(Context* gl, RenderBufferAllocator* alloc)
    : Object(
          gl, [](Context* gl) { return gl->DefaultRenderBufferAllocator(); }, alloc),
      m_format(GL_DEPTH24_STENCIL8),
      m_size(0, 0),
      m_initialized(false) {}

RenderBuffer& RenderBuffer::Alloc(GLenum internal_format, std::tuple<usize, usize> size) {
    debug::Require(!m_initialized, "RenderBuffer has already been initialized, create new one");
    auto* gl = GL();

    auto [size_x, size_y] = size;

    WL__GL_SAFE_CALL(NamedRenderbufferStorage(RawId(),                         //
                                              internal_format,                 //
                                              static_cast<GLsizei>(size_x),    //
                                              static_cast<GLsizei>(size_y))    //
    );

    m_format = internal_format;
    m_size = size;
    m_initialized = true;

    return *this;
}

FrameBuffer::FrameBuffer(Context* gl, FrameBufferAllocator* alloc)
    : Object(
          gl, [](Context* gl) { return gl->DefaultFrameBufferAllocator(); }, alloc),
      m_read_buffer(GL_COLOR_ATTACHMENT0),
      m_draw_buffers({GL_COLOR_ATTACHMENT0, GL_DEPTH_STENCIL_ATTACHMENT}) {}

FrameBuffer& FrameBuffer::Attach(GLenum target, RenderBuffer& rb) {
    auto* gl = GL();

    WL__GL_SAFE_CALL(                        //
        NamedFramebufferRenderbuffer(        //
            RawId(),                         //
            target,                          //
            GL_RENDERBUFFER,                 //
            static_cast<GLuint>(rb.Id()))    //
    );

    return *this;
}

FrameBuffer& FrameBuffer::Attach(GLenum target, int32 level, Texture2D& texture) {
    auto* gl = GL();

    WL__GL_SAFE_CALL(                             //
        NamedFramebufferTexture(                  //
            RawId(),                              //
            target,                               //
            static_cast<GLuint>(texture.Id()),    //
            level)                                //
    );

    return *this;
}

FrameBuffer& FrameBuffer::Attach(GLenum target, Texture2DMultiSample& texture) {
    auto* gl = GL();

    WL__GL_SAFE_CALL(                             //
        NamedFramebufferTexture(                  //
            RawId(),                              //
            target,                               //
            static_cast<GLuint>(texture.Id()),    //
            0)                                    //
    );

    return *this;
}

FrameBuffer& FrameBuffer::Attach(GLenum target, int32 level, CubeMap& texture) {
    auto* gl = GL();

    WL__GL_SAFE_CALL(                             //
        NamedFramebufferTexture(                  //
            RawId(),                              //
            target,                               //
            static_cast<GLuint>(texture.Id()),    //
            level)                                //
    );

    return *this;
}

FrameBuffer& FrameBuffer::DrawBuffer(GLenum target) {
    auto* gl = GL();

    m_draw_buffers = {target};

    WL__GL_SAFE_CALL(                  //
        NamedFramebufferDrawBuffer(    //
            RawId(),                   //
            target)                    //
    );

    return *this;
}

FrameBuffer& FrameBuffer::DrawBuffers(std::vector<GLenum> draw_buffers) {
    auto* gl = GL();

    m_draw_buffers = std::move(draw_buffers);

    WL__GL_SAFE_CALL(                                       //
        NamedFramebufferDrawBuffers(                        //
            RawId(),                                        //
            static_cast<GLsizei>(m_draw_buffers.size()),    //
            m_draw_buffers.data())                          //
    );

    return *this;
}
FrameBuffer& FrameBuffer::DrawBuffers(std::span<const Attachment> draw_buffers) {
    m_draw_buffers.resize(draw_buffers.size());

    for (usize i = 0; i < draw_buffers.size(); i++) {
        m_draw_buffers[i] = static_cast<GLenum>(draw_buffers[i]);
    }

    auto* gl = GL();
    WL__GL_SAFE_CALL(                                       //
        NamedFramebufferDrawBuffers(                        //
            RawId(),                                        //
            static_cast<GLsizei>(m_draw_buffers.size()),    //
            m_draw_buffers.data())                          //
    );

    return *this;
}

FrameBuffer& FrameBuffer::ReadBuffer(GLenum target) {
    auto* gl = GL();

    WL__GL_SAFE_CALL(NamedFramebufferReadBuffer(RawId(), target));

    m_read_buffer = target;

    return *this;
}

bool FrameBuffer::IsValid(GLenum target) {
    return Status(target) == GL_FRAMEBUFFER_COMPLETE;
}

GLenum FrameBuffer::Status(GLenum target) {
    auto* gl = GL();

    GLenum result;
    WL__GL_SAFE_CALL_RETURN(CheckNamedFramebufferStatus(RawId(), target), result);

    return result;
}

void FrameBuffer::Blit(FrameBuffer& from, FrameBuffer& to,            //
                       Rect<int32> from_rect, Rect<int32> to_rect,    //
                       GLbitfield mask, BlitFilter filter) {
    debug::Assert(from.GL() == to.GL(), "Should be the same gl context");
    auto* gl = from.GL();

    auto from_raw_id = from.RawId();
    auto to_raw_id = to.RawId();

    WL__GL_SAFE_CALL(                                           //
        BlitNamedFramebuffer(from_raw_id, to_raw_id,            //
                             from_rect.left, from_rect.down,    //
                             from_rect.right, from_rect.up,     //
                             to_rect.left, to_rect.down,        //
                             to_rect.right, to_rect.up,         //
                             mask,                              //
                             static_cast<GLenum>(filter)        //
                             ));
}

FrameBuffer& FrameBuffer::Bind(FrameBuffer* previous, GLenum target) {
    m_tmp_previous = previous;
    m_tmp_previous_target = target;

    auto* gl = GL();
    WL__GL_SAFE_CALL(BindFramebuffer(target, RawId()));

    return *this;
}

FrameBuffer& FrameBuffer::Unbind() {
    auto* gl = GL();
    WL__GL_SAFE_CALL(BindFramebuffer(m_tmp_previous_target, m_tmp_previous ? m_tmp_previous->RawId() : 0));

    return *this;
}

FrameBufferId SimpleFrameBufferAllocator::Alloc(Context* gl) {
    GLuint id = 0;

    WL__GL_SAFE_CALL(CreateFramebuffers(1, &id));

    return FrameBufferId(id);
}

void SimpleFrameBufferAllocator::Dealloc(Context* gl, FrameBufferId id) noexcept {
    auto raw_id = static_cast<GLuint>(id);
    debug::Assert(gl->IsFramebuffer(raw_id));

    WL__GL_SAFE_CALL(DeleteFramebuffers(1, &raw_id));
}

RenderBufferId SimpleRenderBufferAllocator::Alloc(Context* gl) {
    GLuint id = 0;

    WL__GL_SAFE_CALL(CreateRenderbuffers(1, &id));

    return RenderBufferId(id);
}

void SimpleRenderBufferAllocator::Dealloc(Context* gl, RenderBufferId id) noexcept {
    auto raw_id = static_cast<GLuint>(id);
    debug::Assert(gl->IsRenderbuffer(raw_id));

    WL__GL_SAFE_CALL(DeleteRenderbuffers(1, &raw_id));
}

}    // namespace owlet::gl
