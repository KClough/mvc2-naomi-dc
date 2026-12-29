/*
 * crt_gl.c  The picture as a CRT shows it (the RG DS Plus builds' CRT LOOK), in SDL's OpenGL renderer's context: SDL's
 * texture of the picture drawn by a shader in place of SDL_RenderTexture, the GL's state put back after. The lines are
 * 15 kHz's, two of the picture's 480 rows each, smooth so that they stay even where one isn't a whole number of the
 * window's rows, thinner in the dark; and a mask of two columns
 */
#if defined(PORT_RGDS) || defined(CVS2_RGDS)

#include <SDL3/SDL_opengl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crt_gl.h"
#include "naomi_host.h"

#define CRT_FUNCS(X)                                                                                                   \
    X(void, BindTexture, (GLenum, GLuint))                                                                             \
    X(void, GetTexParameteriv, (GLenum, GLenum, GLint*))                                                               \
    X(void, TexParameteri, (GLenum, GLenum, GLint))                                                                    \
    X(void, Viewport, (GLint, GLint, GLsizei, GLsizei))                                                                \
    X(void, Enable, (GLenum))                                                                                          \
    X(void, Disable, (GLenum))                                                                                         \
    X(GLboolean, IsEnabled, (GLenum))                                                                                  \
    X(void, GetIntegerv, (GLenum, GLint*))                                                                             \
    X(void, DrawArrays, (GLenum, GLint, GLsizei))                                                                      \
    X(void, ReadPixels, (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void*))                                       \
    X(void, ActiveTexture, (GLenum))                                                                                   \
    X(void, GenVertexArrays, (GLsizei, GLuint*))                                                                       \
    X(void, BindVertexArray, (GLuint))                                                                                 \
    X(GLuint, CreateShader, (GLenum))                                                                                  \
    X(void, ShaderSource, (GLuint, GLsizei, const GLchar* const*, const GLint*))                                       \
    X(void, CompileShader, (GLuint))                                                                                   \
    X(void, GetShaderiv, (GLuint, GLenum, GLint*))                                                                     \
    X(GLuint, CreateProgram, (void))                                                                                   \
    X(void, AttachShader, (GLuint, GLuint))                                                                            \
    X(void, LinkProgram, (GLuint))                                                                                     \
    X(void, GetProgramiv, (GLuint, GLenum, GLint*))                                                                    \
    X(void, UseProgram, (GLuint))                                                                                      \
    X(GLint, GetUniformLocation, (GLuint, const GLchar*))                                                              \
    X(void, Uniform1i, (GLint, GLint))                                                                                 \
    X(void, Uniform4f, (GLint, GLfloat, GLfloat, GLfloat, GLfloat))

static struct {
#define MEMBER(ret, name, args) ret(APIENTRY* name) args;
    CRT_FUNCS(MEMBER)
#undef MEMBER
} gl;

static const char* const words[] = { "off", "light", "strong" };
static int look, state;     /* state: 0 not tried, 1 ready, -1 failed */
static GLuint program, vao;
static GLint at_rect, at_size, at_look;

/* a strip of four corners by the vertex's number, over rect (x0, y0, x1, y1 in clip space); at: in the picture's texels */
static const char vertex_src[] = "#version 130\n"
                                 "uniform vec4 rect;\n"
                                 "uniform vec4 size;\n"
                                 "out vec2 at;\n"
                                 "void main() {\n"
                                 "    vec2 c = vec2(float(gl_VertexID & 1), float(gl_VertexID >> 1));\n"
                                 "    at = vec2(c.x, 1.0 - c.y) * size.xy;\n"
                                 "    gl_Position = vec4(mix(rect.xy, rect.zw, c), 0.0, 1.0);\n"
                                 "}\n";
