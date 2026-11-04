// SPDX-FileCopyrightText: 2026 Ingo Ruhnke <grumbel@gmail.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "gles_render.hpp"

#include "canvas.hpp"

#include "frame_stats.hpp"
#include "framebuffer.hpp"

#include "daylight.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>

// Use the same GL entry points as display.cpp via SDL_GL_GetProcAddress.
namespace racer {
namespace {

#if defined(__ANDROID__) || defined(__EMSCRIPTEN__) || defined(KURVEN_OPENGLES2)
#define KURVEN_GLES 1
#else
#define KURVEN_GLES 0
#endif

constexpr unsigned GL_COLOR_BUFFER_BIT_ = 0x00004000;
constexpr unsigned GL_BLEND_ = 0x0BE2;
constexpr unsigned GL_SRC_ALPHA_ = 0x0302;
constexpr unsigned GL_ONE_ = 1;
constexpr unsigned GL_ZERO_ = 0;
constexpr unsigned GL_DST_COLOR_ = 0x0306;
constexpr unsigned GL_ONE_MINUS_SRC_ALPHA_ = 0x0303;
constexpr unsigned GL_TEXTURE_2D_ = 0x0DE1;
constexpr unsigned GL_TEXTURE0_ = 0x84C0;
constexpr unsigned GL_TRIANGLE_STRIP_ = 0x0005;
constexpr unsigned GL_TRIANGLES_ = 0x0004;
constexpr unsigned GL_ARRAY_BUFFER_ = 0x8892;
constexpr unsigned GL_DYNAMIC_DRAW_ = 0x88E8;
constexpr unsigned GL_FLOAT_ = 0x1406;
constexpr unsigned GL_FALSE_ = 0;
constexpr unsigned GL_VERTEX_SHADER_ = 0x8B31;
constexpr unsigned GL_FRAGMENT_SHADER_ = 0x8B30;
constexpr unsigned GL_COMPILE_STATUS_ = 0x8B81;
constexpr unsigned GL_LINK_STATUS_ = 0x8B82;
constexpr unsigned GL_RGBA_ = 0x1908;
constexpr unsigned GL_UNSIGNED_BYTE_ = 0x1401;
constexpr unsigned GL_TEXTURE_MIN_FILTER_ = 0x2801;
constexpr unsigned GL_TEXTURE_MAG_FILTER_ = 0x2800;
constexpr unsigned GL_LINEAR_ = 0x2601;
constexpr unsigned GL_NEAREST_ = 0x2600;
constexpr unsigned GL_TEXTURE_WRAP_S_ = 0x2802;
constexpr unsigned GL_TEXTURE_WRAP_T_ = 0x2803;
constexpr unsigned GL_CLAMP_TO_EDGE_ = 0x812F;
constexpr unsigned GL_SCISSOR_TEST_ = 0x0C11;
constexpr unsigned GL_FRAMEBUFFER_ = 0x8D40;
constexpr unsigned GL_COLOR_ATTACHMENT0_ = 0x8CE0;
constexpr unsigned GL_DEPTH_ATTACHMENT_ = 0x8D00;
constexpr unsigned GL_RENDERBUFFER_ = 0x8D41;
constexpr unsigned GL_DEPTH_COMPONENT16_ = 0x81A5;
constexpr unsigned GL_FRAMEBUFFER_COMPLETE_ = 0x8CD5;
constexpr unsigned GL_FRAMEBUFFER_BINDING_ = 0x8CA6;
constexpr unsigned GL_DEPTH_BUFFER_BIT_ = 0x00000100;
constexpr unsigned GL_DEPTH_TEST_ = 0x0B71;
constexpr unsigned GL_LESS_ = 0x0201;
constexpr unsigned GL_ALWAYS_ = 0x0207;

struct GlApi {
    void (*ClearColor)(float, float, float, float) = nullptr;
    void (*Clear)(unsigned) = nullptr;
    void (*Viewport)(int, int, int, int) = nullptr;
    void (*Enable)(unsigned) = nullptr;
    void (*Disable)(unsigned) = nullptr;
    void (*BlendFunc)(unsigned, unsigned) = nullptr;
    void (*BlendFuncSeparate)(unsigned, unsigned, unsigned, unsigned) = nullptr;
    void (*DepthFunc)(unsigned) = nullptr;
    void (*DepthMask)(unsigned char) = nullptr;
    void (*Finish)() = nullptr;
    void (*Scissor)(int, int, int, int) = nullptr;
    unsigned (*CreateShader)(unsigned) = nullptr;
    void (*ShaderSource)(unsigned, int, const char* const*, const int*) = nullptr;
    void (*CompileShader)(unsigned) = nullptr;
    void (*GetShaderiv)(unsigned, unsigned, int*) = nullptr;
    void (*GetShaderInfoLog)(unsigned, int, int*, char*) = nullptr;
    void (*DeleteShader)(unsigned) = nullptr;
    unsigned (*CreateProgram)() = nullptr;
    void (*AttachShader)(unsigned, unsigned) = nullptr;
    void (*BindAttribLocation)(unsigned, unsigned, const char*) = nullptr;
    void (*LinkProgram)(unsigned) = nullptr;
    void (*GetProgramiv)(unsigned, unsigned, int*) = nullptr;
    void (*GetProgramInfoLog)(unsigned, int, int*, char*) = nullptr;
    void (*DeleteProgram)(unsigned) = nullptr;
    void (*UseProgram)(unsigned) = nullptr;
    int (*GetUniformLocation)(unsigned, const char*) = nullptr;
    void (*Uniform1i)(int, int) = nullptr;
    void (*Uniform2f)(int, float, float) = nullptr;
    void (*Uniform3f)(int, float, float, float) = nullptr;
    void (*Uniform1f)(int, float) = nullptr;
    void (*GenBuffers)(int, unsigned*) = nullptr;
    void (*DeleteBuffers)(int, const unsigned*) = nullptr;
    void (*BindBuffer)(unsigned, unsigned) = nullptr;
    void (*BufferData)(unsigned, std::ptrdiff_t, const void*, unsigned) = nullptr;
    void (*EnableVertexAttribArray)(unsigned) = nullptr;
    void (*DisableVertexAttribArray)(unsigned) = nullptr;
    void (*VertexAttribPointer)(unsigned, int, unsigned, unsigned char, int, const void*) = nullptr;
    void (*DrawArrays)(unsigned, int, int) = nullptr;
    void (*GenTextures)(int, unsigned*) = nullptr;
    void (*DeleteTextures)(int, const unsigned*) = nullptr;
    void (*BindTexture)(unsigned, unsigned) = nullptr;
    void (*ActiveTexture)(unsigned) = nullptr;
    void (*TexImage2D)(unsigned, int, int, int, int, int, unsigned, unsigned, const void*) = nullptr;
    void (*TexSubImage2D)(unsigned, int, int, int, int, int, unsigned, unsigned, const void*) = nullptr;
    void (*TexParameteri)(unsigned, unsigned, int) = nullptr;
    void (*PixelStorei)(unsigned, int) = nullptr;
    void (*GenFramebuffers)(int, unsigned*) = nullptr;
    void (*DeleteFramebuffers)(int, const unsigned*) = nullptr;
    void (*BindFramebuffer)(unsigned, unsigned) = nullptr;
    void (*FramebufferTexture2D)(unsigned, unsigned, unsigned, unsigned, int) = nullptr;
    void (*GenRenderbuffers)(int, unsigned*) = nullptr;
    void (*DeleteRenderbuffers)(int, const unsigned*) = nullptr;
    void (*BindRenderbuffer)(unsigned, unsigned) = nullptr;
    void (*RenderbufferStorage)(unsigned, unsigned, int, int) = nullptr;
    void (*FramebufferRenderbuffer)(unsigned, unsigned, unsigned, unsigned) = nullptr;
    unsigned (*CheckFramebufferStatus)(unsigned) = nullptr;
    void (*GetIntegerv)(unsigned, int*) = nullptr;
    void (*ReadPixels)(int, int, int, int, unsigned, unsigned, void*) = nullptr;
} g;

template <typename T>
T load(const char* name) {
    return reinterpret_cast<T>(reinterpret_cast<void*>(SDL_GL_GetProcAddress(name)));
}

bool load_gl() {
    if (g.Clear) return true;
    g.ClearColor = load<decltype(g.ClearColor)>("glClearColor");
    g.Clear = load<decltype(g.Clear)>("glClear");
    g.Viewport = load<decltype(g.Viewport)>("glViewport");
    g.Enable = load<decltype(g.Enable)>("glEnable");
    g.Disable = load<decltype(g.Disable)>("glDisable");
    g.BlendFunc = load<decltype(g.BlendFunc)>("glBlendFunc");
    g.Scissor = load<decltype(g.Scissor)>("glScissor");
    g.CreateShader = load<decltype(g.CreateShader)>("glCreateShader");
    g.ShaderSource = load<decltype(g.ShaderSource)>("glShaderSource");
    g.CompileShader = load<decltype(g.CompileShader)>("glCompileShader");
    g.GetShaderiv = load<decltype(g.GetShaderiv)>("glGetShaderiv");
    g.GetShaderInfoLog = load<decltype(g.GetShaderInfoLog)>("glGetShaderInfoLog");
    g.DeleteShader = load<decltype(g.DeleteShader)>("glDeleteShader");
    g.CreateProgram = load<decltype(g.CreateProgram)>("glCreateProgram");
    g.AttachShader = load<decltype(g.AttachShader)>("glAttachShader");
    g.BindAttribLocation = load<decltype(g.BindAttribLocation)>("glBindAttribLocation");
    g.LinkProgram = load<decltype(g.LinkProgram)>("glLinkProgram");
    g.GetProgramiv = load<decltype(g.GetProgramiv)>("glGetProgramiv");
    g.GetProgramInfoLog = load<decltype(g.GetProgramInfoLog)>("glGetProgramInfoLog");
    g.DeleteProgram = load<decltype(g.DeleteProgram)>("glDeleteProgram");
    g.UseProgram = load<decltype(g.UseProgram)>("glUseProgram");
    g.GetUniformLocation = load<decltype(g.GetUniformLocation)>("glGetUniformLocation");
    g.Uniform1i = load<decltype(g.Uniform1i)>("glUniform1i");
    g.Uniform2f = load<decltype(g.Uniform2f)>("glUniform2f");
    g.Uniform3f = load<decltype(g.Uniform3f)>("glUniform3f");
    g.Uniform1f = load<decltype(g.Uniform1f)>("glUniform1f");
    g.BlendFuncSeparate = load<decltype(g.BlendFuncSeparate)>("glBlendFuncSeparate");
    g.DepthFunc = load<decltype(g.DepthFunc)>("glDepthFunc");
    g.DepthMask = load<decltype(g.DepthMask)>("glDepthMask");
    g.Finish = load<decltype(g.Finish)>("glFinish");
    g.GenBuffers = load<decltype(g.GenBuffers)>("glGenBuffers");
    g.DeleteBuffers = load<decltype(g.DeleteBuffers)>("glDeleteBuffers");
    g.BindBuffer = load<decltype(g.BindBuffer)>("glBindBuffer");
    g.BufferData = load<decltype(g.BufferData)>("glBufferData");
    g.EnableVertexAttribArray = load<decltype(g.EnableVertexAttribArray)>("glEnableVertexAttribArray");
    g.DisableVertexAttribArray = load<decltype(g.DisableVertexAttribArray)>("glDisableVertexAttribArray");
    g.VertexAttribPointer = load<decltype(g.VertexAttribPointer)>("glVertexAttribPointer");
    g.DrawArrays = load<decltype(g.DrawArrays)>("glDrawArrays");
    g.GenTextures = load<decltype(g.GenTextures)>("glGenTextures");
    g.DeleteTextures = load<decltype(g.DeleteTextures)>("glDeleteTextures");
    g.BindTexture = load<decltype(g.BindTexture)>("glBindTexture");
    g.ActiveTexture = load<decltype(g.ActiveTexture)>("glActiveTexture");
    g.TexImage2D = load<decltype(g.TexImage2D)>("glTexImage2D");
    g.TexSubImage2D = load<decltype(g.TexSubImage2D)>("glTexSubImage2D");
    g.TexParameteri = load<decltype(g.TexParameteri)>("glTexParameteri");
    g.PixelStorei = load<decltype(g.PixelStorei)>("glPixelStorei");
    g.GenFramebuffers = load<decltype(g.GenFramebuffers)>("glGenFramebuffers");
    if (!g.GenFramebuffers) g.GenFramebuffers = load<decltype(g.GenFramebuffers)>("glGenFramebuffersOES");
    g.DeleteFramebuffers = load<decltype(g.DeleteFramebuffers)>("glDeleteFramebuffers");
    if (!g.DeleteFramebuffers) g.DeleteFramebuffers = load<decltype(g.DeleteFramebuffers)>("glDeleteFramebuffersOES");
    g.BindFramebuffer = load<decltype(g.BindFramebuffer)>("glBindFramebuffer");
    if (!g.BindFramebuffer) g.BindFramebuffer = load<decltype(g.BindFramebuffer)>("glBindFramebufferOES");
    g.FramebufferTexture2D = load<decltype(g.FramebufferTexture2D)>("glFramebufferTexture2D");
    if (!g.FramebufferTexture2D) g.FramebufferTexture2D = load<decltype(g.FramebufferTexture2D)>("glFramebufferTexture2DOES");
    g.GenRenderbuffers = load<decltype(g.GenRenderbuffers)>("glGenRenderbuffers");
    if (!g.GenRenderbuffers) g.GenRenderbuffers = load<decltype(g.GenRenderbuffers)>("glGenRenderbuffersOES");
    g.DeleteRenderbuffers = load<decltype(g.DeleteRenderbuffers)>("glDeleteRenderbuffers");
    if (!g.DeleteRenderbuffers) g.DeleteRenderbuffers = load<decltype(g.DeleteRenderbuffers)>("glDeleteRenderbuffersOES");
    g.BindRenderbuffer = load<decltype(g.BindRenderbuffer)>("glBindRenderbuffer");
    if (!g.BindRenderbuffer) g.BindRenderbuffer = load<decltype(g.BindRenderbuffer)>("glBindRenderbufferOES");
    g.RenderbufferStorage = load<decltype(g.RenderbufferStorage)>("glRenderbufferStorage");
    if (!g.RenderbufferStorage) g.RenderbufferStorage = load<decltype(g.RenderbufferStorage)>("glRenderbufferStorageOES");
    g.FramebufferRenderbuffer = load<decltype(g.FramebufferRenderbuffer)>("glFramebufferRenderbuffer");
    if (!g.FramebufferRenderbuffer) g.FramebufferRenderbuffer = load<decltype(g.FramebufferRenderbuffer)>("glFramebufferRenderbufferOES");
    g.CheckFramebufferStatus = load<decltype(g.CheckFramebufferStatus)>("glCheckFramebufferStatus");
    if (!g.CheckFramebufferStatus) g.CheckFramebufferStatus = load<decltype(g.CheckFramebufferStatus)>("glCheckFramebufferStatusOES");
    g.GetIntegerv = load<decltype(g.GetIntegerv)>("glGetIntegerv");
    g.ReadPixels = load<decltype(g.ReadPixels)>("glReadPixels");
    return g.Clear && g.CreateShader && g.DrawArrays && g.TexImage2D && g.GenFramebuffers && g.BindFramebuffer &&
           g.BlendFuncSeparate && g.DepthFunc && g.DepthMask && g.Uniform1f;
}

const char* k_vert =
#if KURVEN_GLES
    "attribute vec2 a_pos;\n"
    "attribute vec2 a_uv;\n"
    "attribute vec4 a_col;\n"
    "uniform vec2 u_screen;\n"
    "uniform float u_z;\n"
    "varying vec2 v_uv;\n"
    "varying vec4 v_col;\n"
    "void main(){\n"
    "  v_uv = a_uv; v_col = a_col;\n"
    "  vec2 ndc = vec2(a_pos.x / u_screen.x * 2.0 - 1.0, 1.0 - a_pos.y / u_screen.y * 2.0);\n"
    "  gl_Position = vec4(ndc, u_z, 1.0);\n"
    "}\n";
#else
    "#version 110\n"
    "attribute vec2 a_pos;\n"
    "attribute vec2 a_uv;\n"
    "attribute vec4 a_col;\n"
    "uniform vec2 u_screen;\n"
    "uniform float u_z;\n"
    "varying vec2 v_uv;\n"
    "varying vec4 v_col;\n"
    "void main(){\n"
    "  v_uv = a_uv; v_col = a_col;\n"
    "  vec2 ndc = vec2(a_pos.x / u_screen.x * 2.0 - 1.0, 1.0 - a_pos.y / u_screen.y * 2.0);\n"
    "  gl_Position = vec4(ndc, u_z, 1.0);\n"
    "}\n";
#endif

// Scene: textured sprites tinted by v_col.rgb and fogged by v_col.a, lights
// (texel alpha glow_alpha) fogged less, as Framebuffer::blit_scaled does;
// solid quads take v_col as is. The output alpha is the texel's, which the
// scene's blending (scene_blend) stores, so the compose can tell the lights.
const char* k_frag =
#if KURVEN_GLES
    "precision mediump float;\n"
    "varying vec2 v_uv;\n"
    "varying vec4 v_col;\n"
    "uniform sampler2D u_tex;\n"
    "uniform int u_use_tex;\n"
    "uniform vec3 u_fog_air;\n"
    "void main(){\n"
    "  if (u_use_tex != 0) {\n"
    "    vec4 t = texture2D(u_tex, v_uv);\n"
    "    if (t.a < 0.01) discard;\n"
    "    vec3 lit = t.rgb * v_col.rgb;\n"
    "    float fa = v_col.a;\n"
    "    if (abs(t.a * 255.0 - 254.0) < 0.5) fa *= 0.18;\n"
    "    gl_FragColor = vec4(mix(lit, u_fog_air, fa), t.a);\n"
    "  } else {\n"
    "    gl_FragColor = v_col;\n"
    "  }\n"
    "}\n";
#else
    "#version 110\n"
    "varying vec2 v_uv;\n"
    "varying vec4 v_col;\n"
    "uniform sampler2D u_tex;\n"
    "uniform int u_use_tex;\n"
    "uniform vec3 u_fog_air;\n"
    "void main(){\n"
    "  if (u_use_tex != 0) {\n"
    "    vec4 t = texture2D(u_tex, v_uv);\n"
    "    if (t.a < 0.01) discard;\n"
    "    vec3 lit = t.rgb * v_col.rgb;\n"
    "    float fa = v_col.a;\n"
    "    if (abs(t.a * 255.0 - 254.0) < 0.5) fa *= 0.18;\n"
    "    gl_FragColor = vec4(mix(lit, u_fog_air, fa), t.a);\n"
    "  } else {\n"
    "    gl_FragColor = v_col;\n"
    "  }\n"
    "}\n";
#endif


// Fullscreen pass: vertex shader for the compose.
const char* k_compose_vert =
#if KURVEN_GLES
    "attribute vec2 a_pos;\n"
    "attribute vec2 a_uv;\n"
    "varying vec2 v_uv;\n"
    "void main(){\n"
    "  v_uv = a_uv;\n"
    "  gl_Position = vec4(a_pos, 0.0, 1.0);\n"
    "}\n";
#else
    "#version 110\n"
    "attribute vec2 a_pos;\n"
    "attribute vec2 a_uv;\n"
    "varying vec2 v_uv;\n"
    "void main(){\n"
    "  v_uv = a_uv;\n"
    "  gl_Position = vec4(a_pos, 0.0, 1.0);\n"
    "}\n";
#endif

// Night composite. The lightmap holds what the software light stack does to
// each pixel, applied in order: alpha is the share of the night colour left,
// RGB the tinted share of the day colour (see k_light_frag). Lights (albedo
// alpha glow_alpha, see k_frag) stay at full day colour, as in
// apply_daylight().
#define KURVEN_COMPOSE_BODY \
    "varying vec2 v_uv;\n" \
    "uniform sampler2D u_albedo;\n" \
    "uniform sampler2D u_light;\n" \
    "uniform vec3 u_day_scale;\n" \
    "void main(){\n" \
    "  vec4 a = texture2D(u_albedo, v_uv);\n" \
    "  if (abs(a.a * 255.0 - 254.0) < 0.5) {\n" \
    "    gl_FragColor = vec4(a.rgb, 1.0);\n" \
    "    return;\n" \
    "  }\n" \
    "  vec4 L = texture2D(u_light, v_uv);\n" \
    "  gl_FragColor = vec4(min(a.rgb * (u_day_scale * L.a + L.rgb), 1.0), 1.0);\n" \
    "}\n"

const char* k_compose_frag =
#if KURVEN_GLES
    "#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
    "precision highp float;\n"
    "#else\n"
    "precision mediump float;\n"
    "#endif\n"
#else
    "#version 110\n"
#endif
    KURVEN_COMPOSE_BODY;

// Lightmap: the software street_lights() / headlight_beam() formulas per
// pixel. u_rows holds per screen row (texel x = row): lane 0 the ground's
// depth, lane 1 the road centre's x, lanes 2..4 the headlight cone's centre,
// half width and strength (24-bit fixed point, see GlesRenderer::upload_rows).
// Lamp quads carry (world offset from the road centre, depth) in a_uv and
// (reach, strength, green tint, blue tint) in a_col.
const char* k_light_vert =
#if !KURVEN_GLES
    "#version 110\n"
#endif
    "attribute vec2 a_pos;\n"
    "attribute vec2 a_uv;\n"
    "attribute vec4 a_col;\n"
    "uniform vec2 u_screen;\n"
    "uniform float u_z;\n"
    "varying vec2 v_lamp;\n"
    "varying vec4 v_par;\n"
    "void main(){\n"
    "  v_lamp = a_uv; v_par = a_col;\n"
    "  vec2 ndc = vec2(a_pos.x / u_screen.x * 2.0 - 1.0, 1.0 - a_pos.y / u_screen.y * 2.0);\n"
    "  gl_Position = vec4(ndc, u_z, 1.0);\n"
    "}\n";

#define KURVEN_LIGHT_BODY \
    "varying vec2 v_lamp;\n" \
    "varying vec4 v_par;\n" \
    "uniform sampler2D u_rows;\n" \
    "uniform vec2 u_screen;\n" \
    "uniform float u_px;\n" \
    "uniform int u_beam;\n" \
    "float row_value(float lane, float row){\n" \
    "  vec3 c = floor(texture2D(u_rows, vec2((row + 0.5) / u_screen.y, (lane + 0.5) / 8.0)).rgb * 255.0 + 0.5);\n" \
    "  return c.r * 65536.0 + c.g * 256.0 + c.b;\n" \
    "}\n" \
    "void main(){\n" \
    "  float row = floor(u_screen.y - gl_FragCoord.y);\n" \
    "  float x = gl_FragCoord.x;\n" \
    "  if (u_beam != 0) {\n" \
    "    float k = row_value(4.0, row) / 8388608.0;\n" \
    "    if (k <= 0.0) discard;\n" \
    "    float mid = row_value(2.0, row) / 256.0 - 32768.0;\n" \
    "    float hw = row_value(3.0, row) / 256.0;\n" \
    "    float across = abs(x - mid) / hw;\n" \
    "    if (across >= 1.0) discard;\n" \
    "    float t = clamp((1.0 - across) / 0.45, 0.0, 1.0);\n" \
    "    float edge = t * t * (3.0 - 2.0 * t) * (0.75 + 0.25 * (1.0 - across * across));\n" \
    "    gl_FragColor = vec4(1.0, 1.0, 1.0, k * edge);\n" \
    "    return;\n" \
    "  }\n" \
    "  float depth = row_value(0.0, row) / 16.0;\n" \
    "  if (depth <= 0.0) discard;\n" \
    "  float dz = depth - v_lamp.y;\n" \
    "  float reach2 = v_par.x * v_par.x;\n" \
    "  if (dz * dz >= reach2) discard;\n" \
    "  float px = u_px / depth;\n" \
    "  float cx = row_value(1.0, row) / 256.0 - 32768.0 + v_lamp.x * px;\n" \
    "  float dx = (x - cx) / px;\n" \
    "  float r2 = (dx * dx + dz * dz) / reach2;\n" \
    "  if (r2 >= 1.0) discard;\n" \
    "  gl_FragColor = vec4(1.0, v_par.z, v_par.w, v_par.y * (1.0 - r2) * (1.0 - r2));\n" \
    "}\n"

const char* k_light_frag =
#if KURVEN_GLES
    "#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
    "precision highp float;\n"
    "#else\n"
    "precision mediump float;\n"
    "#endif\n"
#else
    "#version 110\n"
#endif
    KURVEN_LIGHT_BODY;

// 2D layer (DrawList): texture × vertex colour, straight alpha. a_par holds
// a dither disc (centre, radius + 0.5, threshold): the framebuffer pixels
// inside it whose 4×4 Bayer value is below the threshold, as
// Canvas::dither_disc draws them; a threshold below 0 marks an opaque
// texture (render targets whose alpha is not coverage).
const char* k_ui_vert =
#if !KURVEN_GLES
    "#version 110\n"
#endif
    "attribute vec2 a_pos;\n"
    "attribute vec2 a_uv;\n"
    "attribute vec4 a_col;\n"
    "attribute vec4 a_par;\n"
    "uniform vec2 u_screen;\n"
    "uniform float u_z;\n"
    "varying vec2 v_uv;\n"
    "varying vec4 v_col;\n"
    "varying vec4 v_par;\n"
    "varying vec2 v_pos;\n"
    "void main(){\n"
    "  v_uv = a_uv; v_col = a_col; v_par = a_par; v_pos = a_pos;\n"
    "  vec2 ndc = vec2(a_pos.x / u_screen.x * 2.0 - 1.0, 1.0 - a_pos.y / u_screen.y * 2.0);\n"
    "  gl_Position = vec4(ndc, u_z, 1.0);\n"
    "}\n";

#define KURVEN_UI_BODY \
    "varying vec2 v_uv;\n" \
    "varying vec4 v_col;\n" \
    "varying vec4 v_par;\n" \
    "varying vec2 v_pos;\n" \
    "uniform sampler2D u_tex;\n" \
    "void main(){\n" \
    "  if (v_par.z > 0.0) {\n" \
    "    vec2 p = floor(v_pos);\n" \
    "    vec2 d = p - v_par.xy;\n" \
    "    float r = floor(v_par.z);\n" \
    "    if (dot(d, d) > r * r) discard;\n" \
    "    vec2 q = mod(p, 4.0);\n" \
    "    vec2 lo = mod(q, 2.0);\n" \
    "    vec2 hi = floor(q * 0.5);\n" \
    "    float m = 4.0 * (2.0 * lo.x + 3.0 * lo.y - 4.0 * lo.x * lo.y) + (2.0 * hi.x + 3.0 * hi.y - 4.0 * hi.x * hi.y);\n" \
    "    if (m / 16.0 >= v_par.w) discard;\n" \
    "    gl_FragColor = v_col;\n" \
    "    return;\n" \
    "  }\n" \
    "  vec4 c = texture2D(u_tex, v_uv) * v_col;\n" \
    "  if (v_par.w < 0.0) c.a = v_col.a;\n" \
    "  if (c.a <= 0.0) discard;\n" \
    "  gl_FragColor = c;\n" \
    "}\n"

const char* k_ui_frag =
#if KURVEN_GLES
    "#ifdef GL_FRAGMENT_PRECISION_HIGH\n"
    "precision highp float;\n"
    "#else\n"
    "precision mediump float;\n"
    "#endif\n"
#else
    "#version 110\n"
#endif
    KURVEN_UI_BODY;

unsigned compile(unsigned type, const char* src) {
    const unsigned s = g.CreateShader(type);
    g.ShaderSource(s, 1, &src, nullptr);
    g.CompileShader(s);
    int ok = 0;
    g.GetShaderiv(s, GL_COMPILE_STATUS_, &ok);
    if (!ok) {
        char log[256];
        g.GetShaderInfoLog(s, sizeof log, nullptr, log);
        std::cerr << "kurvenrausch: gles shader: " << log << "\n";
        g.DeleteShader(s);
        return 0;
    }
    return s;
}

float exp_fog(float distance, float density) {
    return 1.f / std::exp(distance * distance * density);
}

int clip_row(float y) { return pixel_edge(y); }

Color fogged(Color c, Color air, float amount, float daylight) {
    Color f = fogged_color(c, air, amount);
    f.r = static_cast<uint8_t>(std::min(255.f, static_cast<float>(f.r) * daylight + 0.5f));
    f.g = static_cast<uint8_t>(std::min(255.f, static_cast<float>(f.g) * daylight + 0.5f));
    f.b = static_cast<uint8_t>(std::min(255.f, static_cast<float>(f.b) * daylight + 0.5f));
    return f;
}

void gpu_finish() {
    if (g.Finish) g.Finish();
}

// Program from two shader sources, attributes a_pos / a_uv / a_col at 0 / 1 / 2.
unsigned link(const char* vert, const char* frag, const char* name) {
    const unsigned vs = compile(GL_VERTEX_SHADER_, vert);
    const unsigned fs = compile(GL_FRAGMENT_SHADER_, frag);
    if (!vs || !fs) {
        if (vs) g.DeleteShader(vs);
        if (fs) g.DeleteShader(fs);
        return 0;
    }
    unsigned prog = g.CreateProgram();
    g.AttachShader(prog, vs);
    g.AttachShader(prog, fs);
    g.BindAttribLocation(prog, 0, "a_pos");
    g.BindAttribLocation(prog, 1, "a_uv");
    g.BindAttribLocation(prog, 2, "a_col");
    g.BindAttribLocation(prog, 3, "a_par");
    g.LinkProgram(prog);
    g.DeleteShader(vs);
    g.DeleteShader(fs);
    int ok = 0;
    g.GetProgramiv(prog, GL_LINK_STATUS_, &ok);
    if (!ok) {
        char log[256];
        g.GetProgramInfoLog(prog, sizeof log, nullptr, log);
        std::cerr << "kurvenrausch: gles " << name << " link: " << log << "\n";
        g.DeleteProgram(prog);
        prog = 0;
    }
    return prog;
}

} // namespace

GlesRenderer::~GlesRenderer() { shutdown(); }

void GlesRenderer::invalidate() {
    // Context is gone: do not call glDelete*. Zero handles so init() rebuilds.
    program_ = 0;
    vbo_ = 0;
    fbo_ = 0;
    color_tex_ = 0;
    depth_rb_ = 0;
    light_fbo_ = 0;
    light_tex_ = 0;
    night_fbo_ = 0;
    night_tex_ = 0;
    rows_tex_ = 0;
    rows_tex_h_ = 0;
    compose_program_ = 0;
    light_program_ = 0;
    ui_program_ = 0;
    font_tex_ = 0;
    present_tex_ = 0;
    fbo_w_ = fbo_h_ = 0;
    tc_->textures.clear();
    // Must clear atlas state — otherwise tc_->atlas_ready stays true with dead GL
    // names after F8/software switch and every sprite becomes a solo texture.
    tc_->atlas_pages.clear();
    tc_->atlas_tex = 0;
    tc_->atlas_w = tc_->atlas_h = 0;
    tc_->atlas_ready = false;
    tc_->white_u = tc_->white_v = 0.f;
    // Force load_gl to re-resolve entry points if needed.
    g = {};
}

void GlesRenderer::shutdown() {
    if (!g.DeleteTextures) {
        program_ = 0;
        vbo_ = 0;
        fbo_ = color_tex_ = depth_rb_ = light_fbo_ = light_tex_ = 0;
        tc_->textures.clear();
        return;
    }
    if (tc_.use_count() == 1) {
        for (auto& [k, entry] : tc_->textures) {
            (void)k;
            if (entry.id && !entry.in_atlas) g.DeleteTextures(1, &entry.id);
        }
        tc_->textures.clear();
        for (unsigned t : tc_->atlas_pages) {
            if (t) g.DeleteTextures(1, &t);
        }
        tc_->atlas_pages.clear();
        tc_->atlas_tex = 0;
        tc_->atlas_ready = false;
    } else {
        tc_ = std::make_shared<TextureCache>(); // the other renderer still uses them
    }
    if (depth_rb_ && g.DeleteRenderbuffers) {
        g.DeleteRenderbuffers(1, &depth_rb_);
        depth_rb_ = 0;
    }
    auto del_tex = [&](unsigned& t) {
        if (t) { g.DeleteTextures(1, &t); t = 0; }
    };
    del_tex(color_tex_);
    del_tex(night_tex_);
    del_tex(light_tex_);
    del_tex(rows_tex_);
    rows_tex_h_ = 0;
    del_tex(font_tex_);
    present_tex_ = 0;
    auto del_fbo = [&](unsigned& f) {
        if (f && g.DeleteFramebuffers) { g.DeleteFramebuffers(1, &f); f = 0; }
    };
    del_fbo(fbo_);
    del_fbo(light_fbo_);
    del_fbo(night_fbo_);
    fbo_w_ = fbo_h_ = 0;
    if (vbo_) {
        g.DeleteBuffers(1, &vbo_);
        vbo_ = 0;
    }
    if (compose_program_) {
        g.DeleteProgram(compose_program_);
        compose_program_ = 0;
    }
    if (ui_program_) {
        g.DeleteProgram(ui_program_);
        ui_program_ = 0;
    }
    if (light_program_) {
        g.DeleteProgram(light_program_);
        light_program_ = 0;
    }
    if (program_) {
        g.DeleteProgram(program_);
        program_ = 0;
    }
}

bool GlesRenderer::init() {
    if (program_) return true;
    if (!load_gl()) {
        std::cerr << "kurvenrausch: gles: missing GL entry points\n";
        return false;
    }
    if (const char* sync = std::getenv("KURVENRAUSCH_GPU_SYNC"); sync && *sync && *sync != '0') {
        frame_stats::set_gpu_sync(gpu_finish);
        std::cout << "kurvenrausch: GPU-sync profiling on (glFinish per frame_stats phase)\n";
    }
    const unsigned vs = compile(GL_VERTEX_SHADER_, k_vert);
    const unsigned fs = compile(GL_FRAGMENT_SHADER_, k_frag);
    if (!vs || !fs) return false;
    program_ = g.CreateProgram();
    g.AttachShader(program_, vs);
    g.AttachShader(program_, fs);
    g.BindAttribLocation(program_, 0, "a_pos");
    g.BindAttribLocation(program_, 1, "a_uv");
    g.BindAttribLocation(program_, 2, "a_col");
    g.LinkProgram(program_);
    g.DeleteShader(vs);
    g.DeleteShader(fs);
    int ok = 0;
    g.GetProgramiv(program_, GL_LINK_STATUS_, &ok);
    if (!ok) {
        char log[256];
        g.GetProgramInfoLog(program_, sizeof log, nullptr, log);
        std::cerr << "kurvenrausch: gles link: " << log << "\n";
        g.DeleteProgram(program_);
        program_ = 0;
        return false;
    }
    u_screen_ = g.GetUniformLocation(program_, "u_screen");
    u_use_tex_ = g.GetUniformLocation(program_, "u_use_tex");
    u_tex_ = g.GetUniformLocation(program_, "u_tex");
    u_fog_air_ = g.GetUniformLocation(program_, "u_fog_air");

    u_z_ = g.GetUniformLocation(program_, "u_z");

    compose_program_ = link(k_compose_vert, k_compose_frag, "compose");
    if (!compose_program_) return false;
    u_albedo_ = g.GetUniformLocation(compose_program_, "u_albedo");
    u_light_ = g.GetUniformLocation(compose_program_, "u_light");
    u_day_scale_ = g.GetUniformLocation(compose_program_, "u_day_scale");

    light_program_ = link(k_light_vert, k_light_frag, "light");
    if (!light_program_) return false;
    u_light_screen_ = g.GetUniformLocation(light_program_, "u_screen");
    u_light_z_ = g.GetUniformLocation(light_program_, "u_z");
    u_light_rows_ = g.GetUniformLocation(light_program_, "u_rows");
    u_light_px_ = g.GetUniformLocation(light_program_, "u_px");
    u_light_beam_ = g.GetUniformLocation(light_program_, "u_beam");

    ui_program_ = link(k_ui_vert, k_ui_frag, "ui");
    if (!ui_program_) return false;
    u_ui_screen_ = g.GetUniformLocation(ui_program_, "u_screen");
    u_ui_z_ = g.GetUniformLocation(ui_program_, "u_z");
    u_ui_tex_ = g.GetUniformLocation(ui_program_, "u_tex");

    g.GenBuffers(1, &vbo_);
    return true;
}

void GlesRenderer::set_size(int width, int height) {
    width_ = std::max(1, width);
    height_ = std::max(1, height);
}

void GlesRenderer::clear_batch() {
    solid_.clear();
    textured_.clear();
    active_tex_ = 0;
}

void GlesRenderer::set_draw_clip(int x0, int y0, int x1, int y1) {
    draw_clip_x0_ = x0;
    draw_clip_y0_ = y0;
    draw_clip_x1_ = x1;
    draw_clip_y1_ = y1;
    draw_clip_ = true;
}

void GlesRenderer::clear_draw_clip() { draw_clip_ = false; }

void GlesRenderer::push_trap(float y0, float x0l, float x0r, float y1, float x1l, float x1r, Color c) {
    if (draw_clip_) {
        const float cy0 = static_cast<float>(draw_clip_y0_);
        const float cy1 = static_cast<float>(draw_clip_y1_);
        const float cx0 = static_cast<float>(draw_clip_x0_);
        const float cx1 = static_cast<float>(draw_clip_x1_);
        // Order so ya <= yb and edges (x0*, x1*) match that order.
        float ya = y0, yb = y1, xl0 = x0l, xr0 = x0r, xl1 = x1l, xr1 = x1r;
        if (ya > yb) {
            std::swap(ya, yb);
            std::swap(xl0, xl1);
            std::swap(xr0, xr1);
        }
        if (yb <= cy0 || ya >= cy1) return;
        auto at_y = [&](float y, float& xl, float& xr) {
            const float dy = yb - ya;
            if (std::abs(dy) < 1e-6f) {
                xl = xl0;
                xr = xr0;
                return;
            }
            const float t = (y - ya) / dy;
            xl = xl0 + (xl1 - xl0) * t;
            xr = xr0 + (xr1 - xr0) * t;
        };
        if (ya < cy0) {
            at_y(cy0, xl0, xr0);
            ya = cy0;
        }
        if (yb > cy1) {
            at_y(cy1, xl1, xr1);
            yb = cy1;
        }
        if (!(yb > ya)) return;
        const float xmin = std::min(std::min(xl0, xr0), std::min(xl1, xr1));
        const float xmax = std::max(std::max(xl0, xr0), std::max(xl1, xr1));
        if (xmax <= cx0 || xmin >= cx1) return;
        y0 = ya;
        y1 = yb;
        x0l = xl0;
        x0r = xr0;
        x1l = xl1;
        x1r = xr1;
    }
    const float r = c.r / 255.f, gch = c.g / 255.f, b = c.b / 255.f, a = c.a / 255.f;
    const Vertex verts[6] = {
        {x0l, y0, 0, 0, r, gch, b, a}, {x0r, y0, 0, 0, r, gch, b, a}, {x1l, y1, 0, 0, r, gch, b, a},
        {x0r, y0, 0, 0, r, gch, b, a}, {x1r, y1, 0, 0, r, gch, b, a}, {x1l, y1, 0, 0, r, gch, b, a},
    };
    solid_.insert(solid_.end(), verts, verts + 6);
}

void GlesRenderer::push_trap_vcol(float y0, float x0l, float x0r, float y1, float x1l, float x1r, Color c0, Color c1) {
    // Reuse solid trap clip by averaging colours if clipped away is rare for backdrop.
    if (draw_clip_) {
        const float cy0 = static_cast<float>(draw_clip_y0_), cy1 = static_cast<float>(draw_clip_y1_);
        float ya = std::min(y0, y1), yb = std::max(y0, y1);
        if (yb <= cy0 || ya >= cy1) return;
    }
    const float r0 = c0.r / 255.f, g0 = c0.g / 255.f, b0 = c0.b / 255.f, a0 = c0.a / 255.f;
    const float r1 = c1.r / 255.f, g1 = c1.g / 255.f, b1 = c1.b / 255.f, a1 = c1.a / 255.f;
    const Vertex verts[6] = {
        {x0l, y0, 0, 0, r0, g0, b0, a0}, {x0r, y0, 0, 0, r0, g0, b0, a0}, {x1l, y1, 0, 0, r1, g1, b1, a1},
        {x0r, y0, 0, 0, r0, g0, b0, a0}, {x1r, y1, 0, 0, r1, g1, b1, a1}, {x1l, y1, 0, 0, r1, g1, b1, a1},
    };
    solid_.insert(solid_.end(), verts, verts + 6);
}

// General solid quad (two triangles). Vertices in order around the perimeter.
void GlesRenderer::push_solid_quad(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3,
                                   Color c) {
    push_solid_quad_vcol(x0, y0, x1, y1, x2, y2, x3, y3, c, c, c, c);
}

// General solid quad with a colour per vertex (order matches push_solid_quad).
void GlesRenderer::push_solid_quad_vcol(float x0, float y0, float x1, float y1, float x2, float y2, float x3,
                                        float y3, Color c0, Color c1, Color c2, Color c3) {
    if (draw_clip_) {
        const float cy0 = static_cast<float>(draw_clip_y0_);
        const float cy1 = static_cast<float>(draw_clip_y1_);
        const float cx0 = static_cast<float>(draw_clip_x0_);
        const float cx1 = static_cast<float>(draw_clip_x1_);
        const float ymin = std::min(std::min(y0, y1), std::min(y2, y3));
        const float ymax = std::max(std::max(y0, y1), std::max(y2, y3));
        const float xmin = std::min(std::min(x0, x1), std::min(x2, x3));
        const float xmax = std::max(std::max(x0, x1), std::max(x2, x3));
        if (ymax <= cy0 || ymin >= cy1 || xmax <= cx0 || xmin >= cx1) return;
    }
    auto v = [](float x, float y, Color c) -> Vertex {
        return {x, y, 0, 0, c.r / 255.f, c.g / 255.f, c.b / 255.f, c.a / 255.f};
    };
    const Vertex verts[6] = {
        v(x0, y0, c0), v(x1, y1, c1), v(x2, y2, c2),
        v(x0, y0, c0), v(x2, y2, c2), v(x3, y3, c3),
    };
    solid_.insert(solid_.end(), verts, verts + 6);
}


void GlesRenderer::push_tint_quad(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3,
                                  Color c) {
    if (!tc_->atlas_tex) {
        push_solid_quad(x0, y0, x1, y1, x2, y2, x3, y3, c);
        return;
    }
    if (draw_clip_) {
        const float cy0 = static_cast<float>(draw_clip_y0_);
        const float cy1 = static_cast<float>(draw_clip_y1_);
        const float cx0 = static_cast<float>(draw_clip_x0_);
        const float cx1 = static_cast<float>(draw_clip_x1_);
        const float ymin = std::min(std::min(y0, y1), std::min(y2, y3));
        const float ymax = std::max(std::max(y0, y1), std::max(y2, y3));
        const float xmin = std::min(std::min(x0, x1), std::min(x2, x3));
        const float xmax = std::max(std::max(x0, x1), std::max(x2, x3));
        if (ymax <= cy0 || ymin >= cy1 || xmax <= cx0 || xmin >= cx1) return;
    }
    set_textured(tc_->atlas_tex);
    const float r = c.r / 255.f, gch = c.g / 255.f, b = c.b / 255.f, a = c.a / 255.f;
    const float u = tc_->white_u, v = tc_->white_v;
    const Vertex verts[6] = {
        {x0, y0, u, v, r, gch, b, a}, {x1, y1, u, v, r, gch, b, a}, {x2, y2, u, v, r, gch, b, a},
        {x0, y0, u, v, r, gch, b, a}, {x2, y2, u, v, r, gch, b, a}, {x3, y3, u, v, r, gch, b, a},
    };
    textured_.insert(textured_.end(), verts, verts + 6);
}

void GlesRenderer::push_tex_quad(float x0, float y0, float u0, float v0, float x1, float y1, float u1,
                                    float v1, float x2, float y2, float u2, float v2, float x3, float y3, float u3,
                                    float v3, Color c) {
    if (draw_clip_) {
        const float cy0 = static_cast<float>(draw_clip_y0_);
        const float cy1 = static_cast<float>(draw_clip_y1_);
        const float cx0 = static_cast<float>(draw_clip_x0_);
        const float cx1 = static_cast<float>(draw_clip_x1_);
        const float ymin = std::min(std::min(y0, y1), std::min(y2, y3));
        const float ymax = std::max(std::max(y0, y1), std::max(y2, y3));
        const float xmin = std::min(std::min(x0, x1), std::min(x2, x3));
        const float xmax = std::max(std::max(x0, x1), std::max(x2, x3));
        if (ymax <= cy0 || ymin >= cy1 || xmax <= cx0 || xmin >= cx1) return;
    }
    const float r = c.r / 255.f, gch = c.g / 255.f, b = c.b / 255.f, a = c.a / 255.f;
    const Vertex verts[6] = {
        {x0, y0, u0, v0, r, gch, b, a}, {x1, y1, u1, v1, r, gch, b, a}, {x2, y2, u2, v2, r, gch, b, a},
        {x0, y0, u0, v0, r, gch, b, a}, {x2, y2, u2, v2, r, gch, b, a}, {x3, y3, u3, v3, r, gch, b, a},
    };
    textured_.insert(textured_.end(), verts, verts + 6);
}

void GlesRenderer::push_quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, Color c,
                             bool flip) {
    if (flip) std::swap(u0, u1);
    if (draw_clip_ && w > 0.f && h > 0.f) {
        const float cx0 = static_cast<float>(draw_clip_x0_);
        const float cy0 = static_cast<float>(draw_clip_y0_);
        const float cx1 = static_cast<float>(draw_clip_x1_);
        const float cy1 = static_cast<float>(draw_clip_y1_);
        float x0 = x, y0 = y, x1 = x + w, y1 = y + h;
        if (x1 <= cx0 || x0 >= cx1 || y1 <= cy0 || y0 >= cy1) return;
        // Clip dest rect and remap UVs so partial occlusion stays correct.
        const float uw = u1 - u0, vh = v1 - v0;
        if (x0 < cx0) {
            u0 += uw * (cx0 - x0) / w;
            x0 = cx0;
        }
        if (x1 > cx1) {
            u1 -= uw * (x1 - cx1) / w;
            x1 = cx1;
        }
        if (y0 < cy0) {
            v0 += vh * (cy0 - y0) / h;
            y0 = cy0;
        }
        if (y1 > cy1) {
            v1 -= vh * (y1 - cy1) / h;
            y1 = cy1;
        }
        if (!(x1 > x0) || !(y1 > y0)) return;
        x = x0;
        y = y0;
        w = x1 - x0;
        h = y1 - y0;
    }
    const float r = c.r / 255.f, gch = c.g / 255.f, b = c.b / 255.f, a = c.a / 255.f;
    const float x1 = x + w, y1 = y + h;
    const Vertex verts[6] = {
        {x, y, u0, v0, r, gch, b, a}, {x1, y, u1, v0, r, gch, b, a}, {x, y1, u0, v1, r, gch, b, a},
        {x1, y, u1, v0, r, gch, b, a}, {x1, y1, u1, v1, r, gch, b, a}, {x, y1, u0, v1, r, gch, b, a},
    };
    textured_.insert(textured_.end(), verts, verts + 6);
}

