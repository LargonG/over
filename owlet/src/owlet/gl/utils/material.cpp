#include <owlet/debug/assert.h>
#include <owlet/debug/require.h>
#include <owlet/gl/allocator.h>
#include <owlet/gl/utils/material.h>

#include <string>
#include <string_view>

#include <owlet/debug/gl.h>
#include <owlet/debug/log.h>
#include <owlet/gl/core.h>
#include <owlet/gl/program.h>
#include <owlet/types.h>

#include <fmt/format.h>

namespace owlet::gl {

Material::Material(Program& program) : m_program(&program), m_uniforms() {
    Refresh();
}

bool Material::UniformExists(const std::string& name) const noexcept {
    return m_uniforms.contains(name) && m_uniforms.at(name).exists;
}

Material& Material::Track(const std::string& name, bool required) {
    if (required) {
        debug::Require(UniformExists(name), fmt::format("Name `{}` is required, but not found", name));
    }
    m_uniforms[name].required = required;

    return *this;
}

Material& Material::Rebind(Program* new_program) {
    m_program = new_program;

    if (not m_program) {
        return *this;
    }
    return Refresh();
}

Material& Material::Refresh() {
    debug::Require(m_program, "Program is null");

    auto uniforms = m_program->ActiveUniforms();

    // todo: reimplement

    for (auto& [_, uniform_value] : m_uniforms) {
        uniform_value.exists = false;
    }

    for (auto& uniform : uniforms) {
        m_uniforms[uniform.name].exists = true;
        m_uniforms[uniform.name].uniform = uniform;
    }

    for (const auto& [uniform_name, uniform_value] : m_uniforms) {
        debug::Assert(not uniform_value.required || uniform_value.exists,
                      fmt::format("Uniform {} not found", uniform_name));
    }

    return *this;
}

bool Material::ContainsUniform(const std::string& name) {
    return m_uniforms.contains(name);
}

Material& Material::UpdateUniform(const std::string& name, float x) {
    return UpdateUniformT(name, GL_FLOAT, x);
}

Material& Material::UpdateUniform(const std::string& name, float x, float y) {
    return UpdateUniformT(name, GL_FLOAT_VEC2, x, y);
}

Material& Material::UpdateUniform(const std::string& name, float x, float y, float z) {
    return UpdateUniformT(name, GL_FLOAT_VEC3, x, y, z);
}

Material& Material::UpdateUniform(const std::string& name, float x, float y, float z, float w) {
    return UpdateUniformT(name, GL_FLOAT_VEC4, x, y, z, w);
}

Material& Material::UpdateUniform(const std::string& name, int32 count, int32 size, const float* data) {
    switch (size) {
        case 1:
            return UpdateUniformT(name, GL_FLOAT, count, size, data);
        case 2:
            return UpdateUniformT(name, GL_FLOAT_VEC2, count, size, data);
        case 3:
            return UpdateUniformT(name, GL_FLOAT_VEC3, count, size, data);
        case 4:
            return UpdateUniformT(name, GL_FLOAT_VEC4, count, size, data);
    }
    debug::Unreachable(fmt::format("Unexpected size: {}", size));
}

Material& Material::UpdateUniform(const std::string& name, glm::vec4 point) {
    return UpdateUniform(name, point.x, point.y, point.z, point.w);
}

Material& Material::UpdateUniform(const std::string& name, glm::vec3 point) {
    return UpdateUniform(name, point.x, point.y, point.z);
}

Material& Material::UpdateUniform(const std::string& name, glm::vec2 point) {
    return UpdateUniform(name, point.x, point.y);
}

Material& Material::UpdateUniform(const std::string& name, int32 count, const glm::vec3* data) {
    return UpdateUniform(name, count, 3, reinterpret_cast<const float*>(data));
}

Material& Material::UpdateUniform(const std::string& name, int32 a) {
    return UpdateUniformT(name, GL_INT, a);
}

Material& Material::UpdateUniform(const std::string& name, int32 a, int32 b) {
    return UpdateUniformT(name, GL_INT_VEC2, a, b);
}

Material& Material::UpdateUniform(const std::string& name, int32 a, int32 b, int32 c) {
    return UpdateUniformT(name, GL_INT_VEC3, a, b, c);
}

Material& Material::UpdateUniform(const std::string& name, int32 a, int32 b, int32 c, int32 d) {
    return UpdateUniformT(name, GL_INT_VEC4, a, b, c, d);
}

Material& Material::UpdateUniform(const std::string& name, int32 count, int32 size, const int32* data) {
    switch (size) {
        case 1:
            return UpdateUniformT(name, GL_INT, count, size, data);
        case 2:
            return UpdateUniformT(name, GL_INT_VEC2, count, size, data);
        case 3:
            return UpdateUniformT(name, GL_INT_VEC3, count, size, data);
        case 4:
            return UpdateUniformT(name, GL_INT_VEC4, count, size, data);
    }
    debug::Unreachable(fmt::format("Unexpected size: {}", size));
}

Material& Material::UpdateUniform(const std::string& name, glm::mat4 matrix) {
    return UpdateUniformT(name, GL_FLOAT_MAT4, false, matrix);
}

Material& Material::UpdateSampler(const std::string& name, int32 id) {
    return UpdateUniformT(name, GL_SAMPLER_2D, id);
}

Material& Material::UpdateSamplerCube(const std::string& name, int32 id) {
    return UpdateUniformT(name, GL_SAMPLER_CUBE, id);
}

Material& Material::UpdateShadowSampler(const std::string& name, int32 id) {
    return UpdateUniformT(name, GL_SAMPLER_2D_SHADOW, id);
}

owlet::gl::Material::Uniform Material::UniformOrNull(const std::string& name) {
    return m_uniforms.contains(name) ? m_uniforms.at(name)
                                     : Uniform{
                                           .uniform =
                                               {
                                                   .name = name,
                                               },
                                       };
}

}    // namespace owlet::gl