static const char fragment_src[] =
    "#version 130\n"
    "uniform sampler2D tex;\n"
    "uniform vec4 size;\n"  /* the picture's texels; half turns of a line a texel row */
    "uniform vec4 look;\n"  /* the lines' depth, the mask's */
    "in vec2 at;\n"
    "out vec4 colour;\n"
    "void main() {\n"
    "    vec2 edge = floor(at + 0.5);\n"
    "    vec2 p = edge + clamp((at - edge) * 1.4, -0.5, 0.5);\n"   /* (between smooth and sharp) */
    "    vec3 c = texture(tex, clamp(p, vec2(0.5), size.xy - 0.5) / size.xy).rgb;\n"
    "    float light = max(c.r, max(c.g, c.b));\n"
    "    c *= 1.0 - look.x * (1.0 - 0.5 * light) * cos(3.14159265 * size.z * at.y);\n"
    "    float odd = mod(floor(gl_FragCoord.x), 2.0);\n"
    "    c *= (1.0 + 0.5 * look.y) * (1.0 - look.y * vec3(odd, 1.0 - odd, odd));\n"
    "    colour = vec4(c, 1.0);\n"
    "}\n";

static GLuint shader(GLenum kind, const char* src) {
    GLuint s = gl.CreateShader(kind);
    GLint ok = 0;
    gl.ShaderSource(s, 1, &src, NULL);
    gl.CompileShader(s);
    gl.GetShaderiv(s, GL_COMPILE_STATUS, &ok);
    return ok ? s : 0;
}