// Axis-aligned rect rotated about its centre (matches Framebuffer::blit_rotated).
void GlesRenderer::push_quad_rotated(float cx, float cy, float w, float h, float angle, float u0, float v0, float u1,
                                     float v1, Color c) {
    const float r = c.r / 255.f, gch = c.g / 255.f, b = c.b / 255.f, a = c.a / 255.f;
    const float cos_a = std::cos(angle), sin_a = std::sin(angle);
    const float hw = w * 0.5f, hh = h * 0.5f;
    auto corner = [&](float lx, float ly, float u, float v) -> Vertex {
        return {cx + lx * cos_a - ly * sin_a, cy + lx * sin_a + ly * cos_a, u, v, r, gch, b, a};
    };
    // Local corners: TL TR BL BR (y down, same as screen).
    const Vertex tl = corner(-hw, -hh, u0, v0);
    const Vertex tr = corner(hw, -hh, u1, v0);
    const Vertex bl = corner(-hw, hh, u0, v1);
    const Vertex br = corner(hw, hh, u1, v1);
    const Vertex verts[6] = {tl, tr, bl, tr, br, bl};
    textured_.insert(textured_.end(), verts, verts + 6);
}

// Screen area of a triangle list (pixels drawn, before depth test or discard).
template <typename V>
double triangle_area(const std::vector<V>& tris) {
    double area = 0.0;
    for (size_t i = 0; i + 2 < tris.size(); i += 3) {
        const V &a = tris[i], &b = tris[i + 1], &c = tris[i + 2];
        area += std::abs(static_cast<double>((b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y)));
    }
    return 0.5 * area;
}

