#pragma once

#include <owlet/debug/assert.h>
#include <owlet/debug/require.h>
#include <owlet/gl/allocator.h>
#include <owlet/gl/context.h>

#include <owlet/debug/core.h>
#include <utility>

namespace owlet::gl {

template <class Id>
struct Handler {
  private:
    using Alloc = Allocator<Id>;

    constexpr static Id null_value = Id::Null;

  public:
    Handler(Alloc* alloc, Context* context) : m_alloc(alloc), m_context(context), m_id(null_value) {}

    Handler(const Handler&) = delete;

    Handler(Handler&& other) noexcept : Handler() { *this = std::move(other); }

    Handler& operator=(Handler&& other) noexcept {
        std::swap(m_alloc, other.m_alloc);
        std::swap(m_context, other.m_context);
        std::swap(m_id, other.m_id);

        return *this;
    }

    ~Handler() { Free(); }

    [[nodiscard]] auto Get() const noexcept {
        if (m_id == null_value) {
            debug::Require(m_alloc != nullptr, "Allocator is null");
            debug::Assert(m_context != nullptr);

            m_id = Id(m_alloc->Alloc(m_context));
        }
        return m_id;
    }

    [[nodiscard]] auto GetRaw() const noexcept { return static_cast<GLuint>(Get()); }

    [[nodiscard]] auto Context() const noexcept { return m_context; }

  private:
    Handler() noexcept : m_alloc(nullptr), m_context(nullptr), m_id(null_value) {}

    void Free() {
        if (m_id == null_value) {
            return;
        }

        debug::Assert(m_alloc != nullptr && m_context != nullptr);

        m_alloc->Dealloc(m_context, m_id);
        m_id = null_value;
    }

    Alloc* m_alloc;
    gl::Context* m_context;
    mutable Id m_id;
};

}    // namespace owlet::gl