static int start(void) {
    GLuint vs, fs;
    GLint ok = 0;
#define LOAD(ret, name, args)                                                                                          \
    *(void**)&gl.name = (void*)SDL_GL_GetProcAddress("gl" #name);                                                      \
    if (gl.name == NULL) {                                                                                             \
        return 0;                                                                                                      \
    }
    CRT_FUNCS(LOAD)
#undef LOAD
    vs = shader(GL_VERTEX_SHADER, vertex_src);
    fs = shader(GL_FRAGMENT_SHADER, fragment_src);
    if (vs == 0 || fs == 0) {
        return 0;
    }
    program = gl.CreateProgram();
    gl.AttachShader(program, vs);
    gl.AttachShader(program, fs);
    gl.LinkProgram(program);
    gl.GetProgramiv(program, GL_LINK_STATUS, &ok);
    at_rect = gl.GetUniformLocation(program, "rect");
    at_size = gl.GetUniformLocation(program, "size");
    at_look = gl.GetUniformLocation(program, "look");
    gl.GenVertexArrays(1, &vao);
    return ok;
}

const char* crt_word(void) {
    return words[look];
}

void crt_read(void) {
    const char* v = config_get("crt_look");
    int i, k = 0;
    for (i = 1; i < 3; i++) {
        k = v != NULL && strcmp(v, words[i]) == 0 ? i : k;
    }
    look = k;
}

void crt_turn(int way) {
    look = (look + way + 3) % 3;
    config_set("crt_look", words[look]);
}

int crt_draw(SDL_Renderer* renderer, SDL_Texture* t, const SDL_FRect* r) {
    static const float looks[3][2] = { { 0.0f, 0.0f }, { 0.30f, 0.10f }, { 0.55f, 0.22f } };
    static const GLenum caps[4] = { GL_BLEND, GL_SCISSOR_TEST, GL_DEPTH_TEST, GL_CULL_FACE };
    static int said = -1;
    const char* name = SDL_GetRendererName(renderer);
    SDL_PropertiesID props = t != NULL ? SDL_GetTextureProperties(t) : 0;
    GLuint tex = (GLuint)SDL_GetNumberProperty(props, SDL_PROP_TEXTURE_OPENGL_TEXTURE_NUMBER, 0);
    GLint was_program, was_vao, was_tex, was_unit, was_view[4], was_min, was_mag;
    int k = look, i, ww, wh;
    GLboolean was[4];

    if (k == 0 || state < 0 || tex == 0 || name == NULL || strcmp(name, "opengl") != 0 || r->w < 1 || r->h < 1 ||
        SDL_GetNumberProperty(props, SDL_PROP_TEXTURE_OPENGL_TEXTURE_TARGET_NUMBER, 0) != GL_TEXTURE_2D ||
        !SDL_GetRenderOutputSize(renderer, &ww, &wh)) {
        return 0;
    }
#ifdef CRT_TEST     /* nothing drawn till CRT_TEST_AT seconds in, then one picture of the window saved as a PPM */
    static int taken;
    const char* at_s = getenv("CRT_TEST_AT");
    if (at_s != NULL && (taken || SDL_GetTicks() < (Uint64)atoi(at_s) * 1000)) {
        return 1;
    }
#endif
    SDL_FlushRenderer(renderer);    /* its draws so far made, and what it knows of the GL's state forgotten */
    if (state == 0) {
        state = start() ? 1 : -1;
        host_log("crt: %s", state > 0 ? "its shader is ready" : "no shader, the picture stays as it is");
        if (state < 0) {
            return 0;
        }
    }
    if (k != said) {
        said = k;
        host_log("crt: drawn with look %s, %dx%d on %dx%d at %d,%d", words[k], t->w, t->h, (int)r->w, (int)r->h, (int)r->x,
                 (int)r->y);
    }
    gl.GetIntegerv(GL_CURRENT_PROGRAM, &was_program);
    gl.GetIntegerv(GL_VERTEX_ARRAY_BINDING, &was_vao);
    gl.GetIntegerv(GL_VIEWPORT, was_view);
    gl.GetIntegerv(GL_ACTIVE_TEXTURE, &was_unit);
    gl.ActiveTexture(GL_TEXTURE0);
    gl.GetIntegerv(GL_TEXTURE_BINDING_2D, &was_tex);
    for (i = 0; i < 4; i++) {
        was[i] = gl.IsEnabled(caps[i]);
        gl.Disable(caps[i]);
    }
    gl.BindTexture(GL_TEXTURE_2D, tex);
    gl.GetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, &was_min);
    gl.GetTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, &was_mag);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl.Viewport(0, 0, ww, wh);
    gl.UseProgram(program);
    gl.Uniform1i(gl.GetUniformLocation(program, "tex"), 0);
    gl.Uniform4f(at_rect, r->x / ww * 2 - 1, 1 - (r->y + r->h) / wh * 2, (r->x + r->w) / ww * 2 - 1, 1 - r->y / wh * 2);
    gl.Uniform4f(at_size, (float)t->w, (float)t->h, 480.0f / (float)t->h, 0.0f);
    gl.Uniform4f(at_look, looks[k][0], looks[k][1], 0.0f, 0.0f);
    gl.BindVertexArray(vao);
    gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    gl.BindVertexArray((GLuint)was_vao);
    gl.UseProgram((GLuint)was_program);
#ifdef CRT_TEST
    {
        if (at_s != NULL) {
            taken = 1;
            unsigned char* px = malloc((size_t)ww * wh * 4);
            FILE* f = fopen("/w/win.ppm", "wb");
            int x, y;
            gl.ReadPixels(0, 0, ww, wh, GL_RGBA, GL_UNSIGNED_BYTE, px);
            fprintf(f, "P6\n%d %d\n255\n", ww, wh);
            for (y = wh - 1; y >= 0; y--) {
                for (x = 0; x < ww; x++) {
                    fwrite(px + ((size_t)y * ww + x) * 4, 1, 3, f);
                }
            }
            fclose(f);
            free(px);
            host_log("crt: test picture written");
        }
    }
#endif
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, was_min);
    gl.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, was_mag);
    gl.BindTexture(GL_TEXTURE_2D, (GLuint)was_tex);
    gl.ActiveTexture((GLenum)was_unit);
    gl.Viewport(was_view[0], was_view[1], was_view[2], was_view[3]);
    for (i = 0; i < 4; i++) {
        if (was[i]) {
            gl.Enable(caps[i]);
        }
    }
    return 1;
}

#endif