double GlesRenderer::covered(const std::vector<Vertex>& tris) { return triangle_area(tris); }

void GlesRenderer::ensure_font_tex() {
    if (font_tex_ || !g.GenTextures) return;
    const Bitmap atlas = font_atlas::make();
    std::vector<uint8_t> rgba(atlas.px.size() * 4);
    for (size_t i = 0; i < atlas.px.size(); ++i) {
        const uint32_t p = atlas.px[i];
        rgba[i * 4 + 0] = static_cast<uint8_t>(p >> 16);
        rgba[i * 4 + 1] = static_cast<uint8_t>(p >> 8);
        rgba[i * 4 + 2] = static_cast<uint8_t>(p);
        rgba[i * 4 + 3] = static_cast<uint8_t>(p >> 24);
    }
    g.GenTextures(1, &font_tex_);
    g.BindTexture(GL_TEXTURE_2D_, font_tex_);
    g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_MIN_FILTER_, GL_NEAREST_);
    g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_MAG_FILTER_, GL_NEAREST_);
    g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_WRAP_S_, GL_CLAMP_TO_EDGE_);
    g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_WRAP_T_, GL_CLAMP_TO_EDGE_);
    g.PixelStorei(0x0CF5 /* GL_UNPACK_ALIGNMENT */, 1);
    g.TexImage2D(GL_TEXTURE_2D_, 0, static_cast<int>(GL_RGBA_), atlas.w, atlas.h, 0, GL_RGBA_, GL_UNSIGNED_BYTE_,
                 rgba.data());
}

void GlesRenderer::draw_list(const DrawList& list, int layer, float z, bool scene) {
    if (list.empty() || !ui_program_) return;
    ensure_font_tex();
    g.UseProgram(ui_program_);
    g.Uniform2f(u_ui_screen_, static_cast<float>(list.width()), static_cast<float>(list.height()));
    g.Uniform1f(u_ui_z_, z);
    g.Uniform1i(u_ui_tex_, 0);
    g.ActiveTexture(GL_TEXTURE0_);
    if (scene) {
        scene_blend();
    } else {
        g.Enable(GL_BLEND_);
        g.BlendFunc(GL_SRC_ALPHA_, GL_ONE_MINUS_SRC_ALPHA_);
    }
    unsigned bound = 0;
    auto flush = [&] {
        if (ui_batch_.empty()) return;
        g.BindTexture(GL_TEXTURE_2D_, bound);
        g.BindBuffer(GL_ARRAY_BUFFER_, vbo_);
        g.BufferData(GL_ARRAY_BUFFER_, static_cast<std::ptrdiff_t>(ui_batch_.size() * sizeof(DrawList::Vertex)),
                     ui_batch_.data(), GL_DYNAMIC_DRAW_);
        const int stride = static_cast<int>(sizeof(DrawList::Vertex));
        for (unsigned i = 0; i < 4; ++i) g.EnableVertexAttribArray(i);
        g.VertexAttribPointer(0, 2, GL_FLOAT_, GL_FALSE_, stride, reinterpret_cast<void*>(0));
        g.VertexAttribPointer(1, 2, GL_FLOAT_, GL_FALSE_, stride, reinterpret_cast<void*>(sizeof(float) * 2));
        g.VertexAttribPointer(2, 4, GL_FLOAT_, GL_FALSE_, stride, reinterpret_cast<void*>(sizeof(float) * 4));
        g.VertexAttribPointer(3, 4, GL_FLOAT_, GL_FALSE_, stride, reinterpret_cast<void*>(sizeof(float) * 8));
        const int n = static_cast<int>(ui_batch_.size());
        g.DrawArrays(GL_TRIANGLES_, 0, n);
        g.DisableVertexAttribArray(3);
        frame_stats::add_draw(n, true);
        frame_stats::add_fill(triangle_area(ui_batch_));
        ui_batch_.clear();
    };
    const std::vector<DrawList::Vertex>& verts = list.vertices();
    for (const DrawList::Run& run : list.runs()) {
        if (run.layer != layer || run.count == 0) continue;
        unsigned tex = 0;
        float ou = 0.f, ov = 0.f, su = 1.f, sv = 1.f;
        bool opaque = false;
        switch (run.source) {
            case DrawList::Source::Font:
                tex = font_tex_;
                su = 1.f / static_cast<float>(font_atlas::width);
                sv = 1.f / static_cast<float>(font_atlas::height);
                break;
            case DrawList::Source::Bitmap: {
                const TexRef t = texture_for(*run.bitmap, run.dynamic);
                tex = t.id;
                ou = t.u0;
                ov = t.v0;
                su = (t.u1 - t.u0) / static_cast<float>(run.bitmap->w);
                sv = (t.v1 - t.v0) / static_cast<float>(run.bitmap->h);
                break;
            }
            case DrawList::Source::Texture:
                tex = run.texture;
                opaque = true;
                break;
        }
        if (!tex) continue;
        if (tex != bound) {
            flush();
            bound = tex;
        }
        for (size_t i = run.first; i < run.first + run.count; ++i) {
            DrawList::Vertex v = verts[i];
            v.u = ou + v.u * su;
            v.v = ov + v.v * sv;
            if (opaque) v.threshold = -1.f;
            ui_batch_.push_back(v);
        }
    }
    flush();
}

