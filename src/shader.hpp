#pragma once
#include "gl_loader.hpp"
#include "math.hpp"
#include <string>
#include <unordered_map>
#include <cstdio>

namespace au {

class Shader {
public:
    GLuint id = 0;

    ~Shader() { destroy(); }

    void destroy() {
        if (id) {
            gl::DeleteProgram(id);
            id = 0;
        }
        locCache_.clear();
    }

    bool compile(const char* vertSrc, const char* fragSrc, std::string* errOut = nullptr) {
        destroy();
        GLuint vs = compileStage(GL_VERTEX_SHADER, vertSrc, errOut);
        if (!vs) return false;
        GLuint fs = compileStage(GL_FRAGMENT_SHADER, fragSrc, errOut);
        if (!fs) { gl::DeleteShader(vs); return false; }

        id = gl::CreateProgram();
        gl::AttachShader(id, vs);
        gl::AttachShader(id, fs);
        gl::LinkProgram(id);

        GLint linked = 0;
        gl::GetProgramiv(id, GL_LINK_STATUS, &linked);
        if (!linked) {
            GLint len = 0;
            gl::GetProgramiv(id, GL_INFO_LOG_LENGTH, &len);
            std::string log(len > 1 ? len : 1, '\0');
            gl::GetProgramInfoLog(id, len, nullptr, log.data());
            if (errOut) *errOut = "Link error: " + log;
            gl::DeleteShader(vs);
            gl::DeleteShader(fs);
            destroy();
            return false;
        }
        gl::DeleteShader(vs);
        gl::DeleteShader(fs);
        return true;
    }

    void use() const { gl::UseProgram(id); }

    GLint loc(const char* name) const {
        auto it = locCache_.find(name);
        if (it != locCache_.end()) return it->second;
        GLint l = gl::GetUniformLocation(id, name);
        locCache_[name] = l;
        return l;
    }

    void setInt(const char* name, int v) const { gl::Uniform1i(loc(name), v); }
    void setFloat(const char* name, float v) const { gl::Uniform1f(loc(name), v); }
    void setVec2(const char* name, float x, float y) const { gl::Uniform2f(loc(name), x, y); }
    void setVec3(const char* name, const Vec3& v) const { gl::Uniform3f(loc(name), v.x, v.y, v.z); }
    void setVec4(const char* name, const Vec4& v) const { gl::Uniform4f(loc(name), v.x, v.y, v.z, v.w); }
    void setMat4(const char* name, const Mat4& m) const { gl::UniformMatrix4fv(loc(name), 1, GL_FALSE, m.m); }
    void setVec3Array(const char* name, const Vec3* arr, int count) const {
        gl::Uniform3fv(loc(name), count, reinterpret_cast<const float*>(arr));
    }
    void setVec4Array(const char* name, const Vec4* arr, int count) const {
        gl::Uniform4fv(loc(name), count, reinterpret_cast<const float*>(arr));
    }

private:
    mutable std::unordered_map<std::string, GLint> locCache_;

    static GLuint compileStage(GLenum type, const char* src, std::string* errOut) {
        GLuint s = gl::CreateShader(type);
        gl::ShaderSource(s, 1, &src, nullptr);
        gl::CompileShader(s);
        GLint ok = 0;
        gl::GetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            GLint len = 0;
            gl::GetShaderiv(s, GL_INFO_LOG_LENGTH, &len);
            std::string log(len > 1 ? len : 1, '\0');
            gl::GetShaderInfoLog(s, len, nullptr, log.data());
            if (errOut) {
                *errOut = (type == GL_VERTEX_SHADER ? "Vert error: " : "Frag error: ") + log;
            }
            gl::DeleteShader(s);
            return 0;
        }
        return s;
    }
};

} // namespace au
