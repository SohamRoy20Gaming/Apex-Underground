#pragma once
#include <windows.h>
#include <GL/gl.h>
#include <cstdint>
#include <cstddef>
#include <cstring>

// Minimal OpenGL 3.3 Core constants & function loader for Windows (zero external dependencies)
#ifndef GL_ARRAY_BUFFER
#define GL_ARRAY_BUFFER                   0x8892
#define GL_ELEMENT_ARRAY_BUFFER           0x8893
#define GL_STATIC_DRAW                    0x88E4
#define GL_DYNAMIC_DRAW                   0x88E8
#define GL_STREAM_DRAW                    0x88E0
#define GL_FRAGMENT_SHADER                0x8B30
#define GL_VERTEX_SHADER                  0x8B31
#define GL_COMPILE_STATUS                 0x8B81
#define GL_LINK_STATUS                    0x8B82
#define GL_INFO_LOG_LENGTH                0x8B84
#define GL_TEXTURE0                       0x84C0
#define GL_TEXTURE1                       0x84C1
#define GL_TEXTURE2                       0x84C2
#define GL_TEXTURE3                       0x84C3
#define GL_CLAMP_TO_EDGE                  0x812F
#define GL_MIRRORED_REPEAT                0x8370
#define GL_FRAMEBUFFER                    0x8D40
#define GL_RENDERBUFFER                   0x8D41
#define GL_COLOR_ATTACHMENT0              0x8CE0
#define GL_COLOR_ATTACHMENT1              0x8CE1
#define GL_DEPTH_ATTACHMENT               0x8D00
#define GL_DEPTH_COMPONENT24              0x81A6
#define GL_FRAMEBUFFER_COMPLETE           0x8CD5
#define GL_RGBA16F                        0x881A
#define GL_RGB16F                         0x881B
#define GL_RGBA8                          0x8058
#define GL_HALF_FLOAT                     0x140B
#define GL_BGRA                           0x80E1
#define GL_MULTISAMPLE                    0x809D
#define GL_GENERATE_MIPMAP                0x8191
#define GL_TEXTURE_MAX_ANISOTROPY_EXT     0x84FE
#define GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT 0x84FF
#define GL_TEXTURE_WRAP_S                 0x2802
#define GL_TEXTURE_WRAP_T                 0x2803
#define GL_FUNC_ADD                       0x8006
#define GL_CONSTANT_ALPHA                 0x8003
#define GL_ONE_MINUS_CONSTANT_ALPHA       0x8004
#define GL_PROGRAM_POINT_SIZE             0x8642
#define GL_RED                            0x1903
#define GL_R8                             0x8229
#define GL_RG                             0x8227
#define GL_TEXTURE_BASE_LEVEL             0x813C
#define GL_TEXTURE_MAX_LEVEL              0x813D
#endif

// WGL extension constants
#define WGL_DRAW_TO_WINDOW_ARB            0x2001
#define WGL_SUPPORT_OPENGL_ARB            0x2010
#define WGL_DOUBLE_BUFFER_ARB             0x2011
#define WGL_PIXEL_TYPE_ARB                0x2013
#define WGL_TYPE_RGBA_ARB                 0x202B
#define WGL_COLOR_BITS_ARB                0x2014
#define WGL_DEPTH_BITS_ARB                0x2022
#define WGL_STENCIL_BITS_ARB              0x2023
#define WGL_CONTEXT_MAJOR_VERSION_ARB     0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB     0x2092
#define WGL_CONTEXT_PROFILE_MASK_ARB      0x9126
#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB  0x00000001

typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;
typedef ptrdiff_t GLintptr;