void GlesRenderer::flush_solid() {
    if (solid_.empty()) return;
    // Solids that must sit on top of earlier sprites need those drawn first
    // (near rails after far trees in the far→near walk).
    flush_textured();
    g.Uniform1i(u_use_tex_, 0);
    g.BindBuffer(GL_ARRAY_BUFFER_, vbo_);
    g.BufferData(GL_ARRAY_BUFFER_, static_cast<std::ptrdiff_t>(solid_.size() * sizeof(Vertex)), solid_.data(),
                 GL_DYNAMIC_DRAW_);
    g.EnableVertexAttribArray(0);
    g.EnableVertexAttribArray(1);
    g.EnableVertexAttribArray(2);
    const int stride = static_cast<int>(sizeof(Vertex));
    g.VertexAttribPointer(0, 2, GL_FLOAT_, GL_FALSE_, stride, reinterpret_cast<void*>(0));
    g.VertexAttribPointer(1, 2, GL_FLOAT_, GL_FALSE_, stride, reinterpret_cast<void*>(sizeof(float) * 2));
    g.VertexAttribPointer(2, 4, GL_FLOAT_, GL_FALSE_, stride, reinterpret_cast<void*>(sizeof(float) * 4));
    const int n = static_cast<int>(solid_.size());
    g.DrawArrays(GL_TRIANGLES_, 0, n);
    frame_stats::add_draw(n, false);
    frame_stats::add_fill(covered(solid_));
    solid_.clear();
}

void GlesRenderer::flush_textured() {
    if (textured_.empty() || !active_tex_) {
        textured_.clear();
        return;
    }
    g.Uniform1i(u_use_tex_, 1);
    g.ActiveTexture(GL_TEXTURE0_);
    g.BindTexture(GL_TEXTURE_2D_, active_tex_);
    g.Uniform1i(u_tex_, 0);
    g.BindBuffer(GL_ARRAY_BUFFER_, vbo_);
    g.BufferData(GL_ARRAY_BUFFER_, static_cast<std::ptrdiff_t>(textured_.size() * sizeof(Vertex)), textured_.data(),
                 GL_DYNAMIC_DRAW_);
    g.EnableVertexAttribArray(0);
    g.EnableVertexAttribArray(1);
    g.EnableVertexAttribArray(2);
    const int stride = static_cast<int>(sizeof(Vertex));
    g.VertexAttribPointer(0, 2, GL_FLOAT_, GL_FALSE_, stride, reinterpret_cast<void*>(0));
    g.VertexAttribPointer(1, 2, GL_FLOAT_, GL_FALSE_, stride, reinterpret_cast<void*>(sizeof(float) * 2));
    g.VertexAttribPointer(2, 4, GL_FLOAT_, GL_FALSE_, stride, reinterpret_cast<void*>(sizeof(float) * 4));
    const int n = static_cast<int>(textured_.size());
    g.DrawArrays(GL_TRIANGLES_, 0, n);
    frame_stats::add_draw(n, true);
    frame_stats::add_fill(covered(textured_));
    textured_.clear();
}

void GlesRenderer::set_textured(unsigned tex) {
    if (!tex) return;
    if (tex != active_tex_ && !textured_.empty()) flush_textured();
    active_tex_ = tex;
}

GlesRenderer::TexRef GlesRenderer::texture_for(const Bitmap& bmp, bool dynamic) {
    TexRef none{};
    if (bmp.w <= 0 || bmp.h <= 0 || bmp.px.empty() || !g.GenTextures) return none;
    const uint32_t* key = bmp.px.data();

    auto upload_rgba = [&](unsigned tex, int dst_x, int dst_y, bool allocate_full, int full_w, int full_h) {
        std::vector<uint8_t> rgba(static_cast<size_t>(bmp.w) * static_cast<size_t>(bmp.h) * 4);
        for (size_t i = 0; i < bmp.px.size(); ++i) {
            const uint32_t p = bmp.px[i];
            rgba[i * 4 + 0] = static_cast<uint8_t>((p >> 16) & 0xff);
            rgba[i * 4 + 1] = static_cast<uint8_t>((p >> 8) & 0xff);
            rgba[i * 4 + 2] = static_cast<uint8_t>(p & 0xff);
            rgba[i * 4 + 3] = static_cast<uint8_t>((p >> 24) & 0xff);
        }
        g.BindTexture(GL_TEXTURE_2D_, tex);
        g.PixelStorei(0x0CF5 /* GL_UNPACK_ALIGNMENT */, 1);
        if (allocate_full) {
            g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_MIN_FILTER_, GL_NEAREST_);
            g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_MAG_FILTER_, GL_NEAREST_);
            g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_WRAP_S_, GL_CLAMP_TO_EDGE_);
            g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_WRAP_T_, GL_CLAMP_TO_EDGE_);
            g.TexImage2D(GL_TEXTURE_2D_, 0, static_cast<int>(GL_RGBA_), full_w, full_h, 0, GL_RGBA_, GL_UNSIGNED_BYTE_,
                         nullptr);
        }
        if (g.TexSubImage2D) {
            g.TexSubImage2D(GL_TEXTURE_2D_, 0, dst_x, dst_y, bmp.w, bmp.h, GL_RGBA_, GL_UNSIGNED_BYTE_, rgba.data());
        } else {
            g.TexImage2D(GL_TEXTURE_2D_, 0, static_cast<int>(GL_RGBA_), bmp.w, bmp.h, 0, GL_RGBA_, GL_UNSIGNED_BYTE_,
                         rgba.data());
        }
    };

    if (auto it = tc_->textures.find(key); it != tc_->textures.end()) {
        CachedTex& entry = it->second;
        if (entry.id && entry.w == bmp.w && entry.h == bmp.h) {
            if (dynamic && !entry.in_atlas) upload_rgba(entry.id, 0, 0, false, bmp.w, bmp.h);
            return TexRef{entry.id, entry.u0, entry.v0, entry.u1, entry.v1};
        }
        if (entry.id && !entry.in_atlas) g.DeleteTextures(1, &entry.id);
        entry = {};
    }

    // Dynamic (player) and late-seen bitmaps: own texture, full UVs.
    unsigned tex = 0;
    g.GenTextures(1, &tex);
    upload_rgba(tex, 0, 0, true, bmp.w, bmp.h);
    tc_->textures[key] = CachedTex{tex, bmp.w, bmp.h, 0.f, 0.f, 1.f, 1.f, false};
    return TexRef{tex, 0.f, 0.f, 1.f, 1.f};
}

void GlesRenderer::ensure_sprite_atlas(const SpriteSheet& sprites) {
    if (tc_->atlas_ready || !g.GenTextures) return;

    // Pack every static bitmap into as many 4096² atlas pages as needed so no
    // car falls back to a solo texture (each solo was a separate draw).
    std::vector<const Bitmap*> bitmaps;
    sprites.append_static_bitmaps(bitmaps);

    std::vector<const Bitmap*> unique;
    unique.reserve(bitmaps.size());
    for (const Bitmap* b : bitmaps) {
        bool seen = false;
        for (const Bitmap* u : unique) {
            if (u->px.data() == b->px.data()) {
                seen = true;
                break;
            }
        }
        if (!seen) unique.push_back(b);
    }

    constexpr int pad = 1;
    constexpr int atlas_limit = 4096;
    auto pot = [](int v) {
        constexpr int limit = 4096;
        int p = 64;
        while (p < v && p < limit) p *= 2;
        return std::min(p, limit);
    };

    struct Place {
        const Bitmap* b;
        int x, y;
        int page;
    };
    std::vector<Place> places;
    places.reserve(unique.size());

    // Greedy multi-page shelf pack. Scenery is first in unique (append order).
    int page = 0;
    int shelf_x = pad, shelf_y = pad, shelf_h = 0;
    int page_max_w = 64, page_max_h = 64;
    int global_max_w = 64, global_max_h = 64;
    auto new_page = [&]() {
        page += 1;
        shelf_x = pad;
        shelf_y = pad;
        shelf_h = 0;
        page_max_w = 64;
        page_max_h = 64;
    };
    for (const Bitmap* b : unique) {
        if (b->w + 2 * pad > atlas_limit || b->h + 2 * pad > atlas_limit) {
            // Larger than a full page — leave as solo (rare).
            continue;
        }
        if (shelf_x + b->w + pad > atlas_limit) {
            shelf_x = pad;
            shelf_y += shelf_h + pad;
            shelf_h = 0;
        }
        if (shelf_y + b->h + pad > atlas_limit) {
            new_page();
            // After new page, still place this bitmap.
            if (shelf_x + b->w + pad > atlas_limit) {
                shelf_x = pad;
                shelf_y += shelf_h + pad;
                shelf_h = 0;
            }
        }
        places.push_back({b, shelf_x, shelf_y, page});
        shelf_x += b->w + pad;
        shelf_h = std::max(shelf_h, b->h);
        page_max_w = std::max(page_max_w, shelf_x);
        page_max_h = std::max(page_max_h, shelf_y + b->h + pad);
        global_max_w = std::max(global_max_w, page_max_w);
        global_max_h = std::max(global_max_h, page_max_h);
    }

    const int n_pages = places.empty() ? 0 : places.back().page + 1;
    if (n_pages <= 0) {
        tc_->atlas_ready = true;
        return;
    }
    // Uniform page size (simplest UVs); all pages share tc_->atlas_w/tc_->atlas_h.
    tc_->atlas_w = pot(std::max(global_max_w, 64));
    tc_->atlas_h = pot(std::max(global_max_h, 64));

    tc_->atlas_pages.assign(static_cast<size_t>(n_pages), 0u);
    for (int p = 0; p < n_pages; ++p) {
        unsigned tex = 0;
        g.GenTextures(1, &tex);
        g.BindTexture(GL_TEXTURE_2D_, tex);
        g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_MIN_FILTER_, GL_NEAREST_);
        g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_MAG_FILTER_, GL_NEAREST_);
        g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_WRAP_S_, GL_CLAMP_TO_EDGE_);
        g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_WRAP_T_, GL_CLAMP_TO_EDGE_);
        g.TexImage2D(GL_TEXTURE_2D_, 0, static_cast<int>(GL_RGBA_), tc_->atlas_w, tc_->atlas_h, 0, GL_RGBA_,
                     GL_UNSIGNED_BYTE_, nullptr);
        tc_->atlas_pages[static_cast<size_t>(p)] = tex;
    }
    tc_->atlas_tex = tc_->atlas_pages[0];
    // White tint texel on page 0 only (rails/tunnel push_tint_quad).
    {
        const uint8_t white[4] = {255, 255, 255, 255};
        const int wx = tc_->atlas_w - 1, wy = tc_->atlas_h - 1;
        g.BindTexture(GL_TEXTURE_2D_, tc_->atlas_tex);
        if (g.TexSubImage2D)
            g.TexSubImage2D(GL_TEXTURE_2D_, 0, wx, wy, 1, 1, GL_RGBA_, GL_UNSIGNED_BYTE_, white);
        tc_->white_u = (static_cast<float>(wx) + 0.5f) / static_cast<float>(tc_->atlas_w);
        tc_->white_v = (static_cast<float>(wy) + 0.5f) / static_cast<float>(tc_->atlas_h);
    }
    g.PixelStorei(0x0CF5 /* GL_UNPACK_ALIGNMENT */, 1);

    for (const Place& pl : places) {
        const Bitmap& bmp = *pl.b;
        const unsigned tex = tc_->atlas_pages[static_cast<size_t>(pl.page)];
        std::vector<uint8_t> rgba(static_cast<size_t>(bmp.w) * static_cast<size_t>(bmp.h) * 4);
        for (size_t i = 0; i < bmp.px.size(); ++i) {
            const uint32_t p = bmp.px[i];
            rgba[i * 4 + 0] = static_cast<uint8_t>((p >> 16) & 0xff);
            rgba[i * 4 + 1] = static_cast<uint8_t>((p >> 8) & 0xff);
            rgba[i * 4 + 2] = static_cast<uint8_t>(p & 0xff);
            rgba[i * 4 + 3] = static_cast<uint8_t>((p >> 24) & 0xff);
        }
        g.BindTexture(GL_TEXTURE_2D_, tex);
        if (g.TexSubImage2D) {
            g.TexSubImage2D(GL_TEXTURE_2D_, 0, pl.x, pl.y, bmp.w, bmp.h, GL_RGBA_, GL_UNSIGNED_BYTE_, rgba.data());
        }
        const float u0 = static_cast<float>(pl.x) / static_cast<float>(tc_->atlas_w);
        const float v0 = static_cast<float>(pl.y) / static_cast<float>(tc_->atlas_h);
        const float u1 = static_cast<float>(pl.x + bmp.w) / static_cast<float>(tc_->atlas_w);
        const float v1 = static_cast<float>(pl.y + bmp.h) / static_cast<float>(tc_->atlas_h);
        tc_->textures[bmp.px.data()] = CachedTex{tex, bmp.w, bmp.h, u0, v0, u1, v1, true};
    }
    if (n_pages > 1) {
        std::cerr << "kurvenrausch: sprite atlas " << n_pages << " pages (" << tc_->atlas_w << "x" << tc_->atlas_h
                  << "), " << places.size() << " sprites\n";
    }
    tc_->atlas_ready = true;
}

void GlesRenderer::project_point(ScreenPoint& p, float world_x, float world_y, float world_z, float cam_x, float cam_y,
                                 float cam_z, float depth, int direction, int screen_w, float x_scale, float horizon,
                                 float y_scale, float road_width) const {
    p.cam_z = (world_z - cam_z) * static_cast<float>(direction);
    p.scale = depth / p.cam_z;
    p.x = static_cast<float>(screen_w) / 2.f + p.scale * (world_x - cam_x) * x_scale;
    p.y = horizon - p.scale * (world_y - cam_y) * y_scale;
    p.w = p.scale * road_width * x_scale;
}


