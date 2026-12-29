#pragma once

#include <memory>
#include <string>
#include <string_view>

#include <owlet/collections.h>
#include <owlet/debug/core.h>
#include <owlet/gl/program.h>
#include <owlet/types.h>

#include <glm/glm.hpp>

namespace owlet::gl {

struct Material {
  private:
    struct Uniform {
        UniformVar uniform;

        bool exists = false;
        bool required = false;
    };

  public:
    Material(Program& program);

    bool UniformExists(const std::string& name) const noexcept;

    Material& Track(const std::string& name, bool required = true);

    Material& Rebind(Program* new_program);
    Material& Refresh();

    bool ContainsUniform(const std::string& name);

    Material& UpdateUniform(const std::string& name, float x);
    Material& UpdateUniform(const std::string& name, float x, float y);
    Material& UpdateUniform(const std::string& name, float x, float y, float z);
    Material& UpdateUniform(const std::string& name, float x, float y, float z, float w);
    Material& UpdateUniform(const std::string& name, int32 count, int32 size, const float* data);
    Material& UpdateUniform(const std::string& name, glm::vec4 point);
    Material& UpdateUniform(const std::string& name, glm::vec3 point);
    Material& UpdateUniform(const std::string& name, glm::vec2 point);
    Material& UpdateUniform(const std::string& name, int32 size, const glm::vec3* data);

    Material& UpdateUniform(const std::string& name, int32 a);
    Material& UpdateUniform(const std::string& name, int32 a, int32 b);
    Material& UpdateUniform(const std::string& name, int32 a, int32 b, int32 c);
    Material& UpdateUniform(const std::string& name, int32 a, int32 b, int32 c, int32 d);
    Material& UpdateUniform(const std::string& name, int32 count, int32 size, const int32* data);

    Material& UpdateUniform(const std::string& name, glm::mat4 matrix);

    Material& UpdateSampler(const std::string& name, int32 id);
    Material& UpdateSamplerCube(const std::string& name, int32 id);

    Material& UpdateShadowSampler(const std::string& name, int32 id);

  private:
    Uniform UniformOrNull(const std::string& name);

    template <class... Args>
    Material& UpdateUniformT(std::string name, GLenum type, Args&&... args) {
        if (not m_program) {
            return *this;
        }

        auto uni = UniformOrNull(name);

        if (not uni.exists && not uni.required) {
            return *this;
        }

        debug::Assert(
            uni.uniform.location != -1 && uni.uniform.type == type,
            fmt::format("Uniform: {}\n\tLocation:{}\n\tType:{}", name, uni.uniform.location, uni.uniform.type));

        m_program->UpdateUniform(uni.uniform.location, std::forward<Args>(args)...);
        return *this;
    }

    Program* m_program;
    hashmap<std::string, Uniform> m_uniforms;
};
}    // namespace owlet::gl