namespace au::gl {

#define AU_GL_FUNCS(X) \
    X(void,     GenVertexArrays,          (GLsizei n, GLuint* arrays)) \
    X(void,     DeleteVertexArrays,       (GLsizei n, const GLuint* arrays)) \
    X(void,     BindVertexArray,          (GLuint array)) \
    X(void,     GenBuffers,               (GLsizei n, GLuint* buffers)) \
    X(void,     DeleteBuffers,            (GLsizei n, const GLuint* buffers)) \
    X(void,     BindBuffer,               (GLenum target, GLuint buffer)) \
    X(void,     BufferData,               (GLenum target, GLsizeiptr size, const void* data, GLenum usage)) \
    X(void,     BufferSubData,            (GLenum target, GLintptr offset, GLsizeiptr size, const void* data)) \
    X(void,     EnableVertexAttribArray,  (GLuint index)) \
    X(void,     VertexAttribPointer,      (GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void* pointer)) \
    X(GLuint,   CreateShader,             (GLenum type)) \
    X(void,     DeleteShader,             (GLuint shader)) \
    X(void,     ShaderSource,             (GLuint shader, GLsizei count, const GLchar* const* string, const GLint* length)) \
    X(void,     CompileShader,            (GLuint shader)) \
    X(void,     GetShaderiv,              (GLuint shader, GLenum pname, GLint* params)) \
    X(void,     GetShaderInfoLog,         (GLuint shader, GLsizei bufSize, GLsizei* length, GLchar* infoLog)) \
    X(GLuint,   CreateProgram,            ()) \
    X(void,     DeleteProgram,            (GLuint program)) \
    X(void,     AttachShader,             (GLuint program, GLuint shader)) \
    X(void,     LinkProgram,              (GLuint program)) \
    X(void,     GetProgramiv,             (GLuint program, GLenum pname, GLint* params)) \
    X(void,     GetProgramInfoLog,        (GLuint program, GLsizei bufSize, GLsizei* length, GLchar* infoLog)) \
    X(void,     UseProgram,               (GLuint program)) \
    X(GLint,    GetUniformLocation,       (GLuint program, const GLchar* name)) \
    X(void,     Uniform1i,                (GLint loc, GLint v0)) \
    X(void,     Uniform1f,                (GLint loc, GLfloat v0)) \
    X(void,     Uniform2f,                (GLint loc, GLfloat v0, GLfloat v1)) \
    X(void,     Uniform3f,                (GLint loc, GLfloat v0, GLfloat v1, GLfloat v2)) \
    X(void,     Uniform4f,                (GLint loc, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3)) \
    X(void,     Uniform3fv,               (GLint loc, GLsizei count, const GLfloat* value)) \
    X(void,     Uniform4fv,               (GLint loc, GLsizei count, const GLfloat* value)) \
    X(void,     UniformMatrix4fv,         (GLint loc, GLsizei count, GLboolean transpose, const GLfloat* value)) \
    X(void,     ActiveTexture,            (GLenum texture)) \
    X(void,     GenerateMipmap,           (GLenum target)) \
    X(void,     GenFramebuffers,          (GLsizei n, GLuint* framebuffers)) \
    X(void,     DeleteFramebuffers,       (GLsizei n, const GLuint* framebuffers)) \
    X(void,     BindFramebuffer,          (GLenum target, GLuint framebuffer)) \
    X(void,     FramebufferTexture2D,     (GLenum target, GLenum attachment, GLenum textarget, GLuint texture, GLint level)) \
    X(void,     GenRenderbuffers,         (GLsizei n, GLuint* renderbuffers)) \
    X(void,     DeleteRenderbuffers,      (GLsizei n, const GLuint* renderbuffers)) \
    X(void,     BindRenderbuffer,         (GLenum target, GLuint renderbuffer)) \
    X(void,     RenderbufferStorage,      (GLenum target, GLenum internalformat, GLsizei width, GLsizei height)) \
    X(void,     FramebufferRenderbuffer,  (GLenum target, GLenum attachment, GLenum renderbuffertarget, GLuint renderbuffer)) \
    X(GLenum,   CheckFramebufferStatus,   (GLenum target)) \
    X(void,     DrawBuffers,              (GLsizei n, const GLenum* bufs))

#define AU_DECL_GL(ret, name, args) using PFN_##name = ret (APIENTRY*) args; inline PFN_##name name = nullptr;
AU_GL_FUNCS(AU_DECL_GL)
#undef AU_DECL_GL

using PFN_wglSwapIntervalEXT = BOOL (APIENTRY*)(int interval);
inline PFN_wglSwapIntervalEXT wglSwapIntervalEXT = nullptr;

using PFN_wglCreateContextAttribsARB = HGLRC (APIENTRY*)(HDC hDC, HGLRC hShareContext, const int* attribList);
using PFN_wglChoosePixelFormatARB = BOOL (APIENTRY*)(HDC hdc, const int* piAttribIList, const FLOAT* pfAttribFList, UINT nMaxFormats, int* piFormats, UINT* nNumFormats);

inline void* loadProc(const char* name) {
    void* p = reinterpret_cast<void*>(wglGetProcAddress(name));
    if (!p || p == reinterpret_cast<void*>(1) || p == reinterpret_cast<void*>(2) ||
        p == reinterpret_cast<void*>(3) || p == reinterpret_cast<void*>(-1)) {
        static HMODULE mod = LoadLibraryA("opengl32.dll");
        p = mod ? reinterpret_cast<void*>(GetProcAddress(mod, name)) : nullptr;
    }
    return p;
}

inline bool loadAll() {
    bool ok = true;
#define AU_LOAD_GL(ret, name, args) \
    name = reinterpret_cast<PFN_##name>(loadProc("gl" #name)); \
    if (!name) ok = false;
    AU_GL_FUNCS(AU_LOAD_GL)
#undef AU_LOAD_GL
    wglSwapIntervalEXT = reinterpret_cast<PFN_wglSwapIntervalEXT>(loadProc("wglSwapIntervalEXT"));
    return ok;
}

} // namespace au::gl