void GlesRenderer::draw_backdrop(const RoadTheme& theme, const Background* backdrop, float hour, float horizon) {
    // Extreme fog: solid air only (already cleared).
    if (theme.haze >= 0.99f || theme.fog_density >= 80.f) return;
    const float wf = static_cast<float>(width_);
    // Sky gradient: pure sky_top at the zenith; only the horizon end picks up
    // haze (blend toward atmosphere_air). Matches the idea that sky_horizon is
    // already the near-horizon colour, with theme.haze adding extra wash.
    {
        const Color air = atmosphere_air(theme);
        const Color top = theme.sky_top; // no haze at the top
        const Color bot = blend(theme.sky_horizon, air, std::clamp(theme.haze, 0.f, 1.f));
        push_trap_vcol(0.f, 0.f, wf, horizon, 0.f, wf, top, bot);
    }
    if (!backdrop) {
        flush_solid();
        return;
    }
    const float half_w = wf * 0.5f;
    // Mountain / hill ridges as continuous quads with slanted tops.
    // Sample the height profile at a coarse step (≈ width/100 columns) and
    // connect consecutive samples so the silhouette is smooth without one
    // solid quad per screen pixel.
    auto ridge2 = [&](const std::vector<float>& h, float offset, Color lit, Color shade, float scale_mul,
                      float snow_line) {
        if (h.empty()) return;
        const int period = static_cast<int>(h.size());
        // Finer than width/100 so the silhouette and shade stay smooth on HD.
        const int step = std::max(1, width_ / 200);
        const float zoom = backdrop_zoom_;
        auto index_at = [&](int x) {
            if (!backdrop_mirror_ && zoom == 1.f)
                return ((static_cast<int>(std::lround(offset)) + x) % period + period) % period;
            const float fp = static_cast<float>(period);
            const float fx = static_cast<float>(x) + 0.5f;
            float p = backdrop_mirror_ ? offset + fp / 2.f - (fx - half_w) / zoom : offset + fx / zoom;
            p = std::fmod(p, fp);
            if (p < 0.f) p += fp;
            return std::min(period - 1, static_cast<int>(p));
        };
        auto height_at = [&](int x) -> float { return h[static_cast<size_t>(index_at(x))] * scale_mul * zoom; };
        // Raw slope → light, then low-pass so the lit/shade face change is not a hard crease.
        auto slope_light_raw = [&](int x) -> float {
            const int i = index_at(x);
            constexpr int slope_span = 48;
            const float slope = h[static_cast<size_t>((i + slope_span) % period)] -
                                h[static_cast<size_t>((i + period - slope_span) % period)];
            // Gentler gain than software's dithered response (0.04 → 0.028).
            return std::clamp(0.5f - slope * 0.028f, 0.f, 1.f);
        };
        // Neighbour average + reduced mid-tone contrast: softens the central face transition.
        auto slope_light = [&](int x) -> float {
            const int wspan = std::max(step * 2, width_ / 40);
            const float L = (slope_light_raw(x - wspan) + 2.f * slope_light_raw(x) + slope_light_raw(x + wspan)) * 0.25f;
            return 0.5f + (L - 0.5f) * 0.55f;
        };
        // Screen-pixel altitude from the horizon (matches Background::render).
        auto haze_at = [&](float alt_px) {
            return std::max(theme.haze, std::clamp(1.f - alt_px / (14.f * zoom), 0.f, 1.f) * 0.75f);
        };
        const bool do_snow = snow_line < 1.0e8f;
        const float snow_alt = snow_line * zoom; // altitude in screen pixels
        // Soft snow line without Bayer: wider smoothstep for a gentler altitude blend.
        const float soft = std::max(8.f, 12.f * zoom);
        auto smoothstep = [](float e0, float e1, float x) {
            const float t = std::clamp((x - e0) / (e1 - e0), 0.f, 1.f);
            return t * t * (3.f - 2.f * t);
        };
        // Colour at a column edge for a given altitude: continuous lit/shade + snow.
        auto shade_at = [&](float light, float alt_px) {
            Color rock = blend(shade, lit, light);
            if (do_snow) {
                // Continuous snow lit/shade (no hard threshold at 0.45).
                const Color snowc = blend(blend(theme.snow, theme.mountain_shade, 0.5f), theme.snow, light);
                const float snow_amt = smoothstep(snow_alt - soft, snow_alt + soft, alt_px);
                rock = blend(rock, snowc, snow_amt);
            }
            return fogged(rock, fog_air_, haze_at(alt_px), daylight_);
        };
        // Vertical bands so altitude fog and the snow line are accurate under Gouraud.
        constexpr int bands = 10;
        for (int x = 0; x < width_; x += step) {
            const int x_end = std::min(width_, x + step);
            const float h0 = height_at(x);
            const float h1 = height_at(x_end);
            if (h0 < 0.5f && h1 < 0.5f) continue;
            const float x0 = static_cast<float>(x);
            const float x1 = std::min(wf, static_cast<float>(x_end));
            const float top0 = horizon - h0;
            const float top1 = horizon - h1;
            // Per-edge lighting so adjacent strips share the same edge colour (no seams).
            const float light0 = slope_light(x);
            const float light1 = slope_light(x_end);
            for (int b = 0; b < bands; ++b) {
                const float t0 = static_cast<float>(b) / static_cast<float>(bands);
                const float t1 = static_cast<float>(b + 1) / static_cast<float>(bands);
                const float y0a = top0 + (horizon - top0) * t0;
                const float y0b = top0 + (horizon - top0) * t1;
                const float y1a = top1 + (horizon - top1) * t0;
                const float y1b = top1 + (horizon - top1) * t1;
                if (std::max(y0b, y1b) <= std::min(y0a, y1a) + 0.01f) continue;
                const float alt0a = horizon - y0a, alt0b = horizon - y0b;
                const float alt1a = horizon - y1a, alt1b = horizon - y1b;
                const Color c0a = shade_at(light0, alt0a);
                const Color c1a = shade_at(light1, alt1a);
                const Color c1b = shade_at(light1, alt1b);
                const Color c0b = shade_at(light0, alt0b);
                // Top-left, top-right, bottom-right, bottom-left.
                push_solid_quad_vcol(x0, y0a, x1, y1a, x1, y1b, x0, y0b, c0a, c1a, c1b, c0b);
            }
        }
    };

    auto wrap_period = [](float v, float p) {
        v = std::fmod(v, p);
        return v < 0.f ? v + p : v;
    };

    // Stars on the celestial sphere: scroll with road bends (no cloud drift).
    if (theme.stars > 0.02f) {
        uint32_t seed = 0x51a7f00du;
        const float period = Background::sky_layer_period;
        const float offset = backdrop ? backdrop->sky_bend_offset() : 0.f;
        const float zoom = backdrop_zoom_;
        for (int i = 0; i < 280; ++i) {
            seed = seed * 1664525u + 1013904223u;
            const float u = static_cast<float>((seed >> 8) % 10000u) / 10000.f * period;
            seed = seed * 1664525u + 1013904223u;
            const float y = static_cast<float>((seed >> 8) % 1000u) / 1000.f * horizon * 0.9f;
            if (static_cast<float>((seed >> 4) & 0xff) / 255.f > theme.stars) continue;
            const bool bright = (seed >> 28) < 4;
            const Color c = glowing(bright ? Color{0xe8, 0xee, 0xff} : Color{0xb8, 0xc8, 0xff});
            const float x0 = backdrop_mirror_
                                 ? half_w + (wrap_period(offset + period / 2.f - u, period) - period) * zoom
                                 : wrap_period(u - offset, period) * zoom;
            for (float rep : {x0, backdrop_mirror_ ? x0 + period * zoom : x0 - period * zoom}) {
                if (rep < -1.f || rep >= wf + 1.f) continue;
                push_trap(y, rep, rep + 1.f, y + 1.f, rep, rep + 1.f, c);
            }
        }
        flush_solid();
    }

    // Soft filled disc as concentric rings (smooth radial gradient).
    auto disc_soft = [&](float cx, float cy, float radius, Color core, Color edge, int rings) {
        for (int i = rings - 1; i >= 0; --i) {
            const float t0 = static_cast<float>(i) / static_cast<float>(rings);
            const float t1 = static_cast<float>(i + 1) / static_cast<float>(rings);
            const float r_out = radius * t1;
            const Color c = blend(core, edge, (t0 + t1) * 0.5f);
            const int y0 = std::max(0, static_cast<int>(cy - r_out));
            const int y1 = std::min(static_cast<int>(horizon), static_cast<int>(cy + r_out) + 1);
            for (int y = y0; y < y1; ++y) {
                const float dy = (static_cast<float>(y) + 0.5f - cy) / r_out;
                if (dy * dy >= 1.f) continue;
                const float half = r_out * std::sqrt(1.f - dy * dy);
                push_trap(static_cast<float>(y), cx - half, cx + half, static_cast<float>(y + 1), cx - half, cx + half, c);
            }
        }
    };

    const SkyBody sun = sun_position(hour);
    const SkyBody moon = moon_position(hour);
    // Match Background::body_screen placement (0.88 band).
    auto body_xy = [&](const SkyBody& body, float& sx, float& sy) -> bool {
        if (backdrop_mirror_ || body.elevation < -0.08f) return false; // never in the mirror
        const float elev = std::clamp(body.elevation, 0.f, 1.f);
        const float band = horizon * 0.88f;
        sx = half_w + body.azimuth * half_w * 0.88f;
        sy = horizon - elev * band;
        return true;
    };

    float sun_sx = 0.f, sun_sy = 0.f;
    if (theme.sun_amount > 0.02f && body_xy(sun, sun_sx, sun_sy) && sun.elevation > -0.02f) {
        const float low = std::clamp(1.f - sun.elevation, 0.f, 1.f);
        const float radius = 5.f + 4.f * theme.sun_amount + 6.f * low;
        // Core brighter; edge theme.sun — software blends toward white at centre.
        const Color core = blend(theme.sun, Color{255, 255, 255}, 0.35f);
        const Color edge = fogged(theme.sun, fog_air_, theme.haze * 0.1f, daylight_);
        disc_soft(sun_sx, sun_sy, radius, core, edge, 6);
        // Soft glow halo (software dithers; we use low-alpha concentric rings).
        const float glow_r = radius * (1.8f + 0.6f * low);
        const Color glow = blend(theme.sky_horizon, theme.sun, 0.55f);
        Color g = glow;
        g.a = static_cast<uint8_t>(std::min(255.f, (0.25f + 0.2f * low) * theme.sun_amount * 180.f));
        const int y0 = std::max(0, static_cast<int>(sun_sy - glow_r));
        const int y1 = std::min(static_cast<int>(horizon), static_cast<int>(sun_sy + glow_r) + 1);
        for (int y = y0; y < y1; ++y) {
            const float dy = (static_cast<float>(y) + 0.5f - sun_sy) / glow_r;
            if (dy * dy >= 1.f) continue;
            const float half = glow_r * std::sqrt(1.f - dy * dy);
            // Only the ring outside the solid disc.
            const float dy2 = (static_cast<float>(y) + 0.5f - sun_sy) / radius;
            float inner = 0.f;
            if (dy2 * dy2 < 1.f) inner = radius * std::sqrt(1.f - dy2 * dy2);
            if (half <= inner + 0.5f) continue;
            push_trap(static_cast<float>(y), sun_sx - half, sun_sx - inner, static_cast<float>(y + 1), sun_sx - half,
                      sun_sx - inner, g);
            push_trap(static_cast<float>(y), sun_sx + inner, sun_sx + half, static_cast<float>(y + 1), sun_sx + inner,
                      sun_sx + half, g);
        }
        flush_solid();
    }

    float moon_sx = 0.f, moon_sy = 0.f;
    const bool moon_show = body_xy(moon, moon_sx, moon_sy) && moon.elevation > 0.02f &&
                           (theme.stars > 0.05f || sun.elevation < 0.25f);
    if (moon_show) {
        const float radius = 5.5f;
        const Color disc_c = glowing(Color{0xe0, 0xe4, 0xec}), limb = glowing(Color{0xb0, 0xb8, 0xc8});
        // Left-shaded disc: two half soft discs (limb on the left, bright on the right).
        disc_soft(moon_sx - radius * 0.15f, moon_sy, radius * 0.95f, limb, limb, 3);
        disc_soft(moon_sx + radius * 0.1f, moon_sy, radius, disc_c, blend(limb, disc_c, 0.5f), 5);
        if (theme.stars > 0.2f) {
            Color halo{0xc8, 0xd0, 0xe0, 40};
            const float hr = radius * 1.35f;
            const int y0 = std::max(0, static_cast<int>(moon_sy - hr));
            const int y1 = std::min(static_cast<int>(horizon), static_cast<int>(moon_sy + hr) + 1);
            for (int y = y0; y < y1; ++y) {
                const float dy = (static_cast<float>(y) + 0.5f - moon_sy) / hr;
                if (dy * dy >= 1.f) continue;
                const float half = hr * std::sqrt(1.f - dy * dy);
                const float dy2 = (static_cast<float>(y) + 0.5f - moon_sy) / radius;
                float inner = 0.f;
                if (dy2 * dy2 < 1.f) inner = radius * std::sqrt(1.f - dy2 * dy2);
                if (half <= inner + 0.5f) continue;
                push_trap(static_cast<float>(y), moon_sx - half, moon_sx - inner, static_cast<float>(y + 1),
                          moon_sx - half, moon_sx - inner, halo);
                push_trap(static_cast<float>(y), moon_sx + inner, moon_sx + half, static_cast<float>(y + 1),
                          moon_sx + inner, moon_sx + half, halo);
            }
        }
        flush_solid();
    }

    // Clouds
    const float period = Background::sky_layer_period;
    const float offset = backdrop->sky_offset();
    for (const Background::CloudSprite& c : backdrop->cloud_sprites()) {
        if (!c.bitmap || c.bitmap->w <= 0) continue;
        const TexRef tex = texture_for(*c.bitmap);
        if (!tex) continue;
        const float bw = static_cast<float>(c.bitmap->w);
        const float bh = static_cast<float>(c.bitmap->h);
        auto wrap = [](float v, float p) {
            v = std::fmod(v, p);
            return v < 0.f ? v + p : v;
        };
        // Left edge on screen, before and after the wrap of the sky layer.
        const float zoom = backdrop_zoom_;
        const float x = backdrop_mirror_ ? half_w + (wrap(offset + period / 2.f - c.x - bw, period) - period) * zoom
                                         : wrap(c.x - offset, period) * zoom;
        for (float rep : {x, backdrop_mirror_ ? x + period * zoom : x - period * zoom}) {
            if (rep + bw * zoom <= 0.f || rep >= wf) continue;
            // Tint only (software blit_scaled with cloud_tint_amount) — no distance fog.
            Color tint = blend(Color{255, 255, 255}, theme.cloud_tint, theme.cloud_tint_amount);
            tint.a = 0; // fog amount 0
            set_textured(tex.id);
            push_quad(backdrop_mirror_ ? std::floor(rep) : rep, horizon - c.altitude * zoom, bw * zoom, bh * zoom,
                      tex.u0, tex.v0, tex.u1, tex.v1, tint, backdrop_mirror_);
        }
    }
    flush_textured();

    // The ridges last, in front of the stars, sun, moon and clouds (as
    // Background::render draws them).
    ridge2(backdrop->mountains(), backdrop->mountain_offset(), theme.mountain_lit, theme.mountain_shade,
           theme.mountain_scale, theme.snow_line);
    ridge2(backdrop->hills(), backdrop->hill_offset(), theme.hill_lit, theme.hill_shade, theme.hill_scale,
           1.0e9f); // hills never snow
    flush_solid();
}

void GlesRenderer::draw_segment(const Track& track, const Slice& s, const RoadTheme& theme) {
    const ScreenPoint& a = direction_ > 0 ? s.p1 : s.p2;
    const ScreenPoint& b = direction_ > 0 ? s.p2 : s.p1;
    const Segment& seg = track.segment(s.index);
    const float fog_amount = 1.f - s.fog;
    const int near = direction_ > 0 ? s.index : s.index + 1;
    const int band = seg.alt ? 0 : 1;
    const int lanes = std::max(1, theme.lanes);
    const float wf = static_cast<float>(width_);
    auto fogc = [&](Color c) { return fogged(c, fog_air_, fog_amount, daylight_); };

    // Screen y of the strip ends. Software fill_trapezoid forces ≥1 pixel row
    // when the span is sub-pixel; GPU triangle edges can still open a 1px seam
    // between neighbours, so expand by half a pixel and never thinner than 1px.
    float ya = a.y, yb = b.y;
    {
        const float lo = std::min(ya, yb), hi = std::max(ya, yb);
        if (hi - lo < 1.f) {
            const float mid = 0.5f * (ya + yb);
            if (ya >= yb) {
                ya = mid + 0.5f;
                yb = mid - 0.5f;
            } else {
                yb = mid + 0.5f;
                ya = mid - 0.5f;
            }
        } else if (ya > yb) {
            ya += 0.5f;
            yb -= 0.5f;
        } else if (yb > ya) {
            yb += 0.5f;
            ya -= 0.5f;
        }
    }

    const Color wall[2] = {{0x6c, 0x68, 0x62}, {0x60, 0x5c, 0x56}};
    push_trap(yb, 0.f, wf, ya, 0.f, wf, fogc(seg.tunnel ? wall[band] : theme.grass[band]));
    if (seg.tunnel) {
        float ca = a.y - a.scale * tunnel_height * y_scale_, cb = b.y - b.scale * tunnel_height * y_scale_;
        if (std::abs(ca - cb) < 1.f) {
            const float mid = 0.5f * (ca + cb);
            if (ca >= cb) {
                ca = mid + 0.5f;
                cb = mid - 0.5f;
            } else {
                cb = mid + 0.5f;
                ca = mid - 0.5f;
            }
        } else {
            if (ca > cb) {
                ca += 0.5f;
                cb -= 0.5f;
            } else {
                cb += 0.5f;
                ca -= 0.5f;
            }
        }
        push_trap(ca, 0.f, wf, cb, 0.f, wf, fogc(Color{0x34, 0x32, 0x30}));
        // Ceiling lamps every few segments (software uses unfogged warm yellow).
        if (s.index % 6 == 0) {
            const float lw = a.w * 0.08f;
            push_trap(ca, a.x - lw, a.x + lw, std::max(cb, ca + 1.f), b.x - lw, b.x + lw,
                      glowing(Color{0xff, 0xec, 0xb0}));
        }
    }

    // Ground beyond a rail or cliff: sea/valley or rock (mostly hidden by the edge).
    for (int side = -1; side <= 1; side += 2) {
        const Edge kind = side < 0 ? seg.left : seg.right;
        if (kind == Edge::None) continue;
        const float off = kind == Edge::Rail ? rail_offset : cliff_offset;
        const Color c = kind == Edge::Rail ? fogc(theme.beyond[band]) : fogc(theme.rock[0]);
        const float xa = a.x + static_cast<float>(side) * off * a.w;
        const float xb = b.x + static_cast<float>(side) * off * b.w;
        if (side < 0) push_trap(yb, 0.f, xb, ya, 0.f, xa, c);
        else push_trap(yb, xb, wf, ya, xa, wf, c);
    }

    // Tunnel mouth: solid wall around the opening so scenery cannot show past
    // the aperture (way in from outside, way out from inside).
    {
        const int dir = direction_;
        const bool way_out = seg.tunnel && !track.segment(s.index + dir).tunnel;
        const bool way_in = seg.tunnel && !track.segment(s.index - dir).tunnel;
        if (way_out || way_in) {
            const ScreenPoint& mouth = way_out ? b : a;
            const float half = mouth.w * tunnel_half_width; // local road half-width (road_scale)
            const float x0 = mouth.x - half, x1 = mouth.x + half;
            const float ceil_y = mouth.y - mouth.scale * tunnel_height * y_scale_;
            const Color mouth_wall = fogc(Color{0x6c, 0x68, 0x62});
            // Full-height sides and a header above the opening.
            push_trap(ceil_y, 0.f, x0, mouth.y, 0.f, x0, mouth_wall);
            push_trap(ceil_y, x1, wf, mouth.y, x1, wf, mouth_wall);
            push_trap(0.f, 0.f, wf, ceil_y, 0.f, wf, mouth_wall);
        }
    }

    const float oa = track.branch_offset(near), ob = track.branch_offset(near + direction_);
    const bool other_road = !std::isnan(oa) && !std::isnan(ob);
    const float oca = other_road ? a.x + oa * a.w : 0.f, ocb = other_road ? b.x + ob * b.w : 0.f;

    // Forecourt paving with a light kerb at the outer edge (matches software).
    const float court_a = track.forecourt_at(near), court_b = track.forecourt_at(near + direction_);
    if (court_a > 1.f || court_b > 1.f) {
        const float fa = std::max(court_a, 1.f), fb_ = std::max(court_b, 1.f);
        const float side = static_cast<float>(seg.court_side);
        const Color paving = fogc(blend(theme.road[band], Color{0xb4, 0xb0, 0xa8}, 0.3f));
        const Color kerb = fogc(theme.rumble[0]);
        auto court_band = [&](float in_a, float out_a, float in_b, float out_b, Color c) {
            const float a0 = a.x + side * in_a * a.w, a1 = a.x + side * out_a * a.w;
            const float b0 = b.x + side * in_b * b.w, b1 = b.x + side * out_b * b.w;
            push_trap(yb, std::min(b0, b1), std::max(b0, b1), ya, std::min(a0, a1), std::max(a0, a1), c);
        };
        court_band(1.f, fa, 1.f, fb_, paving);
        court_band(fa, fa + 1.f / 40.f, fb_, fb_ + 1.f / 40.f, kerb);
    }

    const float ra = a.w / static_cast<float>(std::max(6, 2 * lanes));
    const float rb = b.w / static_cast<float>(std::max(6, 2 * lanes));
    const Color rumble = fogc(theme.rumble[band]);
    if (other_road) {
        push_trap(yb, ocb - b.w - rb, ocb + b.w + rb, ya, oca - a.w - ra, oca + a.w + ra, rumble);
    }
    push_trap(yb, b.x - b.w - rb, b.x - b.w, ya, a.x - a.w - ra, a.x - a.w, rumble);
    push_trap(yb, b.x + b.w, b.x + b.w + rb, ya, a.x + a.w, a.x + a.w + ra, rumble);
    if (other_road) {
        push_trap(yb, ocb - b.w, ocb + b.w, ya, oca - a.w, oca + a.w, fogc(theme.road[band]));
    }

    if (seg.checker) {
        for (int i = 0; i < 8; ++i) {
            const float f0 = static_cast<float>(i) / 8.f, f1 = static_cast<float>(i + 1) / 8.f;
            const Color c = fogc(theme.checker[(i + s.index) % 2]);
            push_trap(yb, b.x - b.w + 2.f * b.w * f0, b.x - b.w + 2.f * b.w * f1, ya, a.x - a.w + 2.f * a.w * f0,
                      a.x - a.w + 2.f * a.w * f1, c);
        }
    } else {
        push_trap(yb, b.x - b.w, b.x + b.w, ya, a.x - a.w, a.x + a.w, fogc(theme.road[band]));
        if (theme.us_markings) {
            const Color white = fogc(theme.lane);
            const float e = 0.93f, th = 1.f / 60.f;
            for (int side = -1; side <= 1; side += 2) {
                const float sd = static_cast<float>(side);
                push_trap(yb, b.x + sd * e * b.w - b.w * th, b.x + sd * e * b.w + b.w * th, ya,
                          a.x + sd * e * a.w - a.w * th, a.x + sd * e * a.w + a.w * th, white);
            }
            if (lanes == 2) {
                const Color yellow = fogc(theme.center_line);
                const float gap = 0.035f, yt = 1.f / 80.f;
                for (int side = -1; side <= 1; side += 2) {
                    const float sd = static_cast<float>(side);
                    push_trap(yb, b.x + sd * gap * b.w - b.w * yt, b.x + sd * gap * b.w + b.w * yt, ya,
                              a.x + sd * gap * a.w - a.w * yt, a.x + sd * gap * a.w + a.w * yt, yellow);
                }
            }
        } else if (seg.alt && lanes > 1) {
            // Same half-width as software: road_w / max(32, 8*lanes).
            const Color lane = fogc(theme.lane);
            const float la = a.w / static_cast<float>(std::max(32, 8 * lanes));
            const float lb = b.w / static_cast<float>(std::max(32, 8 * lanes));
            for (int i = 1; i < lanes; ++i) {
                const float f = static_cast<float>(i) / static_cast<float>(lanes);
                const float xa = a.x - a.w + 2.f * a.w * f, xb = b.x - b.w + 2.f * b.w * f;
                push_trap(yb, xb - lb, xb + lb, ya, xa - la, xa + la, lane);
            }
        }
        if (other_road && seg.alt) {
            const float la = a.w / static_cast<float>(std::max(32, 8 * lanes));
            const float lb = b.w / static_cast<float>(std::max(32, 8 * lanes));
            for (int i = 1; i < lanes; ++i) {
                const float f = static_cast<float>(i) / static_cast<float>(lanes);
                const float xa = oca - a.w + 2.f * a.w * f, xb = ocb - b.w + 2.f * b.w * f;
                push_trap(yb, xb - lb, xb + lb, ya, xa - la, xa + la,
                          fogc(theme.us_markings ? theme.center_line : theme.lane));
            }
        }
    }

    // Oil / water patches on top of the road (software draws them after the
    // surface; drawing them earlier left them fully covered by the road trap).
    {
        const float wa = track.patch_width_at(near), wb = track.patch_width_at(near + direction_);
        if (seg.patch != Patch::None && (wa > 0.f || wb > 0.f)) {
            const float ca = track.patch_center_at(near), cb = track.patch_center_at(near + direction_);
            const float xa = a.x + ca * a.w, xb = b.x + cb * b.w;
            auto band_of = [&](float from, float to, Color c) {
                push_trap(yb, xb + from * wb * b.w, xb + to * wb * b.w, ya, xa + from * wa * a.w,
                          xa + to * wa * a.w, fogc(c));
            };
            const int glint = s.index % 4;
            if (seg.patch == Patch::Oil) {
                const Color slick{0x16, 0x14, 0x1a};
                const Color sheen[3] = {{0x6c, 0x3c, 0x7c}, {0x2c, 0x74, 0x7c}, {0x8c, 0x7c, 0x34}};
                band_of(-1.f, 1.f, slick);
                band_of(-0.55f, -0.35f, blend(slick, sheen[s.index % 3], 0.8f));
                band_of(0.05f, 0.2f, blend(slick, sheen[(s.index + 1) % 3], 0.7f));
                if (glint == 2) band_of(0.4f, 0.55f, blend(slick, sheen[(s.index + 2) % 3], 0.6f));
            } else {
                // Cooler, slightly brighter than the asphalt so wet patches
                // read as water without the software sky-mirror bands.
                const Color edge = blend(theme.road[band], Color{0x18, 0x28, 0x38}, 0.55f);
                const Color mid = blend(edge, Color{0x50, 0x78, 0x98}, 0.45f);
                const Color glint_c = blend(mid, Color{0xe8, 0xf0, 0xff}, 0.55f);
                band_of(-1.f, 1.f, edge);
                band_of(-0.7f, 0.7f, mid);
                if (glint == 1) band_of(-0.4f, -0.22f, glint_c);
                if (glint == 3) band_of(0.15f, 0.32f, glint_c);
            }
        }
    }

    // Railway crossing the road and the land on either side.
    if (seg.rails) {
        const auto across = [&](float t0, float t1, Color c) {
            const float y0 = a.y + (b.y - a.y) * t1, y1 = a.y + (b.y - a.y) * t0;
            if (y1 - y0 < 1.f) {
                push_trap(y0, 0.f, wf, y0 + 1.f, 0.f, wf, c);
                return;
            }
            push_trap(y0, 0.f, wf, y1, 0.f, wf, c);
        };
        across(0.15f, 0.85f, fogc(Color{0x3c, 0x30, 0x28}));
        across(0.28f, 0.36f, fogc(Color{0xb8, 0xbc, 0xc4}));
        across(0.64f, 0.72f, fogc(Color{0xb8, 0xbc, 0xc4}));
    }
}

