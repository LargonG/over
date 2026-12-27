#include <owlet/debug/require.h>
#include <owlet/gl/allocator.h>
#include <owlet/gl/shader.h>

#include <algorithm>
#include <functional>
#include <iterator>
#include <string>
#include <tuple>

#include <owlet/debug/core.h>
#include <owlet/debug/gl.h>
#include <owlet/gl/memory.h>

#include <fmt/format.h>

namespace owlet::gl {

#pragma region Shader Allocator impl
SimpleShaderAllocator::SimpleShaderAllocator(GLenum shader_type) : m_shader_type(shader_type) {}

ShaderId SimpleShaderAllocator::Alloc(Context* gl) {
    GLuint res = gl->CreateShader(m_shader_type);
    debug::GLCheckError(gl);

    return ShaderId(res);
}

void SimpleShaderAllocator::Dealloc(Context* gl, ShaderId id) noexcept {
    auto raw_id = static_cast<GLuint>(id);
    debug::Assert(gl->IsShader(raw_id) &&
                  static_cast<GLenum>(Shader::GetParameter(gl, id, Shader::Parameter::Type)) == m_shader_type &&
                  static_cast<GLboolean>(Shader::GetParameter(gl, id, Shader::Parameter::DeleteStatus)) == GL_FALSE);

    gl->DeleteShader(raw_id);
    debug::GLCheckError(gl);
}

GLenum SimpleShaderAllocator::ShaderType() const noexcept {
    return m_shader_type;
}

#pragma endregion

GLint Shader::GetParameter(Context* gl, ShaderId id, Shader::Parameter param) {
    GLint result = 0;

    gl->GetShaderiv(static_cast<GLuint>(id), static_cast<GLenum>(param), &result);
    debug::GLCheckError(gl);

    return result;
}

Shader::Shader(GLenum type, Context* gl, std::function<ShaderAllocator*(Context*)> func, ShaderAllocator* alloc)
    : Object(gl, func, alloc), m_type(type), m_sources() {
    if constexpr (debug::g_owlet_debug) {
        auto* actual_allocator = alloc ? alloc : func(gl);
        debug::Require(m_type == actual_allocator->ShaderType(),
                       fmt::format("Shader Allocator type ({}) should be the same as Shader type ({})", m_type,
                                   actual_allocator->ShaderType()));
    }
}

static auto CStyle(std::span<std::string> values) {
    std::vector<GLint> lens;
    lens.reserve(values.size());
    std::vector<const char*> strs;
    strs.reserve(values.size());

    std::transform(values.begin(), values.end(), std::back_inserter(lens),
                   [](const std::string& value) { return static_cast<GLint>(value.size()); });
    std::transform(values.begin(), values.end(), std::back_inserter(strs),
                   [](const std::string& value) { return value.c_str(); });
    return std::make_tuple(strs, lens);
}

Shader& Shader::Sources(std::span<const std::string> sources) {
    m_sources.clear();
    m_sources.reserve(sources.size());
    std::copy(sources.begin(), sources.end(), std::back_inserter(m_sources));

    auto [strs, lens] = CStyle(m_sources);

    GL()->ShaderSource(RawId(), static_cast<GLsizei>(sources.size()), strs.data(), lens.data());
    debug::GLCheckError(GL());

    return *this;
}

bool Shader::Compile() {
    auto* gl = GL();

    gl->CompileShader(RawId());
    debug::GLCheckError(gl);

    return IsCompiled();
}

bool Shader::IsCompiled() {
    return static_cast<GLboolean>(GetParameter(GL(), Id(), Parameter::CompileStatus)) == GL_TRUE;
}

std::string Shader::InfoLog() {
    auto* gl = GL();
    GLint length = Shader::GetParameter(gl, Id(), Parameter::InfoLogLength);

    GLsizei actual_length = 0;
    std::string info_log;
    info_log.resize(length);

    gl->GetShaderInfoLog(RawId(), static_cast<GLsizei>(length), &actual_length, info_log.data());
    debug::GLCheckError(gl);

    info_log.resize(actual_length);

    return info_log;
}

void Shader::RequireCompile(std::string_view label) {
    Compile();

    debug::Require(IsCompiled(), fmt::format("\nLabel: {}\nShader compilation error:\n{}", label, InfoLog()));
}

VertexShader::VertexShader(Context* gl, ShaderAllocator* alloc)
    : Shader(GL_VERTEX_SHADER, gl, [](Context* gl) { return gl->DefaultVertexShaderAllocator(); }, alloc) {}

FragmentShader::FragmentShader(Context* gl, ShaderAllocator* alloc)
    : Shader(GL_FRAGMENT_SHADER, gl, [](Context* gl) { return gl->DefaultFragmentShaderAllocator(); }, alloc) {}

GeometryShader::GeometryShader(Context* gl, ShaderAllocator* alloc)
    : Shader(GL_GEOMETRY_SHADER, gl, [](Context* gl) { return gl->DefaultGeometryShaderAllocator(); }, alloc) {}
}    // namespace owlet::gl