void GlesRenderer::draw_sprites(const Track& track, const SpriteSheet& sprites, std::vector<RoadSprite>& objects) {
    const float seg_len = track.segment_length;
    for (auto it = slices_.rbegin(); it != slices_.rend(); ++it) {
        const Slice& s = *it;
        const bool projectable = s.p1.cam_z > camera_depth_;
        const Segment& seg = track.segment(s.index);
        const float fog_amount = 1.f - s.fog;
        const ScreenPoint& p0 = direction_ > 0 ? s.p1 : s.p2;

        // CPU clip (software set_clip) — keeps atlas sprites in one batch.
        const int clip_x0 = std::max(0, static_cast<int>(s.left));
        const int clip_x1 = std::min(width_, static_cast<int>(std::ceil(s.right)));
        const int clip_y0 = std::max(0, pixel_edge(s.top));
        const int clip_y1 = std::min(height_, clip_row(s.clip));
        if (clip_x1 > clip_x0 && clip_y1 > clip_y0)
            set_draw_clip(clip_x0, clip_y0, clip_x1, clip_y1);
        else
            clear_draw_clip();

        // Guard rails: same bands as software RoadRenderer::draw_edge (posts +
        // upper/lower bars with gaps). Drawn far→near so nearer rails win.
        auto draw_rail = [&](int side) {
            const Edge kind = side < 0 ? seg.left : seg.right;
            if (kind != Edge::Rail) return;
            // Match software: always p1 = near-side of slice walk, p2 = far.
            const ScreenPoint& a = s.p1;
            const ScreenPoint& b = s.p2;
            const float off = rail_offset * static_cast<float>(side);
            const float xa = a.x + off * a.w, xb = b.x + off * b.w;
            if (std::abs(xb - xa) < 0.01f) return; // edge-on
            const int near = direction_ > 0 ? s.index : s.index + 1;
            const float h1 = track.edge_height(near, side);
            const float h2 = track.edge_height(near + direction_, side);
            if (!(h1 > 1.f) && !(h2 > 1.f)) return;
            const float ppu_a = a.scale * x_scale_, ppu_b = b.scale * x_scale_;
            // Screen height of the rail at each end (y decreases upward).
            const float ha = h1 * ppu_a, hb = h2 * ppu_b;
            const float fog_amount = 1.f - s.fog;
            auto fogc = [&](Color c) { return fogged(c, fog_air_, fog_amount, daylight_); };
            const RoadTheme& th = track.look(s.index);
            const Color post_c = fogc(th.rail[1]);
            const Color bar_c = fogc(th.rail[0]);
            // The lit top edge as RoadRenderer::draw_edge has it. (Adding 40
            // per channel made the default bars 0xffffff, a lamp colour that
            // stayed lit at night.)
            const Color top_c = fogc(blend(th.rail[0], Color{255, 255, 255}, 0.4f));
            // Height fractions along the post (road = 0, top = 1), software bands.
            auto at = [&](float t, float r) {
                const float x = xa + (xb - xa) * t;
                const float base = a.y + (b.y - a.y) * t;
                const float h = ha + (hb - ha) * t;
                return std::pair<float, float>{x, base - h * r};
            };
            // Lower bar 0.20 .. 0.42
            {
                const auto n0 = at(0.f, 0.42f), n1 = at(0.f, 0.20f);
                const auto f0 = at(1.f, 0.42f), f1 = at(1.f, 0.20f);
                push_tint_quad(n0.first, n0.second, f0.first, f0.second, f1.first, f1.second, n1.first, n1.second,
                                bar_c);
            }
            // Upper bar 0.60 .. 0.95 (bright lip on the top edge via top_c)
            {
                const auto n0 = at(0.f, 0.95f), n1 = at(0.f, 0.60f);
                const auto f0 = at(1.f, 0.95f), f1 = at(1.f, 0.60f);
                push_tint_quad(n0.first, n0.second, f0.first, f0.second, f1.first, f1.second, n1.first, n1.second,
                                bar_c);
                const auto lip_n0 = at(0.f, 0.95f), lip_n1 = at(0.f, 0.88f);
                const auto lip_f0 = at(1.f, 0.95f), lip_f1 = at(1.f, 0.88f);
                push_tint_quad(lip_n0.first, lip_n0.second, lip_f0.first, lip_f0.second, lip_f1.first, lip_f1.second,
                                lip_n1.first, lip_n1.second, top_c);
            }
            // Post at the near end of the segment (first ~10% of the run).
            {
                const float t0 = direction_ > 0 ? 0.f : 0.9f;
                const float t1 = direction_ > 0 ? 0.1f : 1.f;
                const auto n0 = at(t0, 1.f), n1 = at(t0, 0.f);
                const auto f0 = at(t1, 1.f), f1 = at(t1, 0.f);
                const float pw = std::max(1.5f, std::min(std::abs(xb - xa) * 0.08f, 4.f));
                const float sx = static_cast<float>(side);
                push_tint_quad(n0.first - sx * pw * 0.5f, n0.second, f0.first - sx * pw * 0.5f, f0.second,
                                f1.first + sx * pw * 0.5f, f1.second, n1.first + sx * pw * 0.5f, n1.second, post_c);
            }
        };
        if (s.p1.cam_z > camera_depth_) {
            draw_rail(-1);
            draw_rail(+1);
        }

        // Tunnel side walls at tunnel_half_width (matches mouth clip + collision).
        // Continuous bands near→far; opaque fill from road edge out so nothing
        // shows through past the walls.
        if (projectable && seg.tunnel) {
            const ScreenPoint& a = s.p1;
            const ScreenPoint& b = s.p2;
            const float fog_amount = 1.f - s.fog;
            auto fogc = [&](Color c) { return fogged(c, fog_air_, fog_amount, daylight_); };
            // Match make_tunnel_wall: mid-grey concrete, not near-white kerb/tile.
            const Color kerb = fogc(Color{0x9c, 0x96, 0x8c});
            const Color tile = fogc((s.index % 2) ? Color{0x8a, 0x84, 0x7a} : Color{0x7e, 0x78, 0x70});
            const Color upper = fogc(Color{0x6a, 0x66, 0x60});
            const Color bulk = fogc(Color{0x6c, 0x68, 0x62}); // solid rock outside the face
            const float ha = tunnel_height * a.scale * y_scale_;
            const float hb = tunnel_height * b.scale * y_scale_;
            for (int side = -1; side <= 1; side += 2) {
                const float sd = static_cast<float>(side);
                // Wall face at tunnel_half_width road half-widths from centre.
                const float xa = a.x + sd * tunnel_half_width * a.w;
                const float xb = b.x + sd * tunnel_half_width * b.w;
                // Outer bulk to screen edge (blocks see-through past the wall).
                const float xa_out = sd < 0.f ? 0.f : static_cast<float>(width_);
                const float xb_out = xa_out;
                auto band = [&](float r0, float r1, Color c) {
                    const float ya0 = a.y - ha * r0, ya1 = a.y - ha * r1;
                    const float yb0 = b.y - hb * r0, yb1 = b.y - hb * r1;
                    push_tint_quad(xa, ya1, xb, yb1, xb, yb0, xa, ya0, c);
                };
                // Opaque sides: full height bulk outside the tunnel wall face.
                push_tint_quad(xa, a.y - ha, xb, b.y - hb, xb_out, b.y - hb, xa_out, a.y - ha, bulk);
                push_tint_quad(xa, a.y - ha, xb, b.y - hb, xb_out, b.y, xa_out, a.y, bulk);
                band(0.f, 0.14f, kerb);
                band(0.14f, 0.55f, tile);
                band(0.55f, 1.f, upper);
            }
        }

        // Cliff billboards (subsampled like software; nested strides so
        // columns never pop out as they approach).
        auto draw_cliff = [&](int side, const Bitmap& cliff) {
            const Edge kind = side < 0 ? seg.left : seg.right;
            if (kind != Edge::Cliff || cliff.w <= 0 || cliff.h <= 0) return;
            const float off = cliff_offset * static_cast<float>(side);
            const float xa = p0.x + off * p0.w;
            const int near = direction_ > 0 ? s.index : s.index + 1;
            const float h1 = track.edge_height(near, side);
            const float h2 = track.edge_height(near + direction_, side);
            if (!(h1 > 50.f) && !(h2 > 50.f)) return;
            const float ppu = std::max(p0.scale * x_scale_, 1e-4f);
            // Nested: far=4, near=2 (superset of far). See RoadRenderer::draw_edge.
            const int stride = ppu > 0.12f ? 2 : 4;
            const Edge prev_e = side < 0 ? track.segment(s.index - direction_).left
                                         : track.segment(s.index - direction_).right;
            const Edge next_e = side < 0 ? track.segment(s.index + direction_).left
                                         : track.segment(s.index + direction_).right;
            const bool run_end = prev_e != Edge::Cliff || next_e != Edge::Cliff;
            if ((s.index % stride) != 0 && !run_end) return;
            const float height = std::max(h1, h2 * 0.5f) * ppu;
            const float segs = static_cast<float>(stride) + 0.25f;
            const float width = std::max(track.segment_length * ppu * segs, height * 1.05f);
            if (!(height > 2.f) || !(width > 2.f)) return;
            const float left = side < 0 ? xa - width : xa;
            const uint8_t day = static_cast<uint8_t>(std::min(255.f, daylight_ * 255.f + 0.5f));
            const uint8_t fa = static_cast<uint8_t>(std::min(255.f, fog_amount * 255.f + 0.5f));
            Color tint{day, day, day, fa};
            const TexRef tex = texture_for(cliff);
            if (!tex) return;
            set_textured(tex.id);
            push_quad(left, p0.y - height, width, height, tex.u0, tex.v0, tex.u1, tex.v1, tint, side < 0);
        };
        if (projectable) {
            const bool snow = track.look(s.index).cap_amount > 0.45f;
            draw_cliff(-1, sprites.cliff_face(s.index, snow));
            draw_cliff(+1, sprites.cliff_face(s.index * 3 + 1, snow));
        }

        auto plant = [&](const RoadsideObject& obj, float shift) {
            if (!projectable) return;
            const SceneryInfo& info = scenery_info(obj.kind);
            const float px = p0.scale * x_scale_;
            float width = info.width * px;
            float left = p0.x + (obj.offset + shift) * track.half_width(s.index) * px;
            if (info.centered) left -= width / 2.f;
            else if (obj.offset < 0.f) left -= width;
            const bool wake = window_wake_ > 0.f && p0.cam_z < window_wake_ && SpriteSheet::scenery_has_windows(obj.kind);
            const Bitmap& bmp = direction_ > 0 ? sprites.scenery(obj, wake) : sprites.scenery_back(obj, wake);
            float height = width * static_cast<float>(bmp.h) / static_cast<float>(std::max(1, bmp.w));
            if (obj.kind == Scenery::TunnelPortal) {
                // Opening 72×36 in 256×128; match hole to tunnel interior width/height.
                constexpr float open_frac_x = 72.f / 256.f;
                constexpr float open_frac_y = 36.f / 128.f;
                const float interior = 2.f * tunnel_half_width * track.half_width(s.index);
                width = (interior / open_frac_x) * px;
                if (info.centered)
                    left = p0.x + (obj.offset + shift) * track.half_width(s.index) * px - width / 2.f;
                height = (tunnel_height * p0.scale * y_scale_) / open_frac_y;
            }
            const bool flip = info.mirrorable && obj.offset < 0.f;
            const uint8_t day = static_cast<uint8_t>(std::min(255.f, daylight_ * 255.f + 0.5f));
            const uint8_t fa = static_cast<uint8_t>(std::min(255.f, fog_amount * 255.f + 0.5f));
            Color tint{day, day, day, fa};
            const TexRef tex = texture_for(bmp);
            if (!tex) return;
            set_textured(tex.id);
            push_quad(left, p0.y - height, width, height, tex.u0, tex.v0, tex.u1, tex.v1, tint, flip);
            if (obj.kind == Scenery::StreetLamp) {
                // Pool centre sits a little toward the road from the pole base.
                const float toward_road = (obj.offset < 0.f ? 1.f : -1.f) * width * 0.15f;
                lamps_.push_back({left + width / 2.f + toward_road, p0.cam_z, 1100.f, Glow::Street});
            }
        };
        if (projectable) {
            const float shift = track.branch_offset(s.index);
            if (const Segment* other = track.other_route_segment(s.index); other && !std::isnan(shift)) {
                for (const RoadsideObject& obj : other->scenery) plant(obj, shift);
            }
            for (const RoadsideObject& obj : seg.scenery) plant(obj, 0.f);
        }

        const float z0 = static_cast<float>(s.index) * seg_len;
        auto first = std::lower_bound(objects.begin(), objects.end(), z0,
                                      [](const RoadSprite& o, float z) { return o.z < z; });
        auto last = std::lower_bound(first, objects.end(), z0 + seg_len,
                                     [](const RoadSprite& o, float z) { return o.z < z; });
        auto draw_object = [&](const RoadSprite& o) {
            const Bitmap& bmp = *o.bitmap;
            set_depth(o.fixed ? player_z : sprite_z);
            if (o.fixed) {
                // Fixed screen layers (player body/dirt/people/…): near plane, no fog.
                const uint8_t day = static_cast<uint8_t>(std::min(255.f, daylight_ * 255.f + 0.5f));
                Color tint{day, day, day, 0};
                const TexRef tex = texture_for(bmp, o.dynamic);
                if (!tex) return;
                set_textured(tex.id);
                if (o.angle != 0.f) {
                    push_quad_rotated(o.sx + o.sw * 0.5f, o.sy + o.sh * 0.5f, o.sw, o.sh, o.angle, tex.u0, tex.v0,
                                      tex.u1, tex.v1, tint);
                } else {
                    push_quad(o.sx, o.sy, o.sw, o.sh, tex.u0, tex.v0, tex.u1, tex.v1, tint, false);
                }
                return;
            }
            if (!projectable) return;
            const ScreenPoint& p1 = direction_ > 0 ? s.p2 : s.p1;
            const float t = (o.z - z0) / seg_len;
            const float scale = p0.scale + (p1.scale - p0.scale) * t;
            const float x = p0.x + (p1.x - p0.x) * t;
            const float y = p0.y + (p1.y - p0.y) * t;
            const float px = scale * x_scale_;
            const float width = o.world_width * px;
            const float height = width * static_cast<float>(bmp.h) / static_cast<float>(std::max(1, bmp.w));
            const float cx = x + o.offset * track.half_width_at(o.z) * px;
            const uint8_t day = static_cast<uint8_t>(std::min(255.f, daylight_ * 255.f + 0.5f));
            const uint8_t fa = static_cast<uint8_t>(std::min(255.f, fog_amount * 255.f + 0.5f));
            Color tint{day, day, day, fa};
            const TexRef tex = texture_for(bmp);
            if (!tex) return;
            set_textured(tex.id);
            push_quad(cx - width / 2.f, y - height, width, height, tex.u0, tex.v0, tex.u1, tex.v1, tint, o.flip);
            if (o.lights != 0 && scale > 1e-4f) {
                // Interpolate cam_z at the object (same units as row_depth_), not
                // 1/scale which is noisier near the horizon and can "park" pools.
                const float depth = p0.cam_z + (p1.cam_z - p0.cam_z) * t;
                if (depth > camera_depth_ * 0.5f) {
                    const float ahead = static_cast<float>(o.lights);
                    lamps_.push_back({cx, depth + ahead * 1100.f, 1000.f, Glow::Head});
                    lamps_.push_back({cx, depth - ahead * 350.f, 560.f, Glow::Tail});
                }
            }
        };
        if (direction_ > 0) {
            for (auto o = std::make_reverse_iterator(last); o != std::make_reverse_iterator(first); ++o)
                draw_object(*o);
        } else {
            for (auto o = first; o != last; ++o) draw_object(*o);
        }

    }
    clear_draw_clip();
    flush_textured();
    flush_solid();
}



void GlesRenderer::push_streak(float x, float y, float ux, float uy, int steps, Color c, float a_head,
                               float a_tail) {
    // The pixels (x - ux·k, y - uy·k), k < steps, as one quad one pixel wide
    // whose opacity runs linearly from the head to the tail.
    if (steps <= 0) return;
    const float hx = x + 0.5f + ux * 0.5f, hy = y + 0.5f + uy * 0.5f; // past the head pixel's centre
    const float back = static_cast<float>(steps);
    const float tx = hx - ux * back, ty = hy - uy * back;
    const float nx = -uy * 0.5f, ny = ux * 0.5f;
    const float r = c.r / 255.f, gc = c.g / 255.f, b = c.b / 255.f;
    const float ah = std::clamp(a_head, 0.f, 1.f), at = std::clamp(a_tail, 0.f, 1.f);
    const Vertex h0{hx + nx, hy + ny, 0.f, 0.f, r, gc, b, ah}, h1{hx - nx, hy - ny, 0.f, 0.f, r, gc, b, ah};
    const Vertex t0{tx + nx, ty + ny, 0.f, 0.f, r, gc, b, at}, t1{tx - nx, ty - ny, 0.f, 0.f, r, gc, b, at};
    const Vertex v[6] = {h0, h1, t0, h1, t1, t0};
    solid_.insert(solid_.end(), v, v + 6);
}

void GlesRenderer::draw_weather(const Weather& weather) {
    const int nr = weather.rain_count();
    const int ns = weather.snow_count();
    if (nr <= 0 && ns <= 0) return;
    constexpr float streak_seconds = 0.035f;
    // Rain streaks
    for (int i = 0; i < nr; ++i) {
        const Weather::Particle& p = weather.rain_data()[i];
        const float v = std::hypot(p.vx, p.vy);
        const float len = std::min(3.f + p.depth * 6.f + p.outflow * streak_seconds, 12.f + p.depth * 32.f);
        const float alpha = 0.3f + 0.4f * p.depth;
        const float ux = v > 1e-3f ? p.vx / v : 0.f, uy = v > 1e-3f ? p.vy / v : 1.f;
        const int steps = std::max(1, static_cast<int>(len));
        push_streak(p.x, p.y, ux, uy, steps, Color{0xc4, 0xd2, 0xe8}, alpha,
                    alpha * (1.f - 0.6f * static_cast<float>(steps - 1) / len));
    }
    // Snow flakes / short streaks
    for (int i = 0; i < ns; ++i) {
        const Weather::Particle& p = weather.snow_data()[i];
        const float v = std::hypot(p.vx, p.vy);
        const float len = std::min(p.outflow * streak_seconds * 0.6f, 4.f + 10.f * p.depth);
        if (len > 1.5f && v > 1e-3f) {
            const float ux = p.vx / v, uy = p.vy / v;
            // Below glow_alpha: a translucent streak must not read as a light.
            const float alpha = std::min(0.55f + 0.45f * p.depth, 0.99f);
            const int steps = static_cast<int>(len);
            push_streak(p.x, p.y, ux, uy, steps, Color{255, 255, 255}, alpha,
                        alpha * (1.f - 0.7f * static_cast<float>(steps - 1) / len));
        } else if (p.depth > 0.72f) {
            Color c{255, 255, 255, 242};
            push_trap(p.y, p.x, p.x + 2.f, p.y + 2.f, p.x, p.x + 2.f, c);
        } else {
            Color c{255, 255, 255, static_cast<uint8_t>((0.55f + 0.45f * p.depth) * 255.f)};
            push_trap(p.y, p.x, p.x + 1.f, p.y + 1.f, p.x, p.x + 1.f, c);
        }
    }
    flush_solid();
}

bool GlesRenderer::ensure_fbo() {
    if (fbo_ && light_fbo_ && night_fbo_ && fbo_w_ == width_ && fbo_h_ == height_) return true;
    if (depth_rb_ && g.DeleteRenderbuffers) g.DeleteRenderbuffers(1, &depth_rb_);
    auto del_tex = [&](unsigned& t) {
        if (t) {
            g.DeleteTextures(1, &t);
            t = 0;
        }
    };
    auto del_fbo = [&](unsigned& f) {
        if (f && g.DeleteFramebuffers) {
            g.DeleteFramebuffers(1, &f);
            f = 0;
        }
    };
    del_tex(color_tex_);
    del_tex(night_tex_);
    del_tex(light_tex_);
    del_fbo(fbo_);
    del_fbo(light_fbo_);
    del_fbo(night_fbo_);
    depth_rb_ = 0;
    present_tex_ = 0;

    auto make_color_tex = [&](unsigned& tex) {
        g.GenTextures(1, &tex);
        g.BindTexture(GL_TEXTURE_2D_, tex);
        g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_MIN_FILTER_, GL_NEAREST_);
        g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_MAG_FILTER_, GL_NEAREST_);
        g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_WRAP_S_, GL_CLAMP_TO_EDGE_);
        g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_WRAP_T_, GL_CLAMP_TO_EDGE_);
        g.TexImage2D(GL_TEXTURE_2D_, 0, static_cast<int>(GL_RGBA_), width_, height_, 0, GL_RGBA_, GL_UNSIGNED_BYTE_,
                     nullptr);
    };

    auto make_fbo = [&](unsigned& fbo, unsigned tex, bool with_depth) {
        g.GenFramebuffers(1, &fbo);
        g.BindFramebuffer(GL_FRAMEBUFFER_, fbo);
        g.FramebufferTexture2D(GL_FRAMEBUFFER_, GL_COLOR_ATTACHMENT0_, GL_TEXTURE_2D_, tex, 0);
        if (with_depth) {
            if (!depth_rb_) {
                g.GenRenderbuffers(1, &depth_rb_);
                g.BindRenderbuffer(GL_RENDERBUFFER_, depth_rb_);
                g.RenderbufferStorage(GL_RENDERBUFFER_, GL_DEPTH_COMPONENT16_, width_, height_);
            }
            g.FramebufferRenderbuffer(GL_FRAMEBUFFER_, GL_DEPTH_ATTACHMENT_, GL_RENDERBUFFER_, depth_rb_);
        }
        if (g.CheckFramebufferStatus(GL_FRAMEBUFFER_) != GL_FRAMEBUFFER_COMPLETE_) {
            std::cerr << "kurvenrausch: gles FBO incomplete\n";
            g.BindFramebuffer(GL_FRAMEBUFFER_, 0);
            return false;
        }
        return true;
    };

    make_color_tex(color_tex_);
    if (!make_fbo(fbo_, color_tex_, true)) return false;
    // The lightmap shares the scene's depth buffer: it tells the bare ground
    // (never written, 1) from what stands on it (sprite_z) and the player's
    // car (player_z), as the software path tells them by the ground snapshot.
    make_color_tex(light_tex_);
    if (!make_fbo(light_fbo_, light_tex_, true)) return false;
    make_color_tex(night_tex_);
    if (!make_fbo(night_fbo_, night_tex_, false)) return false;

    g.BindFramebuffer(GL_FRAMEBUFFER_, 0);
    fbo_w_ = width_;
    fbo_h_ = height_;
    return true;
}

void GlesRenderer::draw_fullscreen_quad() {
    const Vertex verts[6] = {
        {-1.f, -1.f, 0.f, 0.f, 1, 1, 1, 1}, {1.f, -1.f, 1.f, 0.f, 1, 1, 1, 1}, {-1.f, 1.f, 0.f, 1.f, 1, 1, 1, 1},
        {1.f, -1.f, 1.f, 0.f, 1, 1, 1, 1},  {1.f, 1.f, 1.f, 1.f, 1, 1, 1, 1},  {-1.f, 1.f, 0.f, 1.f, 1, 1, 1, 1},
    };
    g.BindBuffer(GL_ARRAY_BUFFER_, vbo_);
    g.BufferData(GL_ARRAY_BUFFER_, static_cast<std::ptrdiff_t>(sizeof verts), verts, GL_DYNAMIC_DRAW_);
    g.EnableVertexAttribArray(0);
    g.EnableVertexAttribArray(1);
    const int stride = static_cast<int>(sizeof(Vertex));
    g.VertexAttribPointer(0, 2, GL_FLOAT_, GL_FALSE_, stride, reinterpret_cast<void*>(0));
    g.VertexAttribPointer(1, 2, GL_FLOAT_, GL_FALSE_, stride, reinterpret_cast<void*>(sizeof(float) * 2));
    g.DrawArrays(GL_TRIANGLES_, 0, 6);
    frame_stats::add_draw(6, true);
    frame_stats::add_fill(static_cast<double>(width_) * static_cast<double>(height_));
}

void GlesRenderer::read_fbo_argb(std::vector<uint32_t>& out) {

    out.resize(static_cast<size_t>(width_) * static_cast<size_t>(height_));
    if (!g.ReadPixels || width_ <= 0 || height_ <= 0) {
        std::fill(out.begin(), out.end(), 0u);
        return;
    }
    std::vector<uint8_t> rgba(static_cast<size_t>(width_) * static_cast<size_t>(height_) * 4);
    g.ReadPixels(0, 0, width_, height_, GL_RGBA_, GL_UNSIGNED_BYTE_, rgba.data());
    // FBO origin is bottom-left; our y=0 is top.
    for (int y = 0; y < height_; ++y) {
        const int src_y = height_ - 1 - y;
        for (int x = 0; x < width_; ++x) {
            const size_t si = (static_cast<size_t>(src_y) * static_cast<size_t>(width_) + static_cast<size_t>(x)) * 4;
            const uint32_t r = rgba[si], gc = rgba[si + 1], b = rgba[si + 2], a = rgba[si + 3];
            out[static_cast<size_t>(y) * static_cast<size_t>(width_) + static_cast<size_t>(x)] =
                (a << 24) | (r << 16) | (gc << 8) | b;
        }
    }
}

void GlesRenderer::scene_blend() {
    // Colour blends by coverage; the alpha channel keeps what was drawn last,
    // so lights (glow_alpha) stay marked for the compose.
    g.Enable(GL_BLEND_);
    g.BlendFuncSeparate(GL_SRC_ALPHA_, GL_ONE_MINUS_SRC_ALPHA_, GL_ONE_, GL_ZERO_);
}

void GlesRenderer::use_scene_program() {
    g.UseProgram(program_);
    scene_blend();
}

void GlesRenderer::draw_over_scene(const DrawList& list) {
    int prev_fbo = 0;
    if (g.GetIntegerv) g.GetIntegerv(GL_FRAMEBUFFER_BINDING_, &prev_fbo);
    g.BindFramebuffer(GL_FRAMEBUFFER_, present_tex_ == night_tex_ && night_fbo_ ? night_fbo_ : fbo_);
    g.Viewport(0, 0, width_, height_);
    draw_list(list);
    g.BindFramebuffer(GL_FRAMEBUFFER_, static_cast<unsigned>(prev_fbo));
}

void GlesRenderer::read_scene_argb(std::vector<uint32_t>& out) {
    int prev_fbo = 0;
    if (g.GetIntegerv) g.GetIntegerv(GL_FRAMEBUFFER_BINDING_, &prev_fbo);
    g.BindFramebuffer(GL_FRAMEBUFFER_, present_tex_ == night_tex_ && night_fbo_ ? night_fbo_ : fbo_);
    read_fbo_argb(out);
    for (uint32_t& p : out) p |= 0xff000000u;
    g.BindFramebuffer(GL_FRAMEBUFFER_, static_cast<unsigned>(prev_fbo));
}

void GlesRenderer::set_depth(float z) {
    if (z == depth_z_) return;
    flush_textured();
    flush_solid();
    g.Uniform1f(u_z_, z);
    depth_z_ = z;
}

void GlesRenderer::set_row(int lane, int row, float value) {
    const uint32_t v = static_cast<uint32_t>(std::clamp(value + 0.5f, 0.f, 16777215.f));
    uint8_t* p = &rows_[(static_cast<size_t>(lane) * static_cast<size_t>(height_) + static_cast<size_t>(row)) * 4];
    p[0] = static_cast<uint8_t>(v >> 16);
    p[1] = static_cast<uint8_t>(v >> 8);
    p[2] = static_cast<uint8_t>(v);
    p[3] = 255;
}

void GlesRenderer::upload_rows() {
    // Lane encodings as decoded by k_light_frag.
    rows_.resize(static_cast<size_t>(row_lanes) * static_cast<size_t>(height_) * 4);
    for (int y = 0; y < height_; ++y) {
        set_row(0, y, row_depth_[static_cast<size_t>(y)] * 16.f);
        set_row(1, y, (row_center_x_[static_cast<size_t>(y)] + 32768.f) * 256.f);
    }
    if (!rows_tex_) {
        g.GenTextures(1, &rows_tex_);
        g.BindTexture(GL_TEXTURE_2D_, rows_tex_);
        g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_MIN_FILTER_, GL_NEAREST_);
        g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_MAG_FILTER_, GL_NEAREST_);
        g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_WRAP_S_, GL_CLAMP_TO_EDGE_);
        g.TexParameteri(GL_TEXTURE_2D_, GL_TEXTURE_WRAP_T_, GL_CLAMP_TO_EDGE_);
    }
    g.BindTexture(GL_TEXTURE_2D_, rows_tex_);
    g.PixelStorei(0x0CF5 /* GL_UNPACK_ALIGNMENT */, 1);
    if (rows_tex_h_ != height_) {
        g.TexImage2D(GL_TEXTURE_2D_, 0, static_cast<int>(GL_RGBA_), height_, row_lanes, 0, GL_RGBA_,
                     GL_UNSIGNED_BYTE_, rows_.data());
        rows_tex_h_ = height_;
    } else {
        g.TexSubImage2D(GL_TEXTURE_2D_, 0, 0, 0, height_, row_lanes, GL_RGBA_, GL_UNSIGNED_BYTE_, rows_.data());
    }
}

// Pushes a light quad: a_uv = (u, v), a_col = (r, g, b, a) as raw floats.
void GlesRenderer::push_light_quad(float x0, float y0, float x1, float y1, float u, float v, float r, float gc,
                                   float b, float a) {
    const Vertex tl{x0, y0, u, v, r, gc, b, a}, tr{x1, y0, u, v, r, gc, b, a};
    const Vertex bl{x0, y1, u, v, r, gc, b, a}, br{x1, y1, u, v, r, gc, b, a};
    const Vertex verts[6] = {tl, tr, bl, tr, br, bl};
    solid_.insert(solid_.end(), verts, verts + 6);
}

void GlesRenderer::flush_light() {
    if (solid_.empty()) return;
    g.BindBuffer(GL_ARRAY_BUFFER_, vbo_);
    g.BufferData(GL_ARRAY_BUFFER_, static_cast<std::ptrdiff_t>(solid_.size() * sizeof(Vertex)), solid_.data(),
                 GL_DYNAMIC_DRAW_);
    g.EnableVertexAttribArray(0);
    g.EnableVertexAttribArray(1);
    g.EnableVertexAttribArray(2);
    const int stride = static_cast<int>(sizeof(Vertex));
    g.VertexAttribPointer(0, 2, GL_FLOAT_, GL_FALSE_, stride, reinterpret_cast<void*>(0));
    g.VertexAttribPointer(1, 2, GL_FLOAT_, GL_FALSE_, stride, reinterpret_cast<void*>(sizeof(float) * 2));
    g.VertexAttribPointer(2, 4, GL_FLOAT_, GL_FALSE_, stride, reinterpret_cast<void*>(sizeof(float) * 4));
    const int n = static_cast<int>(solid_.size());
    g.DrawArrays(GL_TRIANGLES_, 0, n);
    frame_stats::add_draw(n, false);
    frame_stats::add_fill(covered(solid_));
    solid_.clear();
}

void GlesRenderer::apply_night(const Daylight& light, const Beam* headlight) {
    clear_draw_clip();
    const float dark = 1.f - light.level;
    // Daylight channel scales — same formulas as apply_daylight().
    const float night = (1.f - light.level) / (1.f - night_level);
    const float rf = light.level * (1.f - 0.15f * night) * (1.f - 0.05f * light.glow);
    const float gf = light.level * (1.f - 0.05f * night) * (1.f - 0.15f * light.glow);
    const float bf = light.level * (1.f + 0.45f * night) * (1.f - 0.30f * light.glow);

    {
        frame_stats::Scope lights(frame_stats::Phase::GlesLight);
        // Lightmap, cleared to "all night colour, no day colour". Each light
        // blends its tint over RGB by its strength k and scales the night
        // share in A by (1 - k): the software mix px += (day·tint - px)·k,
        // applied in the same order (lamps, then the headlight).
        g.BindFramebuffer(GL_FRAMEBUFFER_, light_fbo_);
        g.Viewport(0, 0, width_, height_);
        g.ClearColor(0.f, 0.f, 0.f, 1.f);
        g.Clear(GL_COLOR_BUFFER_BIT_);
        if (dark > 0.01f && (!lamps_.empty() || headlight)) {
            float beam_box[4];
            const bool beam = headlight && headlight_rows(*headlight, dark, beam_box);
            upload_rows();
            g.UseProgram(light_program_);
            g.Uniform2f(u_light_screen_, static_cast<float>(width_), static_cast<float>(height_));
            g.Uniform1f(u_light_px_, camera_depth_ * x_scale_);
            g.ActiveTexture(GL_TEXTURE0_);
            g.BindTexture(GL_TEXTURE_2D_, rows_tex_);
            g.Uniform1i(u_light_rows_, 0);
            g.Enable(GL_BLEND_);
            g.BlendFuncSeparate(GL_SRC_ALPHA_, GL_ONE_MINUS_SRC_ALPHA_, GL_ZERO_, GL_ONE_MINUS_SRC_ALPHA_);
            g.Enable(GL_DEPTH_TEST_);
            g.DepthFunc(GL_LESS_);
            g.DepthMask(0);
            // Street lamps and the other cars' lights on the bare ground only.
            g.Uniform1i(u_light_beam_, 0);
            g.Uniform1f(u_light_z_, lamp_z);
            draw_lamp_pools(dark);
            // The headlights on everything but the player's own car.
            if (beam) {
                g.Uniform1i(u_light_beam_, 1);
                g.Uniform1f(u_light_z_, beam_z);
                push_light_quad(beam_box[0], beam_box[1], beam_box[2], beam_box[3], 0.f, 0.f, 0.f, 0.f, 0.f, 0.f);
                flush_light();
            }
            g.DepthMask(1);
            g.Disable(GL_DEPTH_TEST_);
        }
    }

    frame_stats::Scope compose(frame_stats::Phase::GlesCompose);
    g.BindFramebuffer(GL_FRAMEBUFFER_, night_fbo_);
    g.Viewport(0, 0, width_, height_);
    g.Disable(GL_BLEND_);
    g.UseProgram(compose_program_);
    g.ActiveTexture(GL_TEXTURE0_);
    g.BindTexture(GL_TEXTURE_2D_, color_tex_);
    g.Uniform1i(u_albedo_, 0);
    g.ActiveTexture(0x84C1u); // GL_TEXTURE1
    g.BindTexture(GL_TEXTURE_2D_, light_tex_);
    g.Uniform1i(u_light_, 1);
    g.Uniform3f(u_day_scale_, rf, gf, bf);
    draw_fullscreen_quad();
    g.ActiveTexture(GL_TEXTURE0_);
    g.Enable(GL_BLEND_);
    g.BlendFunc(GL_SRC_ALPHA_, GL_ONE_MINUS_SRC_ALPHA_);
    present_tex_ = night_tex_;
}

void GlesRenderer::draw_lamp_pools(float dark) {
    // Placement as street_lights(): each lamp's world offset from the road
    // centre at its depth, so the pool follows the road on every row.
    const int h = height_;
    const float screen_c = 0.5f * static_cast<float>(width_);
    for (const LampSpot& lamp : lamps_) {
        if (lamp.depth <= 1e-3f) continue;
        float road_c = screen_c;
        float best = 1.0e9f;
        int y0 = h, y1 = -1;
        for (int y = 0; y < h; ++y) {
            const float d = row_depth_[static_cast<size_t>(y)];
            if (d <= 0.f) continue;
            const float err = std::abs(d - lamp.depth);
            if (err < best) {
                best = err;
                road_c = row_center_x_[static_cast<size_t>(y)];
            }
            if (err < lamp.reach) {
                y0 = std::min(y0, y);
                y1 = std::max(y1, y);
            }
        }
        if (y1 < y0) continue;
        const float world_off = (lamp.x - road_c) / (camera_depth_ / lamp.depth * x_scale_);
        // Horizontal extent over the rows the pool covers.
        float x0 = static_cast<float>(width_), x1 = 0.f;
        for (int y = y0; y <= y1; ++y) {
            const float d = row_depth_[static_cast<size_t>(y)];
            const float dz = d - lamp.depth;
            if (d <= 0.f || std::abs(dz) >= lamp.reach) continue;
            const float px = camera_depth_ / d * x_scale_;
            const float cx = row_center_x_[static_cast<size_t>(y)] + world_off * px;
            const float half = std::sqrt(lamp.reach * lamp.reach - dz * dz) * px;
            x0 = std::min(x0, cx - half);
            x1 = std::max(x1, cx + half + 1.f);
        }
        x0 = std::max(x0, 0.f);
        x1 = std::min(x1, static_cast<float>(width_));
        if (x1 <= x0) continue;
        // Sodium yellow, headlight white, tail light red; the red only a glow.
        const float tint_g = lamp.glow == Glow::Street ? 0.85f : lamp.glow == Glow::Tail ? 0.35f : 1.f;
        const float tint_b = lamp.glow == Glow::Street ? 0.55f : lamp.glow == Glow::Tail ? 0.2f : 0.95f;
        const float strength = lamp.glow == Glow::Tail ? 0.85f : lamp.glow == Glow::Head ? 0.8f : 0.9f;
        push_light_quad(x0, static_cast<float>(y0), x1, static_cast<float>(y1 + 1), world_off, lamp.depth, lamp.reach,
                        strength * dark, tint_g, tint_b);
    }
    flush_light();
}

bool GlesRenderer::headlight_rows(const Beam& beam, float dark, float box[4]) {
    // Per row the cone of headlight_beam() (beam_rows), into lanes 2..4.
    rows_.resize(static_cast<size_t>(row_lanes) * static_cast<size_t>(height_) * 4);
    beam_rows(beam, dark, row_depth_, height_, beam_rows_);
    int y0 = height_, y1 = -1;
    float x0 = static_cast<float>(width_), x1 = 0.f;
    for (int y = 0; y < height_; ++y) {
        BeamRow row = beam_rows_[static_cast<size_t>(y)];
        if (row.k > 0.f && row.half > 0.f) {
            y0 = std::min(y0, y);
            y1 = std::max(y1, y);
            x0 = std::min(x0, row.mid - row.half);
            x1 = std::max(x1, row.mid + row.half + 1.f);
        } else {
            row = BeamRow{};
        }
        set_row(2, y, (row.mid + 32768.f) * 256.f);
        set_row(3, y, row.half * 256.f);
        set_row(4, y, row.k * 8388608.f);
    }
    box[0] = std::max(x0, 0.f);
    box[1] = static_cast<float>(y0);
    box[2] = std::min(x1, static_cast<float>(width_));
    box[3] = static_cast<float>(y1 + 1);
    return y1 >= y0 && box[2] > box[0];
}

void GlesRenderer::render(const Track& track, const RoadView& view, const SpriteSheet& sprites,
                          std::vector<RoadSprite>& objects, const RoadTheme& theme, const Daylight& light,
                          const Background* backdrop, float hour, const Beam* headlight,
                          const Weather* weather, const DrawList* overlay) {
    if (!program_ || !ensure_fbo()) return;
    present_tex_ = color_tex_;
    ensure_sprite_atlas(sprites);
    // Albedo at full day colour; night is a separate lightmap + composite pass.
    daylight_ = 1.f;
    fog_air_ = view.fog_air;
    window_wake_ = view.window_wake;
    camera_depth_ = view.camera_depth;
    direction_ = view.direction >= 0 ? 1 : -1;
    const int dir = direction_;
    x_scale_ = view.x_scale > 0.f ? view.x_scale : static_cast<float>(width_) / 2.f;
    const float horizon = view.horizon > 0.f ? view.horizon : static_cast<float>(height_) / 2.f;
    y_scale_ = view.y_scale > 0.f ? view.y_scale : horizon;

    const int n_segments = static_cast<int>(track.segments.size());
    const float seg_len = track.segment_length;
    const float base_z = view.position;
    const int base = track.index_at(base_z);
    const float base_percent = (base_z - static_cast<float>(base) * seg_len) / seg_len;
    const float cam_y = view.player_y + view.camera_height;
    float x = 0.f;
    float dx = -track.segment(base).curve * (dir > 0 ? base_percent : 1.f - base_percent) + view.yaw;
    float max_y = static_cast<float>(height_);
    float ceiling = 0.f;
    float mouth_left = 0.f, mouth_right = static_cast<float>(width_);
    const int count = std::min(view.draw_distance, n_segments);
    slices_.clear();
    slices_.reserve(static_cast<size_t>(count));
    row_depth_.assign(static_cast<size_t>(height_), 0.f);
    row_center_x_.assign(static_cast<size_t>(height_), 0.f);
    lamps_.clear();

    for (int n = 0; n < count; ++n) {
        const int index = ((base + dir * n) % n_segments + n_segments) % n_segments;
        const Segment& seg = track.segment(index);
        float loop = 0.f;
        const int track_len = n_segments;
        if (dir > 0 && index < base) loop = static_cast<float>(track_len) * seg_len;
        if (dir < 0 && index > base) loop = -static_cast<float>(track_len) * seg_len;
        const float cam_z = view.position - loop;
        const float cam_x = view.player_x * track.half_width_at(view.position + view.player_z) + view.shift;
        const float z1 = static_cast<float>(index) * seg_len;
        const float z2 = z1 + seg_len;
        Slice s;
        s.index = index;
        const int near = dir > 0 ? index : index + 1;
        project_point(s.p1, x, dir > 0 ? seg.y1 : seg.y2, dir > 0 ? z1 : z2, cam_x, cam_y, cam_z, view.camera_depth, dir,
                      width_, x_scale_, horizon, y_scale_, track.half_width(near));
        project_point(s.p2, x + dx, dir > 0 ? seg.y2 : seg.y1, dir > 0 ? z2 : z1, cam_x, cam_y, cam_z, view.camera_depth,
                      dir, width_, x_scale_, horizon, y_scale_, track.half_width(near + dir));
        x += dx;
        dx += seg.curve;
        s.clip = max_y;
        s.top = ceiling;
        s.left = mouth_left;
        s.right = mouth_right;
        s.fog = exp_fog(static_cast<float>(n) / static_cast<float>(count), view.fog_density);
        s.road_visible = s.p1.cam_z > view.camera_depth && s.p2.y < s.p1.y && s.p2.y < max_y;
        if (s.road_visible) {
            // Tunnel ceiling hides what lies beyond above it; mouths restrict the
            // horizontal aperture for farther slices (same as RoadRenderer).
            const float far_ceiling = s.p2.y - s.p2.scale * tunnel_height * y_scale_;
            if (seg.tunnel) ceiling = std::max(ceiling, far_ceiling);
            const bool way_in = seg.tunnel && !track.segment(index - dir).tunnel;
            const bool way_out = seg.tunnel && !track.segment(index + dir).tunnel;
            if (way_in || way_out) {
                const ScreenPoint& mouth = way_out ? s.p2 : s.p1;
                const float half = mouth.w * tunnel_half_width; // local road half-width (road_scale)
                const float x0 = mouth.x - half, x1 = mouth.x + half;
                const float mouth_top = mouth.y - mouth.scale * tunnel_height * y_scale_;
                ceiling = std::max(ceiling, mouth_top);
                mouth_left = std::max(mouth_left, x0);
                mouth_right = std::min(mouth_right, x1);
            }
            const int y0 = std::max(0, pixel_edge(s.p2.y));
            const int y1 = std::min(height_, pixel_edge(std::min(s.p1.y, max_y)));
            for (int y = y0; y < y1; ++y) {
                const float t = (static_cast<float>(y) + 0.5f - s.p1.y) / (s.p2.y - s.p1.y);
                const float inv = 1.f / s.p1.cam_z + t * (1.f / s.p2.cam_z - 1.f / s.p1.cam_z);
                row_depth_[static_cast<size_t>(y)] = inv > 0.f ? 1.f / inv : 0.f;
                const float cx = (s.p1.x / s.p1.cam_z + t * (s.p2.x / s.p2.cam_z - s.p1.x / s.p1.cam_z))
                                 * (inv > 0.f ? 1.f / inv : 0.f);
                row_center_x_[static_cast<size_t>(y)] = cx;
            }
            max_y = s.p2.y;
        }
        slices_.push_back(s);
    }

    for (RoadSprite& o : objects) o.z = track.wrap(o.z);
    std::stable_sort(objects.begin(), objects.end(), [](const RoadSprite& a, const RoadSprite& b) { return a.z < b.z; });

    // GL frame into the internal FBO
    Color air = fog_air_;
    if (theme.haze >= 0.99f || theme.fog_density >= 80.f) {
        air = theme.fog;
    }
    int prev_fbo = 0;
    if (g.GetIntegerv) g.GetIntegerv(GL_FRAMEBUFFER_BINDING_, &prev_fbo);
    g.BindFramebuffer(GL_FRAMEBUFFER_, fbo_);
    g.Viewport(0, 0, width_, height_);
    g.ClearColor(air.r / 255.f, air.g / 255.f, air.b / 255.f, 1.f);
    // Depth stays 1 (bare ground and sky) until the sprite pass.
    g.DepthMask(1);
    g.Clear(GL_COLOR_BUFFER_BIT_ | GL_DEPTH_BUFFER_BIT_);
    g.Disable(GL_DEPTH_TEST_);
    scene_blend();
    g.UseProgram(program_);
    g.Uniform2f(u_screen_, static_cast<float>(width_), static_cast<float>(height_));
    depth_z_ = sprite_z;
    g.Uniform1f(u_z_, depth_z_);
    if (g.Uniform3f && u_fog_air_ >= 0) {
        g.Uniform3f(u_fog_air_, fog_air_.r / 255.f, fog_air_.g / 255.f, fog_air_.b / 255.f);
    }

    clear_batch();
    solid_.reserve(std::max(solid_.capacity(), static_cast<size_t>(48 * 1024)));
    textured_.reserve(std::max(textured_.capacity(), static_cast<size_t>(16 * 1024)));
    {
        frame_stats::Scope sky(frame_stats::Phase::GlesBackdrop);
        draw_backdrop(theme, backdrop, hour, horizon);
    }
    // CPU clip per slice (same rect as software set_clip) — no GL scissor, so
    // the whole road stays in one solid batch even when max_y changes every hill.
    {
        frame_stats::Scope road(frame_stats::Phase::GlesRoad);
        for (const Slice& s : slices_) {
            if (!s.road_visible) continue;
            const int clip_x0 = std::max(0, static_cast<int>(s.left));
            const int clip_x1 = std::min(width_, static_cast<int>(std::ceil(s.right)));
            const int clip_y0 = std::max(0, pixel_edge(s.top));
            const int clip_y1 = std::min(height_, clip_row(s.clip));
            if (clip_x1 > clip_x0 && clip_y1 > clip_y0)
                set_draw_clip(clip_x0, clip_y0, clip_x1, clip_y1);
            else
                clear_draw_clip();
            draw_segment(track, s, theme);
        }
        clear_draw_clip();
        flush_solid();
    }

    {
        frame_stats::Scope spr(frame_stats::Phase::GlesSprites);
        // Everything standing on the ground writes depth, for the lightmap.
        g.Enable(GL_DEPTH_TEST_);
        g.DepthFunc(GL_ALWAYS_);
        draw_sprites(track, sprites, objects);
        flush_textured();
        flush_solid();
        set_depth(sprite_z);
        // Over the road and cars: sparks, spray, dust, the nitro flame (as
        // standing on the ground, for the lights); the cockpit over the weather
        // and out of the headlights.
        if (overlay) {
            draw_list(*overlay, 0, sprite_z, true);
            use_scene_program();
        }
        if (weather) draw_weather(*weather);
        flush_solid();
        if (overlay) draw_list(*overlay, 1, player_z, true);
        g.Disable(GL_DEPTH_TEST_);
    }

    present_tex_ = color_tex_;
    // As apply_daylight(): nothing to do in plain daylight.
    if (light.level < 0.999f || light.glow > 0.001f) apply_night(light, headlight);
    if (!backdrop_mirror_) // the main view's counts, not the mirror's
        frame_stats::set_scene_counts(static_cast<int>(slices_.size()), static_cast<int>(objects.size()),
                                      static_cast<int>(lamps_.size()), true, width_ * height_);



    g.BindFramebuffer(GL_FRAMEBUFFER_, static_cast<unsigned>(prev_fbo));
}

} // namespace racer
