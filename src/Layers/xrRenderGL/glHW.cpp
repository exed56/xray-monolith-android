// glHW.cpp: implementation of the OpenGL specialisation of CHW.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#pragma hdrstop

#include "glHW.h"
#include "xr_effgamma.h"
#include "xrEngine/XR_IOConsole.h"
#include "xrEngine/xr_ioc_cmd.h"

#if defined(XR_PLATFORM_APPLE_IOS) || defined(XR_PLATFORM_ANDROID)
#include <SDL_syswm.h>
#include <unistd.h>
#include "xrCore/LocatorAPI.h"
#endif

#if defined(XR_PLATFORM_ANDROID)
#include <SDL_system.h>
#include <jni.h>
#include <atomic>
#include <chrono>
#include <thread>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <android/native_window.h>

// not present in every NDK's eglext.h; value from Khronos eglext.h
#ifndef EGL_LAST_FRAME_COMPLETE_ANDROID
#define EGL_LAST_FRAME_COMPLETE_ANDROID 0x3429
#endif

// Driver-stall watchdog: the Adreno stack occasionally blocks inside
// eglSwapBuffers indefinitely (observed as a full freeze that "unfreezes"
// after minimize+restore — i.e. after the EGL surface is destroyed and
// recreated). When no present completes for 4 s while the window is visible,
// recreate the activity surface from here so the game self-heals instead of
// waiting for the user to minimize it manually.
static std::atomic<u64> g_last_present_tick{ 0 };
// Qualcomm "silent present stall": eglSwapBuffers returns SUCCESS but the
// compositor never consumes the buffer queue (SurfaceFlinger spams
// "Buffer processing hung ... QTI frame early check" for one frame number
// while the engine keeps rendering into a dead layer). The blocking-swap
// watchdog above cannot see this mode — it only stalls when presents stop
// being CALLed. Present therefore also tracks compositor-side progress via
// EGL_ANDROID_frame_timestamps: EGL_LAST_FRAME_COMPLETE for the frame we
// just queued. When that timestamp stops advancing for 4 s while the app
// keeps swapping, kick the same Activity.recreate() self-heal.
static std::atomic<u64> g_last_frame_completed_tick{ 0 };
#if defined(XR_PLATFORM_ANDROID)
static u64 s_ppUpUs = 0, s_ppSwapUs = 0, s_ppFrames = 0;
inline u64 PpUsNow()
{
    return std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
#endif
static std::atomic<int> g_window_visible{ 1 }; // SDL_WINDOWEVENT watch keeps this fresh
static xray::render::RENDER_NAMESPACE::CHW* g_hw_for_watchdog = nullptr;

// Pin a stable display-timeline vote at the engine's cadence. Qualcomm
// SurfaceFlinger's "frame early check" has been observed to wedge a queued
// frame for ~90 s (screen frozen while the app keeps swapping) around a
// new-game world load; a panel refresh-rate flip mid-game is a known
// trigger for that path. The vote is advisory — ignored where unsupported.
static void PinDisplayRefreshRate(SDL_Window* window)
{
    if (!window)
        return;
    SDL_SysWMinfo wmi;
    SDL_VERSION(&wmi.version);
    if (!SDL_GetWindowWMInfo(window, &wmi) || !wmi.info.android.window)
        return;
    ANativeWindow* aw = wmi.info.android.window;
#if defined(__ANDROID_API__) && __ANDROID_API__ >= 30
    ANativeWindow_setFrameRateWithCategory(aw, 60.0f,
        ANATIVEWINDOW_FRAME_RATE_COMPATIBILITY_DEFAULT);
#elif defined(__ANDROID_API__) && __ANDROID_API__ >= 29
    ANativeWindow_setFrameRate(aw, 60.0f,
        ANATIVEWINDOW_FRAME_RATE_COMPATIBILITY_DEFAULT);
#endif
}

static int WindowEventWatch(void*, SDL_Event* e)
{
    if (e && e->type == SDL_WINDOWEVENT)
    {
        switch (e->window.event)
        {
        case SDL_WINDOWEVENT_SHOWN:
        case SDL_WINDOWEVENT_EXPOSED:
        case SDL_WINDOWEVENT_RESTORED:
            g_window_visible.store(1);
            if (g_hw_for_watchdog)
                PinDisplayRefreshRate(g_hw_for_watchdog->m_window);
            break;
        case SDL_WINDOWEVENT_HIDDEN:
        case SDL_WINDOWEVENT_MINIMIZED:
            g_window_visible.store(0);
            break;
        }
    }
    return 0;
}

static void PresentStallWatchdog()
{
    constexpr u64 STALL_MS = 4000;
    constexpr u64 KICK_COOLDOWN_MS = 45000;
    u64 last_kick = 0;
    for (;;)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        // Kick when EITHER counter goes stale: the swap-blocking mode freezes
        // last_present; the Qualcomm silent mode keeps swapping successfully
        // while the compositor never completes the frames (last_completed).
        const u64 lastPresent = g_last_present_tick.load();
        const u64 lastCompleted = g_last_frame_completed_tick.load();
        if (!lastPresent && !lastCompleted)
            continue; // nothing presented yet
        const u64 last = lastPresent && lastCompleted ?
            (lastPresent < lastCompleted ? lastPresent : lastCompleted) :
            (lastPresent ? lastPresent : lastCompleted);
        const u64 now = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        if (now - last < STALL_MS || now - last_kick < KICK_COOLDOWN_MS)
            continue;

        // only kick while the window is actually visible (tracked via the
        // event watch — calling SDL_GetWindowFlags here would deadlock on the
        // window mutex the spinning main thread holds)
        if (!g_hw_for_watchdog || !g_hw_for_watchdog->m_window || !g_window_visible.load())
            continue;

        Msg("* present: STALL %llu ms (swap=%llu completed=%llu) — recreating activity surface",
            (unsigned long long)(now - last),
            (unsigned long long)(now - lastPresent),
            (unsigned long long)(now - lastCompleted));
        last_kick = now;
        g_last_present_tick.store(now); // don't re-trigger while recreating
        g_last_frame_completed_tick.store(now);

        // scheduleRecreate() is a static on OpenXRayActivity that hops to the
        // UI thread (Activity.recreate() from a background thread throws).
        JNIEnv* env = (JNIEnv*)SDL_AndroidGetJNIEnv();
        if (!env)
            continue;
        jclass cls = env->FindClass("org/openxray/android/OpenXRayActivity");
        if (!cls)
        {
            if (env->ExceptionCheck())
                env->ExceptionClear();
            continue;
        }
        jmethodID mid = env->GetStaticMethodID(cls, "scheduleRecreate", "()V");
        if (mid)
            env->CallStaticVoidMethod(cls, mid);
        if (env->ExceptionCheck())
        {
            env->ExceptionClear();
            Msg("! present: recreate scheduling threw — cleared");
        }
        env->DeleteLocalRef(cls);
    }
}
#endif

namespace
{
#if defined(XR_PLATFORM_APPLE_IOS) || defined(XR_PLATFORM_ANDROID)
// Upscaler selector (console: rs_upscaler): 0 = bilinear blit, 1 = FSR1 EASU,
// 2 = Snapdragon GSR v1 (single-pass upscale+sharpen, mediump),
// 3 = Snapdragon GSR v2 (temporal, 2-pass fragment shaders; needs engine
// jitter + clipToPrevClip from device.cpp). Persisted in
// user.ltx like other console vars; the launcher's fsr= switch
// (g_launcher_fsr) remains the master gate for the whole upscale.
#if defined(XR_PLATFORM_ANDROID)
u32 g_upscaler = 2; // SGSR by default (user-tuned; launcher.cfg still overrides)
#else
u32 g_upscaler = 1;
#endif
// Post-upscale sharpening (console: rs_upscale_sharpness), 0..1: FSR skips the
// RCAS pass at 0, SGSR maps it onto edgeSharpness 1..3.
float g_upscale_sharpness = 0.5f;
// Flipped on the first Present, after the launcher's own choice has been
// applied. user.ltx runs after CreateDevice but before that frame, so
// rs_upscaler commands seen earlier take the value but must NOT be mirrored
// back into launcher.cfg — that would overwrite the launcher's selection with
// a stale persisted value.
bool g_upscale_startup_done = false;

// The token names double as localization keys (ui_mm_upscaler_* in
// openxray.xml), so GetStatus() persists "rs_upscaler FSR"-style values into
// user.ltx and the options combo shows translated text. "0"/"1"/"2" is
// accepted as well for user.ltx files written while the command was a plain
// integer.
static const xr_token qupscaler_token[] = {
    { "ui_mm_upscaler_off", 0 },
    { "FSR", 1 },
    { "SGSR", 2 },
    { "SGSR2", 3 },
    { nullptr, 0 },
};

// Mirror rs_upscaler into launcher.cfg (fsr= and upscaler= keys) so the
// launcher — which only reads that file — agrees with the game menu on the
// next run. Every other key (game_dir, renderer, driver_dir, plugin_dir, ...)
// is passed through untouched.
static void WriteLauncherUpscale(u32 v)
{
    constexpr pcstr cfgPath = "/storage/emulated/0/OpenXRay/_appdata_/launcher.cfg";
    xr_string in;
    if (FILE* f = fopen(cfgPath, "r"))
    {
        char buf[512];
        while (fgets(buf, sizeof(buf), f))
            in += buf;
        fclose(f);
    }

    const pcstr fsrVal = v ? "on" : "off";
    const pcstr upVal = v == 3 ? "sgsr2" : (v == 2 ? "sgsr" : (v == 1 ? "fsr" : "off"));

    xr_string out;
    bool haveFsr = false, haveUpscaler = false;
    for (size_t pos = 0; pos < in.size();)
    {
        const size_t eol = in.find('\n', pos);
        const size_t end = eol == xr_string::npos ? in.size() : eol + 1;
        const xr_string line = in.substr(pos, end - pos);
        pos = end;

        const size_t b = line.find_first_not_of(" \t\r");
        const size_t eq = b == xr_string::npos ? xr_string::npos : line.find('=', b);
        if (eq == xr_string::npos)
        {
            out += line;
            continue;
        }
        xr_string key = line.substr(b, eq - b);
        const size_t ke = key.find_last_not_of(" \t");
        if (ke != xr_string::npos)
            key.erase(ke + 1);

        if (!xr_stricmp(key.c_str(), "fsr"))
        {
            out += "fsr=";
            out += fsrVal;
            out += '\n';
            haveFsr = true;
        }
        else if (!xr_stricmp(key.c_str(), "upscaler"))
        {
            out += "upscaler=";
            out += upVal;
            out += '\n';
            haveUpscaler = true;
        }
        else
            out += line;
    }
    if (!haveFsr)
    {
        out += "fsr=";
        out += fsrVal;
        out += '\n';
    }
    if (!haveUpscaler)
    {
        out += "upscaler=";
        out += upVal;
        out += '\n';
    }

    if (FILE* f = fopen(cfgPath, "w"))
    {
        fwrite(out.data(), 1, out.size(), f);
        fclose(f);
        Msg("* upscale: launcher.cfg <- fsr=%s upscaler=%s", fsrVal, upVal);
    }
    else
        Msg("! upscale: cannot rewrite %s", cfgPath);
}

// rs_upscaler: token values plus the launcher.cfg mirror on live changes.
class CCC_UpscalerToken : public CCC_Token
{
public:
    CCC_UpscalerToken(pcstr N, u32* V, const xr_token* T) : CCC_Token(N, V, T) {}

    void Execute(pcstr args) override
    {
        u32 v = *value;
        bool found = false;
        if (args && args[0])
        {
            if (!xr_strcmp(args, "0")) { v = 0; found = true; }
            else if (!xr_strcmp(args, "1")) { v = 1; found = true; }
            else if (!xr_strcmp(args, "2")) { v = 2; found = true; }
            else if (!xr_strcmp(args, "3")) { v = 3; found = true; }
            else
            {
                for (const xr_token* tok = GetToken(); tok && tok->name; ++tok)
                {
                    if (!xr_stricmp(tok->name, args))
                    {
                        v = u32(tok->id);
                        found = true;
                        break;
                    }
                }
            }
        }
        if (!found)
        {
            InvalidSyntax();
            return;
        }
        *value = v;
        if (g_upscale_startup_done)
        {
            // Live change from the game menu / console: keep launcher.cfg (and
            // its fsr= gate) in sync. Startup-time commands only take the
            // value — the first Present applies the launcher's own choice.
            g_launcher_fsr = v != 0;
            WriteLauncherUpscale(v);
        }
    }
};

// FidelityFX Super Resolution 1.0 upscale (fsr_easu.ps + the AMD ffx sources
// in gamedata/shaders/gl/shared/fsr). The program is built lazily on first use.
GLuint s_fsr_program = 0;
GLint s_fsr_loc_image = -1, s_fsr_loc_in = -1, s_fsr_loc_out = -1;

// GPU readback diagnostics are opt-in: every probe costs synchronous
// glReadPixels (full pipeline flush) mid-frame — a real hitch source.
static bool fsr_dbg_enabled()
{
#if defined(XR_PLATFORM_ANDROID) || defined(XR_PLATFORM_APPLE_IOS)
    if (FILE* f = fopen("/storage/emulated/0/OpenXRay/_appdata_/fsr_dbg", "r"))
    {
        fclose(f);
        return true;
    }
    return false;
#else
    return true;
#endif
}

// Recursively expand the engine-style "#include \"path\"" directives.
static xr_string fsr_read_shader(const char* rel)
{
    string_path path;
    xr_strcpy(path, sizeof(path), rel);
    while (char* sep = strchr(path, '\\'))
        *sep = '/';
    xr_string full = "gamedata/shaders/gl/";
    full += path;

    IReader* r = FS.r_open(full.c_str());
    if (!r)
        return {};
    xr_string src((pcstr)r->pointer(), r->length());
    FS.r_close(r);

    xr_string out;
    size_t pos = 0;
    while (pos < src.size())
    {
        const size_t inc = src.find("#include", pos);
        if (inc == xr_string::npos)
        {
            out += src.substr(pos);
            break;
        }
        out += src.substr(pos, inc - pos);
        const size_t q0 = src.find('"', inc);
        const size_t q1 = q0 == xr_string::npos ? xr_string::npos : src.find('"', q0 + 1);
        if (q0 == xr_string::npos || q1 == xr_string::npos)
        {
            out += src.substr(inc);
            break;
        }
        const xr_string incName = src.substr(q0 + 1, q1 - q0 - 1);
        out += fsr_read_shader(incName.c_str());
        pos = q1 + 1;
    }
    return out;
}

static GLuint fsr_compile(GLenum type, const char* src)
{
    const GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, nullptr);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok)
    {
        char log[1024];
        glGetShaderInfoLog(sh, sizeof(log), nullptr, log);
        Msg("! FSR shader compile failed: %s", log);
        glDeleteShader(sh);
        return 0;
    }
    return sh;
}

static void FsrEnsureProgram()
{
    if (s_fsr_program)
        return;

    const char* vs = R"GLSL(#version 300 es
precision highp float;
in vec2 a_pos;
out vec2 v_tc;
void main(){ v_tc = a_pos * 0.5 + 0.5; gl_Position = vec4(a_pos, 0.0, 1.0); }
)GLSL";

    const xr_string psSrc = fsr_read_shader("fsr_easu.ps");
    if (psSrc.empty())
    {
        Msg("! FSR: fsr_easu.ps not found — FSR disabled");
        return;
    }

    const GLuint v = fsr_compile(GL_VERTEX_SHADER, vs);
    const GLuint f = fsr_compile(GL_FRAGMENT_SHADER, psSrc.c_str());
    if (!v || !f)
    {
        if (v) glDeleteShader(v);
        if (f) glDeleteShader(f);
        return;
    }
    const GLuint p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glBindAttribLocation(p, 0, "a_pos");
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    glDeleteShader(v);
    glDeleteShader(f);
    if (!ok)
    {
        char log[1024];
        glGetProgramInfoLog(p, sizeof(log), nullptr, log);
        Msg("! FSR program link failed: %s", log);
        glDeleteProgram(p);
        return;
    }
    s_fsr_program = p;
    s_fsr_loc_image = glGetUniformLocation(p, "s_image");
    s_fsr_loc_in = glGetUniformLocation(p, "u_input_size");
    s_fsr_loc_out = glGetUniformLocation(p, "u_output_size");
    Msg("* FSR: program ready");
}

// RCAS (robust contrast-adaptive sharpening) — the optional second FSR pass
// that sharpens the already-upscaled image; driven by rs_upscale_sharpness.
static GLuint s_rcas_program = 0;
static GLint s_rcas_loc_image = -1, s_rcas_loc_size = -1, s_rcas_loc_sharp = -1;
static int s_rcas_fail_count = 0;

// Intermediate target of the two-pass path (EASU renders here, RCAS reads it).
static GLuint s_rcas_tex = 0, s_rcas_fbo = 0;
static GLint s_rcas_tex_w = 0, s_rcas_tex_h = 0;

static void FsrRcasEnsureProgram()
{
    if (s_rcas_program || s_rcas_fail_count >= 3)
        return;

    const char* vs = R"GLSL(#version 300 es
precision highp float;
in vec2 a_pos;
out vec2 v_tc;
void main(){ v_tc = a_pos * 0.5 + 0.5; gl_Position = vec4(a_pos, 0.0, 1.0); }
)GLSL";

    const xr_string psSrc = fsr_read_shader("fsr_rcas.ps");
    if (psSrc.empty())
    {
        Msg("! FSR RCAS: fsr_rcas.ps not found — sharpening pass disabled");
        ++s_rcas_fail_count;
        return;
    }

    const GLuint v = fsr_compile(GL_VERTEX_SHADER, vs);
    const GLuint f = fsr_compile(GL_FRAGMENT_SHADER, psSrc.c_str());
    if (!v || !f)
    {
        if (v) glDeleteShader(v);
        if (f) glDeleteShader(f);
        ++s_rcas_fail_count;
        return;
    }
    const GLuint p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glBindAttribLocation(p, 0, "a_pos");
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    glDeleteShader(v);
    glDeleteShader(f);
    if (!ok)
    {
        char log[1024];
        glGetProgramInfoLog(p, sizeof(log), nullptr, log);
        Msg("! FSR RCAS program link failed: %s", log);
        glDeleteProgram(p);
        ++s_rcas_fail_count;
        return;
    }
    s_rcas_program = p;
    s_rcas_loc_image = glGetUniformLocation(p, "s_image");
    s_rcas_loc_size = glGetUniformLocation(p, "u_size");
    s_rcas_loc_sharp = glGetUniformLocation(p, "u_sharpness");
    Msg("* FSR: RCAS program ready");
}

// Returns false when the RCAS program is unavailable (compile failed) — the
// caller then falls back to the single-pass EASU path.
static bool EnsureRcasTarget(GLint w, GLint h)
{
    FsrRcasEnsureProgram();
    if (!s_rcas_program)
        return false;

    if (!s_rcas_tex)
    {
        glGenTextures(1, &s_rcas_tex);
        glBindTexture(GL_TEXTURE_2D, s_rcas_tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1, &s_rcas_fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, s_rcas_fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, s_rcas_tex, 0);
    }
    if (s_rcas_tex_w != w || s_rcas_tex_h != h)
    {
        glBindTexture(GL_TEXTURE_2D, s_rcas_tex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        s_rcas_tex_w = w;
        s_rcas_tex_h = h;
    }
    return true;
}

// Draw the scaled pFB color attachment into the window FB with the FSR EASU.
// The engine expects its GL state untouched between frames, so every piece of
// state this pass touches is saved and restored.
static GLuint s_fsr_vao = 0, s_fsr_vbo = 0;

// full-screen triangle shared by all upscale paths (kept alive so no bound
// VAO/VBO is deleted while bound — that would poison the engine's draws)
static void EnsureFsrFullscreenTri()
{
    if (s_fsr_vao)
        return;
    static const float verts[] = { -1.f, -1.f, 3.f, -1.f, -1.f, 3.f };
    glGenVertexArrays(1, &s_fsr_vao);
    glGenBuffers(1, &s_fsr_vbo);
    glBindVertexArray(s_fsr_vao);
    glBindBuffer(GL_ARRAY_BUFFER, s_fsr_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
}

static void FsrUpscale(GLuint screenFB, GLuint pFB, GLint dstW, GLint dstH)
{
    static int s_fsr_fail_count = 0;
    if (s_fsr_fail_count >= 3)
    {
        // repeated failed compiles stall every frame — give up for this session
        glBlitFramebuffer(0, 0, Device.dwWidth, Device.dwHeight,
                          0, 0, dstW, dstH, GL_COLOR_BUFFER_BIT, GL_LINEAR);
        return;
    }
    FsrEnsureProgram();
    if (!s_fsr_program)
    {
        ++s_fsr_fail_count;

        glBlitFramebuffer(0, 0, Device.dwWidth, Device.dwHeight,
                          0, 0, dstW, dstH, GL_COLOR_BUFFER_BIT, GL_LINEAR);
        return;
    }

    GLint prevVp[4];
    glGetIntegerv(GL_VIEWPORT, prevVp);
    GLboolean prevScissor = glIsEnabled(GL_SCISSOR_TEST);
    GLint prevScissorBox[4];
    glGetIntegerv(GL_SCISSOR_BOX, prevScissorBox);
    GLboolean prevDepth = glIsEnabled(GL_DEPTH_TEST);
    GLboolean prevDepthMask = GL_TRUE;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &prevDepthMask);
    GLboolean prevBlend = glIsEnabled(GL_BLEND);
    GLboolean prevCull = glIsEnabled(GL_CULL_FACE);
    GLboolean prevColorMask[4];
    glGetBooleanv(GL_COLOR_WRITEMASK, prevColorMask);
    GLint prevReadFB = 0, prevDrawFB = 0;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &prevReadFB);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &prevDrawFB);
    GLint prevProg = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg);
    GLint prevActiveTex = 0;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &prevActiveTex);
    GLint prevTex = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex);
    GLint prevSampler = 0;
    glGetIntegerv(GL_SAMPLER_BINDING, &prevSampler);
    GLint prevVao = 0;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao);
    GLint prevArrayBuf = 0;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &prevArrayBuf);

    // The engine renders the final image into pFB's color attachment, which is
    // a TEXTURE (base RT -> pFB chain), so sample it directly. The previous
    // glCopyTexSubImage2D here cost a full-frame copy every frame (plus an
    // extra tiler resolve on Adreno) for nothing. Fall back to the copy only
    // if the attachment turns out not to be a texture.
    GLuint srcTex = 0;
    {
        GLint attType = 0;
        glBindFramebuffer(GL_READ_FRAMEBUFFER, pFB);
        glGetFramebufferAttachmentParameteriv(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
            GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE, &attType);
        if (attType == GL_TEXTURE)
        {
            GLint attName = 0;
            glGetFramebufferAttachmentParameteriv(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME, &attName);
            srcTex = static_cast<GLuint>(attName);
            // EASU taps expect bilinear/edge-clamp sampling
            glBindTexture(GL_TEXTURE_2D, srcTex);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        }
    }
    static GLuint s_fsr_tex = 0;
    static GLint s_fsr_tex_w = 0, s_fsr_tex_h = 0;
    if (!srcTex)
    {
        // fallback: copy the read framebuffer into our own texture
        if (!s_fsr_tex)
        {
            glGenTextures(1, &s_fsr_tex);
            glBindTexture(GL_TEXTURE_2D, s_fsr_tex);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        }
        const GLint texW = Device.dwWidth, texH = Device.dwHeight;
        if (s_fsr_tex_w != texW || s_fsr_tex_h != texH)
        {
            glBindTexture(GL_TEXTURE_2D, s_fsr_tex);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, texW, texH, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
            s_fsr_tex_w = texW;
            s_fsr_tex_h = texH;
        }
        // pFB is bound as GL_READ_FRAMEBUFFER, so this copies the final frame.
        glBindTexture(GL_TEXTURE_2D, s_fsr_tex);
        glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, texW, texH);
        srcTex = s_fsr_tex;
    }

    // Optional RCAS sharpening (rs_upscale_sharpness > 0): EASU renders into
    // the intermediate target and RCAS sharpens that into the window FB. At
    // sharpness 0 — or when the RCAS program failed to compile — the EASU
    // output goes straight to the window (the original single-pass look).
    const bool doRcas = g_upscale_sharpness > 0.f && EnsureRcasTarget(dstW, dstH);

    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, doRcas ? s_rcas_fbo : screenFB);
    glViewport(0, 0, dstW, dstH);

    // The engine leaves the scissor/depth/blend state from the last pass; the
    // full-screen draw must not be clipped or blended.
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    glUseProgram(s_fsr_program);
    glActiveTexture(GL_TEXTURE0);
    // The engine's sampler objects may force mipmap filters; the source has
    // no mips, so sampling would return black. Unbind them on unit 0 so the
    // texture's own LINEAR/CLAMP state is used.
    glBindSampler(0, 0);
    glBindTexture(GL_TEXTURE_2D, srcTex);
    if (s_fsr_loc_image >= 0)
        glUniform1i(s_fsr_loc_image, 0);
    if (s_fsr_loc_in >= 0)
        glUniform2f(s_fsr_loc_in, float(Device.dwWidth), float(Device.dwHeight));
    if (s_fsr_loc_out >= 0)
        glUniform2f(s_fsr_loc_out, float(dstW), float(dstH));

    EnsureFsrFullscreenTri();
    glBindVertexArray(s_fsr_vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    if (doRcas)
    {
        // viewport / disabled states from the EASU draw still hold; only the
        // target, program and source texture change for the second pass.
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, screenFB);
        glUseProgram(s_rcas_program);
        glActiveTexture(GL_TEXTURE0);
        glBindSampler(0, 0);
        glBindTexture(GL_TEXTURE_2D, s_rcas_tex);
        if (s_rcas_loc_image >= 0)
            glUniform1i(s_rcas_loc_image, 0);
        if (s_rcas_loc_size >= 0)
            glUniform2f(s_rcas_loc_size, float(dstW), float(dstH));
        // FsrRcasCon takes sharpness in halving stops (0 = maximum), so the
        // 0..1 slider maps inverted: right = sharper.
        if (s_rcas_loc_sharp >= 0)
            glUniform1f(s_rcas_loc_sharp, (1.f - g_upscale_sharpness) * 2.f);
        glDrawArrays(GL_TRIANGLES, 0, 3);
    }

    // FSR diag: read several points from the copied texture, the draw output
    // and the pFB, to localise the crop.
    // DISABLED by default: each point costs a synchronous glReadPixels (full
    // pipeline flush x27 every 3 s) — a guaranteed periodic hitch during play.
    // Opt back in by touching _appdata_/fsr_dbg.
    {
        static const bool s_fsr_dbg_on = fsr_dbg_enabled();
        static u32 s_fsr_dbg_next = 0;
        if (s_fsr_dbg_on && Device.dwTimeGlobal >= s_fsr_dbg_next)
        {
            s_fsr_dbg_next = Device.dwTimeGlobal + 3000;
            const GLint texW = Device.dwWidth, texH = Device.dwHeight;
            static const GLint pts[][2] = {
                { 0, 0 }, { texW / 2, 0 }, { texW - 1, 0 },
                { 0, texH / 2 }, { texW / 2, texH / 2 }, { texW - 1, texH / 2 },
                { 0, texH - 1 }, { texW / 2, texH - 1 }, { texW - 1, texH - 1 },
            };
            GLuint fbo = 0;
            glGenFramebuffers(1, &fbo);
            glBindFramebuffer(GL_FRAMEBUFFER, fbo);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, s_fsr_tex, 0);
            for (const auto& p : pts)
            {
                GLubyte tx[4] = {};
                glReadPixels(p[0], p[1], 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, tx);
                glBindFramebuffer(GL_FRAMEBUFFER, screenFB);
                GLubyte scr[4] = {};
                glReadPixels(p[0] * dstW / texW, p[1] * dstH / texH, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, scr);
                glBindFramebuffer(GL_READ_FRAMEBUFFER, pFB);
                GLubyte pfb[4] = {};
                glReadPixels(p[0], p[1], 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pfb);
                glBindFramebuffer(GL_FRAMEBUFFER, fbo);
                Msg("* FSR dbg %d,%d: tex=(%u,%u,%u,%u) scr=(%u,%u,%u,%u) pfb=(%u,%u,%u,%u)",
                    int(p[0]), int(p[1]), tx[0], tx[1], tx[2], tx[3], scr[0], scr[1], scr[2], scr[3],
                    pfb[0], pfb[1], pfb[2], pfb[3]);
            }
            glDeleteFramebuffers(1, &fbo);
        }
    }

    // Restore the engine's state, in reverse order.
    glBindBuffer(GL_ARRAY_BUFFER, prevArrayBuf);
    glBindVertexArray(prevVao);
    glBindSampler(0, prevSampler);
    glBindTexture(GL_TEXTURE_2D, prevTex);
    glActiveTexture(prevActiveTex);
    glUseProgram(prevProg);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, prevDrawFB);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, prevReadFB);
    glColorMask(prevColorMask[0], prevColorMask[1], prevColorMask[2], prevColorMask[3]);
    if (prevCull)
        glEnable(GL_CULL_FACE);
    else
        glDisable(GL_CULL_FACE);
    if (prevBlend)
        glEnable(GL_BLEND);
    else
        glDisable(GL_BLEND);
    glDepthMask(prevDepthMask);
    if (prevDepth)
        glEnable(GL_DEPTH_TEST);
    else
        glDisable(GL_DEPTH_TEST);
    glScissor(prevScissorBox[0], prevScissorBox[1], prevScissorBox[2], prevScissorBox[3]);
    if (prevScissor)
        glEnable(GL_SCISSOR_TEST);
    else
        glDisable(GL_SCISSOR_TEST);
    glViewport(prevVp[0], prevVp[1], prevVp[2], prevVp[3]);
}

static GLuint s_sgsr_program = 0;
static GLint s_sgsr_loc_vp = -1;
static GLint s_sgsr_loc_sharp = -1;

static void SgsrEnsureProgram()
{
    static int s_fail_count = 0;
    if (s_fail_count >= 3)
        return; // stop retrying: repeated failed compiles stall every frame
    if (s_sgsr_program)
        return;

    const char* vs = R"GLSL(#version 300 es
precision highp float;
in vec2 a_pos;
out vec2 v_tc;
void main(){ v_tc = a_pos * 0.5 + 0.5; gl_Position = vec4(a_pos, 0.0, 1.0); }
)GLSL";

    const xr_string psSrc = fsr_read_shader("fsr_sgsr.ps");
    if (psSrc.empty())
    {
        Msg("! SGSR: fsr_sgsr.ps not found — falling back");
        ++s_fail_count;
        return;
    }

    const GLuint v = fsr_compile(GL_VERTEX_SHADER, vs);
    const GLuint f = fsr_compile(GL_FRAGMENT_SHADER, psSrc.c_str());
    if (!v || !f)
    {
        if (v) glDeleteShader(v);
        if (f) glDeleteShader(f);
        ++s_fail_count;
        return;
    }
    const GLuint p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glBindAttribLocation(p, 0, "a_pos");
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    glDeleteShader(v);
    glDeleteShader(f);
    if (!ok)
    {
        char log[1024];
        glGetProgramInfoLog(p, sizeof(log), nullptr, log);
        Msg("! SGSR program link failed: %s", log);
        glDeleteProgram(p);
        ++s_fail_count;
        return;
    }
    s_sgsr_program = p;
    s_sgsr_loc_vp = glGetUniformLocation(p, "ViewportInfo");
    s_sgsr_loc_sharp = glGetUniformLocation(p, "u_sharpness");
    Msg("* SGSR: program ready");
}

// Single-pass upscale+sharpen (SGSR v1 mobile). Source is sampled directly
// from pFB's color texture; falls back to plain blit when unavailable.
static void SgsrUpscale(GLuint screenFB, GLuint pFB, GLint dstW, GLint dstH)
{
    SgsrEnsureProgram();
    if (!s_sgsr_program || s_sgsr_loc_vp < 0)
    {
        glBlitFramebuffer(0, 0, Device.dwWidth, Device.dwHeight,
                          0, 0, dstW, dstH, GL_COLOR_BUFFER_BIT, GL_LINEAR);
        return;
    }

    GLint prevVp[4];
    glGetIntegerv(GL_VIEWPORT, prevVp);
    GLboolean prevScissor = glIsEnabled(GL_SCISSOR_TEST);
    GLint prevScissorBox[4];
    glGetIntegerv(GL_SCISSOR_BOX, prevScissorBox);
    GLboolean prevDepth = glIsEnabled(GL_DEPTH_TEST);
    GLboolean prevDepthMask = GL_TRUE;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &prevDepthMask);
    GLboolean prevBlend = glIsEnabled(GL_BLEND);
    GLboolean prevCull = glIsEnabled(GL_CULL_FACE);
    GLboolean prevColorMask[4];
    glGetBooleanv(GL_COLOR_WRITEMASK, prevColorMask);
    GLint prevDrawFB = 0;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &prevDrawFB);
    GLint prevProg = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg);
    GLint prevActiveTex = 0;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &prevActiveTex);
    GLint prevTex = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex);
    GLint prevSampler = 0;
    glGetIntegerv(GL_SAMPLER_BINDING, &prevSampler);
    GLint prevVao = 0;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao);
    GLint prevArrayBuf = 0;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &prevArrayBuf);

    // sample the final frame directly from pFB's color texture
    GLuint srcTex = 0;
    {
        GLint attType = 0;
        glBindFramebuffer(GL_READ_FRAMEBUFFER, pFB);
        glGetFramebufferAttachmentParameteriv(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
            GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE, &attType);
        if (attType == GL_TEXTURE)
        {
            GLint attName = 0;
            glGetFramebufferAttachmentParameteriv(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME, &attName);
            srcTex = static_cast<GLuint>(attName);
            glBindTexture(GL_TEXTURE_2D, srcTex);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        }
    }
    if (!srcTex)
    {
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, screenFB);
        glBlitFramebuffer(0, 0, Device.dwWidth, Device.dwHeight,
                          0, 0, dstW, dstH, GL_COLOR_BUFFER_BIT, GL_LINEAR);
        return;
    }

    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, screenFB);
    glViewport(0, 0, dstW, dstH);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    glUseProgram(s_sgsr_program);
    glUniform4f(s_sgsr_loc_vp,
        1.f / float(Device.dwWidth), 1.f / float(Device.dwHeight),
        float(Device.dwWidth), float(Device.dwHeight));
    // edgeSharpness = 1 + 2*rs_upscale_sharpness (0.5 reproduces the fixed
    // EdgeSharpness 2.0 this shader shipped with).
    if (s_sgsr_loc_sharp >= 0)
        glUniform1f(s_sgsr_loc_sharp, 1.f + 2.f * g_upscale_sharpness);
    glActiveTexture(GL_TEXTURE0);
    glBindSampler(0, 0);
    glBindTexture(GL_TEXTURE_2D, srcTex);

    // full-screen triangle: same static buffer the FSR path uses
    EnsureFsrFullscreenTri();
    glBindVertexArray(s_fsr_vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // restore engine state in reverse order
    glActiveTexture(prevActiveTex);
    glBindTexture(GL_TEXTURE_2D, prevTex);
    glBindSampler(0, prevSampler);
    glUseProgram(prevProg);
    glBindBuffer(GL_ARRAY_BUFFER, prevArrayBuf);
    glBindVertexArray(prevVao);
    glColorMask(prevColorMask[0], prevColorMask[1], prevColorMask[2], prevColorMask[3]);
    if (prevBlend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    if (prevCull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
    if (prevDepth) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    glDepthMask(prevDepthMask == GL_TRUE);
    if (prevScissor == GL_TRUE) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST);
    glScissor(prevScissorBox[0], prevScissorBox[1], prevScissorBox[2], prevScissorBox[3]);
    glViewport(prevVp[0], prevVp[1], prevVp[2], prevVp[3]);
    glBindFramebuffer(GL_FRAMEBUFFER, prevDrawFB);
}

// ---- SGSR2: Snapdragon GSR v2, temporal two-pass fragment-shader upscale ----
// Pass 1 (convert, render-size RGBA16F MDA): dilates depth, emits
// motion/depthclip/alpha. Pass 2 (upscale, display-size RGBA16F history
// ping-pong): resolves against the jitter-corrected history, Lanczos
// upsamples. Velocity stays zero -> reprojection uses the engine-published
// clipToPrevClip (xrEngine/device.cpp); per-object motion vectors later.
// Shader sources: res/gamedata/shaders/gl/sgsr2_*.ps (Qualcomm BSD-3,
// Vulkan qualifiers stripped). Jitter math mirrors the reference sample
// (SnapdragonStudios/adreno-gpu-vulkan-code-sample-framework, sgsr2).
static GLuint s_sgsr2_conv = 0, s_sgsr2_up = 0;
static GLuint s_sgsr2_ubo = 0;
static GLuint s_sgsr2_mdaTex = 0, s_sgsr2_mdaFbo = 0;
static GLuint s_sgsr2_histTex[2] = { 0, 0 }, s_sgsr2_histFbo[2] = { 0, 0 };
static GLuint s_sgsr2_velTex = 0, s_sgsr2_velFbo = 0;
static GLint s_sgsr2_mdaW = 0, s_sgsr2_mdaH = 0;
static GLint s_sgsr2_histW = 0, s_sgsr2_histH = 0;
static int s_sgsr2_hist = 0, s_sgsr2_still = 0, s_sgsr2_fail = 0;

// std140 mirror of the Params block in sgsr2_convert.ps / sgsr2_upscale.ps
struct Sgsr2Params
{
    float clipToPrevClip[16];
    float renderSize[2];
    float outputSize[2];
    float renderSizeRcp[2];
    float outputSizeRcp[2];
    float jitterOffset[2];
    float scaleRatio[2];
    float cameraFovAngleHor;
    float minLerpContribution;
    float reset;
    uint32_t bSameCamera;
};
static_assert(sizeof(Sgsr2Params) == 128);

static GLuint Sgsr2MakeTex(GLint w, GLint h, GLint internal, GLenum fmt, GLenum type)
{
    GLuint t = 0;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    glTexImage2D(GL_TEXTURE_2D, 0, internal, w, h, 0, fmt, type, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);
    return t;
}

static void Sgsr2ClearTex(GLuint tex, GLint w, GLint h, GLuint fbo)
{
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glViewport(0, 0, w, h);
    glClearColor(0.f, 0.f, 0.f, 0.f);
    glClear(GL_COLOR_BUFFER_BIT);
}

static void Sgsr2Ensure(GLint renderW, GLint renderH, GLint dstW, GLint dstH)
{
    if (s_sgsr2_fail >= 3)
        return;
    if (!s_sgsr2_conv)
    {
        static const char* vsSrc = R"GLSL(#version 320 es
precision highp float;
in vec2 a_pos;
out vec2 texCoord;
void main(){ texCoord = a_pos * 0.5 + 0.5; gl_Position = vec4(a_pos, 0.0, 1.0); }
)GLSL";
        const xr_string convSrc = fsr_read_shader("sgsr2_convert.ps");
        const xr_string upSrc = fsr_read_shader("sgsr2_upscale.ps");
        if (convSrc.empty() || upSrc.empty())
        {
            Msg("! SGSR2: sgsr2_convert.ps / sgsr2_upscale.ps not found");
            ++s_sgsr2_fail;
            return;
        }
        const GLuint v = fsr_compile(GL_VERTEX_SHADER, vsSrc);
        const GLuint c = fsr_compile(GL_FRAGMENT_SHADER, convSrc.c_str());
        const GLuint u = fsr_compile(GL_FRAGMENT_SHADER, upSrc.c_str());
        if (!v || !c || !u)
        {
            if (v) glDeleteShader(v);
            if (c) glDeleteShader(c);
            if (u) glDeleteShader(u);
            ++s_sgsr2_fail;
            return;
        }
        GLuint pc = glCreateProgram(), pu = glCreateProgram();
        glAttachShader(pc, v); glAttachShader(pc, c);
        glAttachShader(pu, v); glAttachShader(pu, u);
        glLinkProgram(pc); glLinkProgram(pu);
        glDeleteShader(v); glDeleteShader(c); glDeleteShader(u);
        GLint okC = 0, okU = 0;
        glGetProgramiv(pc, GL_LINK_STATUS, &okC);
        glGetProgramiv(pu, GL_LINK_STATUS, &okU);
        if (!okC || !okU)
        {
            Msg("! SGSR2: program link failed (convert %d, upscale %d)", okC, okU);
            if (okC == 0) glDeleteProgram(pc);
            if (okU == 0) glDeleteProgram(pu);
            ++s_sgsr2_fail;
            return;
        }
        s_sgsr2_conv = pc;
        s_sgsr2_up = pu;
        glGenBuffers(1, &s_sgsr2_ubo);
        glBindBuffer(GL_UNIFORM_BUFFER, s_sgsr2_ubo);
        glBufferData(GL_UNIFORM_BUFFER, sizeof(Sgsr2Params), nullptr, GL_DYNAMIC_DRAW);
        Msg("* SGSR2: programs ready");
    }
    if (!s_sgsr2_mdaTex)
    {
        s_sgsr2_mdaTex = Sgsr2MakeTex(renderW, renderH, GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT);
        glGenFramebuffers(1, &s_sgsr2_mdaFbo);
        glBindFramebuffer(GL_FRAMEBUFFER, s_sgsr2_mdaFbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, s_sgsr2_mdaTex, 0);
        // zero velocity -> the convert shader takes the clipToPrevClip
        // reprojection path instead of decoded motion vectors
        s_sgsr2_velTex = Sgsr2MakeTex(renderW, renderH, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE);
        glGenFramebuffers(1, &s_sgsr2_velFbo);
        glBindFramebuffer(GL_FRAMEBUFFER, s_sgsr2_velFbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, s_sgsr2_velTex, 0);
        Sgsr2ClearTex(s_sgsr2_velTex, renderW, renderH, s_sgsr2_velFbo);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
    else if (s_sgsr2_mdaTex && (s_sgsr2_mdaW != renderW || s_sgsr2_mdaH != renderH))
    {
        glBindTexture(GL_TEXTURE_2D, s_sgsr2_mdaTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, renderW, renderH, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
        glBindTexture(GL_TEXTURE_2D, s_sgsr2_velTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, renderW, renderH, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        Sgsr2ClearTex(s_sgsr2_velTex, renderW, renderH, s_sgsr2_velFbo);
    }
    s_sgsr2_mdaW = renderW; s_sgsr2_mdaH = renderH;

    if (!s_sgsr2_histTex[0])
    {
        for (int i = 0; i < 2; ++i)
        {
            s_sgsr2_histTex[i] = Sgsr2MakeTex(dstW, dstH, GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT);
            glGenFramebuffers(1, &s_sgsr2_histFbo[i]);
            glBindFramebuffer(GL_FRAMEBUFFER, s_sgsr2_histFbo[i]);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, s_sgsr2_histTex[i], 0);
            Sgsr2ClearTex(s_sgsr2_histTex[i], dstW, dstH, s_sgsr2_histFbo[i]);
        }
        s_sgsr2_hist = 0;
        s_sgsr2_still = 0;
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
    else if (s_sgsr2_histW != dstW || s_sgsr2_histH != dstH)
    {
        for (int i = 0; i < 2; ++i)
        {
            glBindTexture(GL_TEXTURE_2D, s_sgsr2_histTex[i]);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, dstW, dstH, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
            Sgsr2ClearTex(s_sgsr2_histTex[i], dstW, dstH, s_sgsr2_histFbo[i]);
        }
        s_sgsr2_still = 0;
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }
    s_sgsr2_histW = dstW; s_sgsr2_histH = dstH;
}

// Temporal upscale: src is pFB's color texture, output is blitted into
// screenFB at display size. Falls back to SGSR v1 when resources fail.
static void Sgsr2Upscale(GLuint screenFB, GLuint pFB, GLint dstW, GLint dstH)
{
    const GLint renderW = GLint(Device.dwWidth), renderH = GLint(Device.dwHeight);
    Sgsr2Ensure(renderW, renderH, dstW, dstH);
    if (!s_sgsr2_conv || !s_sgsr2_up || s_sgsr2_fail >= 3)
    {
        SgsrUpscale(screenFB, pFB, dstW, dstH);
        return;
    }

    // depth for the convert pass (main scene depth, not pFB's attachment)
    GLuint depthTex = 0;
    if (xray::render::RENDER_NAMESPACE::RImplementation.Target &&
        xray::render::RENDER_NAMESPACE::RImplementation.Target->rt_Base_Depth)
        depthTex = xray::render::RENDER_NAMESPACE::RImplementation.Target->rt_Base_Depth->pRT;
    if (!depthTex)
    {
        SgsrUpscale(screenFB, pFB, dstW, dstH);
        return;
    }

    // sample the final frame directly from pFB's color texture (SGSR1 path)
    GLuint srcTex = 0;
    {
        GLint attType = 0;
        glBindFramebuffer(GL_READ_FRAMEBUFFER, pFB);
        glGetFramebufferAttachmentParameteriv(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
            GL_FRAMEBUFFER_ATTACHMENT_OBJECT_TYPE, &attType);
        if (attType == GL_TEXTURE)
        {
            GLint attName = 0;
            glGetFramebufferAttachmentParameteriv(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME, &attName);
            srcTex = static_cast<GLuint>(attName);
        }
    }
    if (!srcTex)
    {
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, screenFB);
        glBlitFramebuffer(0, 0, renderW, renderH, 0, 0, dstW, dstH, GL_COLOR_BUFFER_BIT, GL_LINEAR);
        return;
    }

    const Sgsr2FrameState& fs = g_sgsr2_frame;

    // drop history on the first frame after enable and on any size change,
    // after a break in the eval chain (pause / background / activity
    // recreate / hitch > 400 ms) and around level precache: stale frames
    // reproject into garbage (OGSR-2's TakeHistoryReset for FSR resets on
    // exactly the same two conditions — a skipped-frame gap and loading)
    static bool s_firstRun = true;
    static GLint s_lastRW = 0, s_lastRH = 0, s_lastDW = 0, s_lastDH = 0;
    const bool sizeChanged = (s_lastRW != renderW || s_lastRH != renderH || s_lastDW != dstW || s_lastDH != dstH);
    s_lastRW = renderW; s_lastRH = renderH; s_lastDW = dstW; s_lastDH = dstH;
    static u64 s_lastEvalUs = 0;
    const u64 nowUs = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    const bool chainGap = s_lastEvalUs != 0 && nowUs - s_lastEvalUs > 400000;
    s_lastEvalUs = nowUs;
    static bool s_inPrecache = false;
    const bool precache = Device.dwPrecacheFrame != 0;
    const bool leftPrecache = s_inPrecache && !precache;
    s_inPrecache = precache;
    const bool reset = s_firstRun || sizeChanged || chainGap || precache || leftPrecache;
    s_firstRun = false;
    if (sizeChanged || chainGap || leftPrecache)
        s_sgsr2_still = 0;

    if (fs.bSameCamera)
    {
        if (s_sgsr2_still < 100000)
            ++s_sgsr2_still;
    }
    else
        s_sgsr2_still = 0;

    Sgsr2Params p{};
    memcpy(p.clipToPrevClip, fs.clipToPrevClip, sizeof(p.clipToPrevClip));
    p.renderSize[0] = float(renderW); p.renderSize[1] = float(renderH);
    p.outputSize[0] = float(dstW); p.outputSize[1] = float(dstH);
    p.renderSizeRcp[0] = 1.f / float(renderW); p.renderSizeRcp[1] = 1.f / float(renderH);
    p.outputSizeRcp[0] = 1.f / float(dstW); p.outputSizeRcp[1] = 1.f / float(dstH);
    p.jitterOffset[0] = fs.jitterX;
    p.jitterOffset[1] = fs.jitterY;
    p.scaleRatio[0] = float(dstW) / float(renderW);
    p.scaleRatio[1] = _min(20.f, powf(float(dstW) * float(dstH) / (float(renderW) * float(renderH)), 3.f));
    p.cameraFovAngleHor = fs.cameraFovAngleHor;
    p.minLerpContribution = s_sgsr2_still > 5 ? 0.3f : 0.f;
    p.reset = reset ? 1.f : 0.f;
    // while the engine has no valid prev matrix (bSameCamera == 0) the
    // reprojection is garbage: reject history until the camera settles
    p.bSameCamera = (!reset && fs.bSameCamera) ? 1u : 0u;

    // save engine GL state (same subset as the SGSR1 path)
    GLint prevVp[4]; glGetIntegerv(GL_VIEWPORT, prevVp);
    GLboolean prevScissor = glIsEnabled(GL_SCISSOR_TEST);
    GLint prevScissorBox[4]; glGetIntegerv(GL_SCISSOR_BOX, prevScissorBox);
    GLboolean prevDepth = glIsEnabled(GL_DEPTH_TEST);
    GLboolean prevDepthMask = GL_TRUE; glGetBooleanv(GL_DEPTH_WRITEMASK, &prevDepthMask);
    GLboolean prevBlend = glIsEnabled(GL_BLEND);
    GLboolean prevCull = glIsEnabled(GL_CULL_FACE);
    GLboolean prevColorMask[4]; glGetBooleanv(GL_COLOR_WRITEMASK, prevColorMask);
    GLint prevDrawFB = 0; glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &prevDrawFB);
    GLint prevReadFB = 0; glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &prevReadFB);
    GLint prevProg = 0; glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg);
    GLint prevActiveTex = 0; glGetIntegerv(GL_ACTIVE_TEXTURE, &prevActiveTex);
    GLint prevTex = 0; glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex);
    GLint prevVao = 0; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao);
    GLint prevArrayBuf = 0; glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &prevArrayBuf);

    glBindBuffer(GL_UNIFORM_BUFFER, s_sgsr2_ubo);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(Sgsr2Params), &p);
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, s_sgsr2_ubo);

    // depth must not be in compare mode for textureGather
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, depthTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    EnsureFsrFullscreenTri();
    glBindVertexArray(s_fsr_vao);

    // pass 1: convert -> MDA at render size
    glBindFramebuffer(GL_FRAMEBUFFER, s_sgsr2_mdaFbo);
    glViewport(0, 0, renderW, renderH);
    glUseProgram(s_sgsr2_conv);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, depthTex);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, s_sgsr2_velTex);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // pass 2: upscale -> history[dst] at display size
    const int histDst = s_sgsr2_hist ^ 1;
    glBindFramebuffer(GL_FRAMEBUFFER, s_sgsr2_histFbo[histDst]);
    glViewport(0, 0, dstW, dstH);
    glUseProgram(s_sgsr2_up);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, s_sgsr2_histTex[s_sgsr2_hist]);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, s_sgsr2_mdaTex);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, srcTex);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    s_sgsr2_hist = histDst;

    // resolve: history (display size) -> screen FB 1:1
    glBindFramebuffer(GL_READ_FRAMEBUFFER, s_sgsr2_histFbo[histDst]);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, screenFB);
    glBlitFramebuffer(0, 0, dstW, dstH, 0, 0, dstW, dstH, GL_COLOR_BUFFER_BIT, GL_LINEAR);

    // restore engine state in reverse order
    glActiveTexture(prevActiveTex);
    glBindTexture(GL_TEXTURE_2D, prevTex);
    glUseProgram(prevProg);
    glBindBuffer(GL_ARRAY_BUFFER, prevArrayBuf);
    glBindVertexArray(prevVao);
    glColorMask(prevColorMask[0], prevColorMask[1], prevColorMask[2], prevColorMask[3]);
    if (prevBlend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    if (prevCull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
    if (prevDepth) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    glDepthMask(prevDepthMask == GL_TRUE);
    if (prevScissor == GL_TRUE) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST);
    glScissor(prevScissorBox[0], prevScissorBox[1], prevScissorBox[2], prevScissorBox[3]);
    glViewport(prevVp[0], prevVp[1], prevVp[2], prevVp[3]);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, prevReadFB);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, prevDrawFB);
}
#endif
} // namespace

namespace xray::render::RENDER_NAMESPACE
{
CHW HW;

#if defined(XR_PLATFORM_ANDROID)
// Display gamma/brightness/contrast: SDL_SetWindowGammaRamp is a no-op on
// Android, so the CGammaControl IP (published by Update into g_disp_ip_*)
// is applied here instead — one pass over the finished frame, right before
// the swap. Identity when the user kept the 1/1/1 defaults.
static GLuint s_gamma_program = 0;
static GLint s_gamma_loc_ip = -1, s_gamma_loc_img = -1;
static GLuint s_gamma_tex = 0, s_gamma_fbo = 0;
static GLint s_gamma_w = 0, s_gamma_h = 0;

static void GammaEnsureProgram()
{
    if (s_gamma_program)
        return;

    const char* vs = R"GLSL(#version 300 es
precision highp float;
in vec2 a_pos;
out vec2 v_tc;
void main(){ v_tc = a_pos * 0.5 + 0.5; gl_Position = vec4(a_pos, 0.0, 1.0); }
)GLSL";

    // Same curve as CGammaControl::GenLUT, evaluated per fragment instead of
    // through a 256-entry window ramp: c = (C+.5)*pow(v,1/g) + (B-.5)*.5 - C*.5 + .25
    const char* fs = R"GLSL(#version 300 es
precision highp float;
in vec2 v_tc;
out vec4 o_color;
uniform sampler2D t_img;
uniform vec3 h_ip; // x = gamma, y = brightness, z = contrast
void main()
{
    vec4 s = texture(t_img, v_tc);
    float og = 1.0 / (h_ip.x + 1e-4);
    float B = h_ip.y * 0.5;
    float C = h_ip.z * 0.5;
    vec3 c = (C + 0.5) * pow(max(s.rgb, vec3(0.0)), vec3(og)) + (B - 0.5) * 0.5 - C * 0.5 + 0.25;
    o_color = vec4(clamp(c, 0.0, 1.0), s.a);
}
)GLSL";

    const GLuint v = fsr_compile(GL_VERTEX_SHADER, vs);
    const GLuint f = fsr_compile(GL_FRAGMENT_SHADER, fs);
    if (!v || !f)
    {
        if (v) glDeleteShader(v);
        if (f) glDeleteShader(f);
        return;
    }
    const GLuint p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glBindAttribLocation(p, 0, "a_pos");
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    glDeleteShader(v);
    glDeleteShader(f);
    if (!ok)
    {
        char log[1024];
        glGetProgramInfoLog(p, sizeof(log), nullptr, log);
        Msg("! gamma program link failed: %s", log);
        glDeleteProgram(p);
        return;
    }
    s_gamma_program = p;
    s_gamma_loc_ip = glGetUniformLocation(p, "h_ip");
    s_gamma_loc_img = glGetUniformLocation(p, "t_img");
    Msg("* gamma: program ready (ip %.2f/%.2f/%.2f)", g_disp_ip_gamma, g_disp_ip_brightness, g_disp_ip_contrast);
}

static void ApplyDisplayGamma(GLuint screenFB, GLint dstW, GLint dstH)
{
    const float G = g_disp_ip_gamma, B = g_disp_ip_brightness, C = g_disp_ip_contrast;
    if (fabsf(G - 1.f) < 1e-4f && fabsf(B - 1.f) < 1e-4f && fabsf(C - 1.f) < 1e-4f)
        return;
    GammaEnsureProgram();
    if (!s_gamma_program)
        return;

    // The corrected source cannot be the framebuffer being drawn to, so the
    // finished frame is copied into a reusable texture first.
    if (!s_gamma_fbo)
    {
        glGenTextures(1, &s_gamma_tex);
        glGenFramebuffers(1, &s_gamma_fbo);
        s_gamma_w = s_gamma_h = 0;
    }
    if (s_gamma_w != dstW || s_gamma_h != dstH)
    {
        glBindTexture(GL_TEXTURE_2D, s_gamma_tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, dstW, dstH, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glBindFramebuffer(GL_FRAMEBUFFER, s_gamma_fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, s_gamma_tex, 0);
        s_gamma_w = dstW;
        s_gamma_h = dstH;
    }

    GLint prevVp[4];
    glGetIntegerv(GL_VIEWPORT, prevVp);
    GLboolean prevScissor = glIsEnabled(GL_SCISSOR_TEST);
    GLint prevScissorBox[4];
    glGetIntegerv(GL_SCISSOR_BOX, prevScissorBox);
    GLboolean prevDepth = glIsEnabled(GL_DEPTH_TEST);
    GLboolean prevDepthMask = GL_TRUE;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &prevDepthMask);
    GLboolean prevBlend = glIsEnabled(GL_BLEND);
    GLboolean prevCull = glIsEnabled(GL_CULL_FACE);
    GLboolean prevColorMask[4];
    glGetBooleanv(GL_COLOR_WRITEMASK, prevColorMask);
    GLint prevReadFB = 0, prevDrawFB = 0;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &prevReadFB);
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &prevDrawFB);
    GLint prevProg = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg);
    GLint prevActiveTex = 0;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &prevActiveTex);
    GLint prevTex = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex);
    GLint prevSampler = 0;
    glGetIntegerv(GL_SAMPLER_BINDING, &prevSampler);
    GLint prevVao = 0;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao);
    GLint prevArrayBuf = 0;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &prevArrayBuf);

    // screen -> temp texture (same size, plain copy)
    glBindFramebuffer(GL_READ_FRAMEBUFFER, screenFB);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, s_gamma_fbo);
    glBlitFramebuffer(0, 0, dstW, dstH, 0, 0, dstW, dstH, GL_COLOR_BUFFER_BIT, GL_NEAREST);

    // temp texture -> screen with the correction applied
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, screenFB);
    glViewport(0, 0, dstW, dstH);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glUseProgram(s_gamma_program);
    glActiveTexture(GL_TEXTURE0);
    glBindSampler(0, 0);
    glBindTexture(GL_TEXTURE_2D, s_gamma_tex);
    if (s_gamma_loc_img >= 0)
        glUniform1i(s_gamma_loc_img, 0);
    if (s_gamma_loc_ip >= 0)
        glUniform3f(s_gamma_loc_ip, G, B, C);
    EnsureFsrFullscreenTri();
    glBindVertexArray(s_fsr_vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindBuffer(GL_ARRAY_BUFFER, prevArrayBuf);
    glBindVertexArray(prevVao);
    glBindSampler(0, prevSampler);
    glBindTexture(GL_TEXTURE_2D, prevTex);
    glActiveTexture(prevActiveTex);
    glUseProgram(prevProg);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, prevDrawFB);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, prevReadFB);
    glColorMask(prevColorMask[0], prevColorMask[1], prevColorMask[2], prevColorMask[3]);
    if (prevCull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
    if (prevBlend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    glDepthMask(prevDepthMask == GL_TRUE);
    if (prevDepth) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    glScissor(prevScissorBox[0], prevScissorBox[1], prevScissorBox[2], prevScissorBox[3]);
    if (prevScissor) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST);
    glViewport(prevVp[0], prevVp[1], prevVp[2], prevVp[3]);
}
#endif // XR_PLATFORM_ANDROID

// GLES minor version actually created (0/1/2 => ES 3.0/3.1/3.2). Set in
// CHW::CreateDevice; the shader compiler reads it to pick the GLSL ES version.
int g_gl_es_minor = 0;

void CALLBACK OnDebugCallback(GLenum /*source*/, GLenum /*type*/, GLuint id, GLenum severity, GLsizei /*length*/,
    const GLchar* message, const void* /*userParam*/)
{
    if (severity != GL_DEBUG_SEVERITY_NOTIFICATION)
        Log(message, id);
}

static_assert(std::is_same_v<decltype(&OnDebugCallback), GLDEBUGPROC>);

void UpdateVSync()
{
#if defined(XR_PLATFORM_ANDROID)
    // Presenting without vsync plus a huge fps_limit once wedged the
    // SurfaceFlinger BufferQueue (hundreds of presents/sec). The frame
    // limiter keeps the queue shallow, so honor the user's rs_v_sync choice;
    // vsync off + a sane fps_limit avoids both the wedge and the vsync
    // quantization penalty (a 38 ms frame presents at 50 ms with vsync on).
#endif
    if (psDeviceFlags.test(rsVSync))
    {
        // Try adaptive vsync first
        if (SDL_GL_SetSwapInterval(-1) == -1)
            SDL_GL_SetSwapInterval(1);
    }
    else
    {
        SDL_GL_SetSwapInterval(0);
    }
}

CHW::CHW()
{
    if (!ThisInstanceIsGlobal())
        return;

    Device.seqAppActivate.Add(this);
    Device.seqAppDeactivate.Add(this);
}

CHW::~CHW()
{
    if (!ThisInstanceIsGlobal())
        return;

    Device.seqAppActivate.Remove(this);
    Device.seqAppDeactivate.Remove(this);
}

void CHW::OnAppActivate()
{
    if (m_window)
    {
#if defined(XR_PLATFORM_APPLE_IOS) || defined(XR_PLATFORM_ANDROID)
        Msg("* iOS: app activate");
#else
        SDL_RestoreWindow(m_window);
#endif
    }
}

void CHW::OnAppDeactivate()
{
    if (m_window)
    {
#if defined(XR_PLATFORM_APPLE_IOS) || defined(XR_PLATFORM_ANDROID)
        // Desktop ALT-TAB behavior: minimize the fullscreen window on focus loss. On iOS
        // minimizing IS backgrounding — any transient resign-active (notification banner,
        // auto-lock during a long touch-less level load, control-center peek) would send
        // the app to background for good; the process then sits suspended (seen in a
        // JetsamEvent snapshot) and the user reads it as a crash. Never minimize here.
        Msg("* iOS: app deactivate");
#else
        if (psDeviceMode.WindowStyle == rsFullscreen || psDeviceMode.WindowStyle == rsFullscreenBorderless)
            SDL_MinimizeWindow(m_window);
#endif
    }
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
void CHW::CreateDevice(SDL_Window* hWnd)
{
    ZoneScoped;

    m_window = hWnd;

    R_ASSERT(m_window);

#if defined(XR_PLATFORM_ANDROID)
    // start the driver-stall watchdog once the window exists
    g_hw_for_watchdog = this;
    static bool s_watchdog_started = false;
    if (!s_watchdog_started)
    {
        s_watchdog_started = true;
        SDL_AddEventWatch(WindowEventWatch, nullptr);
        std::thread(PresentStallWatchdog).detach();
        Msg("* present: stall watchdog armed (4 s threshold)");
    }
    PinDisplayRefreshRate(m_window);
#endif

#if defined(XR_PLATFORM_ANDROID) || defined(XR_PLATFORM_APPLE_IOS)
    // Registered under its own guard (not the watchdog's): both commands must
    // exist before user.ltx is executed and before the options menu opens.
    // rs_upscaler persists in user.ltx like other console vars; the launcher's
    // own choice is applied on the first Present, after user.ltx.
    static bool s_upscale_cmds_registered = false;
    if (!s_upscale_cmds_registered)
    {
        s_upscale_cmds_registered = true;
        Console->AddCommand(xr_new<CCC_UpscalerToken>("rs_upscaler", &g_upscaler, qupscaler_token));
        Console->AddCommand(xr_new<CCC_Float>("rs_upscale_sharpness", &g_upscale_sharpness, 0.f, 1.f));
    }
#endif

    // Choose the closest pixel format
    SDL_DisplayMode mode;
    SDL_GetWindowDisplayMode(m_window, &mode);
    mode.format = SDL_PIXELFORMAT_RGBA8888;
    // Apply the pixel format to the device context
    SDL_SetWindowDisplayMode(m_window, &mode);

    Caps.fTarget = D3DFMT_A8R8G8B8;
    Caps.fDepth = D3DFMT_D24S8;

    // Create the context. Android requests ES 3.2 (deferred lighting needs
    // textureGatherOffset, ES 3.1+), but some drivers/emulators only provide
    // 3.0 — fall back through the versions SDL accepts.
    for (int minor = 2; minor >= 0; --minor)
    {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, minor);
        m_context = SDL_GL_CreateContext(m_window);
        if (m_context != nullptr)
        {
            g_gl_es_minor = minor;
            break;
        }
    }
    if (m_context == nullptr)
    {
        Log("! OpenGL: could not create drawing context:", SDL_GetError());
        return;
    }

    if (MakeContextCurrent(IRender::PrimaryContext) != 0)
    {
        Log("! OpenGL: could not make context current:", SDL_GetError());
        return;
    }

    int version;
    {
        ZoneScopedN("gladLoadGL");
#if defined(XR_PLATFORM_APPLE_IOS) || defined(XR_PLATFORM_ANDROID)
        // iOS provides OpenGL ES only; load the GLES2/3 entry points from the
        // merged glad loader instead of the desktop GL table.
        version = gladLoadGLES2(reinterpret_cast<GLADloadfunc>(SDL_GL_GetProcAddress));
#else
        version = gladLoadGL(reinterpret_cast<GLADloadfunc>(SDL_GL_GetProcAddress));
#endif
    }
    if (version == 0)
    {
        Log("! OpenGL: could not initialize GLAD.");
        if (const auto err = SDL_GetError())
            Log("SDL Error:", err);
        return;
    }

    if (ThisInstanceIsGlobal())
    {
        UpdateVSync();

#ifdef DEBUG
        if (glDebugMessageCallback)
        {
            CHK_GL(glEnable(GL_DEBUG_OUTPUT));
            CHK_GL(glDebugMessageCallback((GLDEBUGPROC)OnDebugCallback, nullptr));
        }
#endif // DEBUG
    }

    int iMaxVTFUnits, iMaxCTIUnits;
    glGetIntegerv(GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS, &iMaxVTFUnits);
    glGetIntegerv(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, &iMaxCTIUnits);

#if defined(XR_PLATFORM_ANDROID)
    {
        GLint maxDrawBuf = 0, maxColorAtt = 0;
        glGetIntegerv(GL_MAX_DRAW_BUFFERS, &maxDrawBuf);
        glGetIntegerv(GL_MAX_COLOR_ATTACHMENTS, &maxColorAtt);
        Msg("* GPU ES limits: max_draw_buffers=%d color_attachments=%d",
            maxDrawBuf, maxColorAtt);
    }
#endif

    AdapterName = reinterpret_cast<pcstr>(glGetString(GL_RENDERER));
    OpenGLVersionString = reinterpret_cast<pcstr>(glGetString(GL_VERSION));
    ShadingVersion = reinterpret_cast<pcstr>(glGetString(GL_SHADING_LANGUAGE_VERSION));

    Msg("* GPU vendor: [%s] device: [%s]", glGetString(GL_VENDOR), AdapterName);
    Msg("* GPU OpenGL version: %s", OpenGLVersionString);
    Msg("* GPU OpenGL shading language version: %s", ShadingVersion);
    Msg("* GPU OpenGL VTF units: [%d] CTI units: [%d]", iMaxVTFUnits, iMaxCTIUnits);

#if defined(XR_PLATFORM_APPLE_IOS) || defined(XR_PLATFORM_ANDROID)
    // Full driver diagnostics for remote testers: the complete GLES extension
    // list goes into the log so a device log is self-sufficient when diagnosing
    // rendering issues on new hardware (no adb needed).
    {
        GLint numExt = 0;
        glGetIntegerv(GL_NUM_EXTENSIONS, &numExt);
        xr_string exts;
        for (GLint i = 0; i < numExt; ++i)
        {
            pcstr e = reinterpret_cast<pcstr>(glGetStringi(GL_EXTENSIONS, i));
            if (!e)
                continue;
            if (!exts.empty())
                exts += " ";
            exts += e;
        }
        Msg("* GPU ES extensions (%d): %s", numExt, exts.c_str());
    }
    {
        // System info for remote testers: RAM + core count.
        long physPages = sysconf(_SC_PHYS_PAGES);
        long pageSize = sysconf(_SC_PAGE_SIZE);
        Msg("* GPU ES system: RAM %lld MB, cores %ld", 
            (physPages > 0 && pageSize > 0) ? (long long)(physPages * pageSize / (1024 * 1024)) : -1,
            sysconf(_SC_NPROCESSORS_ONLN));
    }
#endif

#if defined(XR_PLATFORM_APPLE_IOS) || defined(XR_PLATFORM_ANDROID)
    {
        // The deferred renderer's G-buffer/accum/HDR targets are float (RGBA16F/R32F/...).
        // On OpenGL ES those are only renderable with EXT_color_buffer_float / _half_float;
        // without them every deferred FBO comes out INCOMPLETE = black world. Log the
        // relevant caps so the first-3D-frame device log is self-diagnosing (release-safe,
        // pure logging). glGetString(GL_EXTENSIONS) is null in core ES 3.0 — enumerate.
        GLint numExt = 0;
        glGetIntegerv(GL_NUM_EXTENSIONS, &numExt);
        bool cbFloat = false, cbHalf = false, texFloatLin = false, texHalfLin = false, borderClamp = false;
        for (GLint i = 0; i < numExt; ++i)
        {
            pcstr e = reinterpret_cast<pcstr>(glGetStringi(GL_EXTENSIONS, i));
            if (!e)
                continue;
            if (0 == xr_strcmp(e, "GL_EXT_color_buffer_float")) cbFloat = true;
            else if (0 == xr_strcmp(e, "GL_EXT_color_buffer_half_float")) cbHalf = true;
            else if (0 == xr_strcmp(e, "GL_OES_texture_float_linear")) texFloatLin = true;
            else if (0 == xr_strcmp(e, "GL_OES_texture_half_float_linear")) texHalfLin = true;
            else if (0 == xr_strcmp(e, "GL_EXT_texture_border_clamp")) borderClamp = true;
        }
        Msg("* GPU ES caps: color_buffer_float[%d] color_buffer_half_float[%d] "
            "tex_float_linear[%d] tex_half_float_linear[%d] border_clamp[%d] (of %d exts)",
            cbFloat, cbHalf, texFloatLin, texHalfLin, borderClamp, numExt);
    }
#endif

    ComputeShadersSupported = false; // XXX: Implement compute shaders support

    if (glGenFramebuffers && glBindFramebuffer)
        UpdateViews();
}

void CHW::DestroyDevice()
{
    CHK_GL(glDeleteFramebuffers(1, &pFB));
    pFB = 0;

    const auto context = SDL_GL_GetCurrentContext();
    if (context == m_context)
        SDL_GL_MakeCurrent(nullptr, nullptr);

    SDL_GL_DeleteContext(m_context);
    m_context = nullptr;
}

//////////////////////////////////////////////////////////////////////
// Resetting device
//////////////////////////////////////////////////////////////////////
void CHW::Reset()
{
    ZoneScoped;

    CHK_GL(glDeleteFramebuffers(1, &pFB));
    pFB = 0;
    UpdateViews();

    UpdateVSync();
}

void CHW::SetPrimaryAttributes(u32& windowFlags)
{
    windowFlags |= SDL_WINDOW_OPENGL;

#if defined(XR_PLATFORM_APPLE_IOS) || defined(XR_PLATFORM_ANDROID)
    // iOS only exposes OpenGL ES through SDL's UIKit/EAGL backend. Requesting a
    // desktop core profile makes SDL hand back an ES context that mismatches the
    // desktop glad table, so ask for ES 3.0 explicitly here.
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
#   if defined(XR_PLATFORM_ANDROID)
    // Android devices support ES 3.2; the deferred lighting shaders use
    // textureGatherOffset (ES 3.1+). SDL falls back to the highest version the
    // driver supports when the requested one is unavailable.
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
#   else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#   endif
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#endif

    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

#if !(defined(XR_PLATFORM_APPLE_IOS) || defined(XR_PLATFORM_ANDROID))
    if (!strstr(Core.Params, "-no_gl_context"))
    {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    }
#endif
}

IRender::RenderContext CHW::GetCurrentContext() const
{
    const auto context = SDL_GL_GetCurrentContext();
    if (context == m_context)
        return IRender::PrimaryContext;
    return IRender::NoContext;
}

int CHW::MakeContextCurrent(IRender::RenderContext context) const
{
    switch (context)
    {
    case IRender::NoContext:
        return SDL_GL_MakeCurrent(nullptr, nullptr);

    case IRender::PrimaryContext:
        return SDL_GL_MakeCurrent(m_window, m_context);

    default:
        NODEFAULT;
    }
    return -1;
}

void CHW::UpdateViews()
{
    // Create the default framebuffer
    glGenFramebuffers(1, &pFB);
    CHK_GL(glBindFramebuffer(GL_FRAMEBUFFER, pFB));

    BackBufferCount = 1;
}

void CHW::BeginScene() { }
void CHW::EndScene() { }

void CHW::Present()
{
#if 0 // kept for historical reasons
    RImplementation.Target->phase_flip();
#else
    // The final image lives in the engine's own FBO (pFB); presenting means blitting it
    // to the window's framebuffer. On desktop that is FBO 0 — but iOS HAS NO default
    // framebuffer: the screen is the FBO SDL's GL view created (SysWM uikit.framebuffer).
    // Blitting to 0 on iOS raised GL_INVALID_FRAMEBUFFER_OPERATION every frame and left
    // the screen black under a perfectly running menu.
    GLuint screenFB = 0;
    GLint dstW = Device.dwWidth, dstH = Device.dwHeight;
#if defined(XR_PLATFORM_APPLE_IOS)
    {
        SDL_SysWMinfo info;
        SDL_VERSION(&info.version);
        if (SDL_GetWindowWMInfo(m_window, &info))
            screenFB = info.info.uikit.framebuffer;
        int dw = 0, dh = 0;
        SDL_GL_GetDrawableSize(m_window, &dw, &dh);
        if (dw && dh)
        {
            dstW = dw;
            dstH = dh;
        }
    }
#elif defined(XR_PLATFORM_ANDROID)
    // Android EGL: presenting means blitting to framebuffer 0 (the default window surface).
    {
        int dw = 0, dh = 0;
        SDL_GL_GetDrawableSize(m_window, &dw, &dh);
        if (dw && dh)
        {
            dstW = dw;
            dstH = dh;
        }
    }
#endif
    glBindFramebuffer(GL_READ_FRAMEBUFFER, pFB);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, screenFB);

    // one-shot-per-change log: present target vs render size (diagnoses scaled modes)
    {
        static GLint s_lastDstW = -1, s_lastDstH = -1;
        if (dstW != s_lastDstW || dstH != s_lastDstH)
        {
            s_lastDstW = dstW;
            s_lastDstH = dstH;
            Msg("* present: dst %dx%d render %ux%u gate %d", dstW, dstH,
                Device.dwWidth, Device.dwHeight,
                int(g_launcher_fsr && int(g_upscaler) != 0 &&
                    (Device.dwWidth != u32(dstW) || Device.dwHeight != u32(dstH))));
        }
    }

#if defined(XR_PLATFORM_ANDROID)
    // FSR diag: dump the pFB (the input to the blit/FSR) so the crop can be
    // localised to the render target or to the upscale draw.
    {
        static u32 s_android_pfb_next = 0;
        if (Device.dwTimeGlobal >= s_android_pfb_next)
        {
            s_android_pfb_next = Device.dwTimeGlobal + 5000;
            const GLint w = GLint(Device.dwWidth);
            const GLint h = GLint(Device.dwHeight);
            if (w > 0 && h > 0)
            {
                const size_t n = size_t(w) * size_t(h) * 4;
                u8* rgba = (u8*)xr_malloc(n);
                if (rgba)
                {
                    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
                    FILE* f = fopen("/storage/emulated/0/OpenXRay/xr_pfb.ppm", "wb");
                    if (f)
                    {
                        fprintf(f, "P6\n%d %d\n255\n", int(w), int(h));
                        for (GLint y = h - 1; y >= 0; --y)
                            fwrite(rgba + size_t(y) * size_t(w) * 4, 1, size_t(w) * 3, f);
                        fclose(f);
                    }
                    xr_free(rgba);
                }
            }
        }
    }
#endif

#if defined(XR_PLATFORM_APPLE_IOS)
    // iOS diag (Track B): single-pixel readback out of the render target we are about to
    // present, taken at the UI cursor's position (published by CUICursor::OnRender).
    // This discriminates the invisible-cursor question definitively:
    //   cursor-coloured pixel -> the cursor DOES rasterise, and is lost after this point
    //   background-coloured    -> the cursor draw produced no pixels at all
    // THREE sample points, each read in BOTH Y orientations (six texels total).
    // Slice 6.9 sampled a single point at the cursor's top-left corner texel, which is
    // transparent on an arrow cursor - the "background colour" result it produced was
    // inconclusive and has been discarded. The three points published by CUICursor are
    // biased toward the sprite's top-left body; ANY one of the six coming back
    // non-background proves the cursor rasterises and is lost after this point.
    // Y orientation is still unproven on device: A assumes UI y=0 maps to GL row 0 (which
    // is what the UI vertex shaders imply), B assumes the opposite.
    // glReadPixels forces a pipeline sync, so this is throttled to ~1 Hz and MUST be
    // stripped once the answer is in.
    // Gated behind _appdata_/fsr_dbg like the other readback probes: 6 syncs/s
    // mid-frame are a real hitch source during play.
    {
        static const bool s_ios_probe_on = fsr_dbg_enabled();
        static u32 s_ios_probe_next = 0;
        if (s_ios_probe_on && Device.dwTimeGlobal >= s_ios_probe_next)
        {
            s_ios_probe_next = Device.dwTimeGlobal + 1000;

            const GLint maxX = GLint(Device.dwWidth) - 1;
            const GLint maxY = GLint(Device.dwHeight) - 1;

            GLint px[3], pyA[3], pyB[3];
            GLubyte a[3][4] = {}, b[3][4] = {};
            for (int i = 0; i < 3; ++i)
            {
                px[i] = GLint(g_ios_cursor_probe_x[i]);
                pyA[i] = GLint(g_ios_cursor_probe_y[i]);
                if (px[i] < 0) px[i] = 0;
                if (px[i] > maxX) px[i] = maxX;
                if (pyA[i] < 0) pyA[i] = 0;
                if (pyA[i] > maxY) pyA[i] = maxY;
                pyB[i] = maxY - pyA[i];

                // reads from GL_READ_FRAMEBUFFER, which is pFB - bound just above
                glReadPixels(px[i], pyA[i], 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, a[i]);
                glReadPixels(px[i], pyB[i], 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, b[i]);
            }

            Msg("* iOS diag: presentProbe ui=(%.1f,%.1f) rt=%ux%u | "
                "A0=(%d,%d)(%u,%u,%u,%u) A1=(%d,%d)(%u,%u,%u,%u) A2=(%d,%d)(%u,%u,%u,%u) | "
                "B0=(%d,%d)(%u,%u,%u,%u) B1=(%d,%d)(%u,%u,%u,%u) B2=(%d,%d)(%u,%u,%u,%u)",
                g_ios_cursor_probe_ui_x, g_ios_cursor_probe_ui_y, Device.dwWidth, Device.dwHeight,
                int(px[0]), int(pyA[0]), unsigned(a[0][0]), unsigned(a[0][1]), unsigned(a[0][2]), unsigned(a[0][3]),
                int(px[1]), int(pyA[1]), unsigned(a[1][0]), unsigned(a[1][1]), unsigned(a[1][2]), unsigned(a[1][3]),
                int(px[2]), int(pyA[2]), unsigned(a[2][0]), unsigned(a[2][1]), unsigned(a[2][2]), unsigned(a[2][3]),
                int(px[0]), int(pyB[0]), unsigned(b[0][0]), unsigned(b[0][1]), unsigned(b[0][2]), unsigned(b[0][3]),
                int(px[1]), int(pyB[1]), unsigned(b[1][0]), unsigned(b[1][1]), unsigned(b[1][2]), unsigned(b[1][3]),
                int(px[2]), int(pyB[2]), unsigned(b[2][0]), unsigned(b[2][1]), unsigned(b[2][2]), unsigned(b[2][3]));
        }
    }

    // iOS diag: periodic full-frame dump, so visual regressions can be inspected over the
    // cable instead of being described by hand. Reads the SAME render target the probe above
    // samples (pFB, still bound as GL_READ_FRAMEBUFFER) at the same point in Present, so what
    // lands on disk is exactly what reaches the screen.
    //
    // Written as binary PPM (P6): self-describing, no image library, and trivial to convert
    // on the host - see misc/ios/shot.sh, which pulls and converts it. GL rows come out
    // bottom-up, so they are emitted in reverse to give a top-down image.
    //
    // Cost is a full glReadPixels (~1.6 MB at 932x430) plus a file write, both of which stall
    // the pipeline - hence once every 5 s, never per frame. Diagnostic scaffolding: it is
    // deliberately unconditional in this build, and should go behind a cvar or be stripped
    // once the graphics work it serves is done.
    {
        static u32 s_ios_shot_next = 0;
        if (Device.dwTimeGlobal >= s_ios_shot_next)
        {
            s_ios_shot_next = Device.dwTimeGlobal + 5000;

            const GLint w = GLint(Device.dwWidth);
            const GLint h = GLint(Device.dwHeight);
            if (w > 0 && h > 0)
            {
                const size_t rgbaBytes = size_t(w) * size_t(h) * 4;
                u8* rgba = (u8*)xr_malloc(rgbaBytes);
                if (rgba)
                {
                    // reads from GL_READ_FRAMEBUFFER, which is pFB - bound just above
                    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, rgba);

                    const char* home = getenv("HOME");
                    string_path tmp, dst;
                    xr_sprintf(tmp, "%s/Documents/xr_shot.tmp", home ? home : ".");
                    xr_sprintf(dst, "%s/Documents/xr_shot.ppm", home ? home : ".");

                    // Write to a temp name and rename, so a pull over the cable can never
                    // catch a half-written file.
                    if (FILE* f = fopen(tmp, "wb"))
                    {
                        fprintf(f, "P6\n%d %d\n255\n", int(w), int(h));
                        for (GLint y = h - 1; y >= 0; --y)
                        {
                            const u8* row = rgba + size_t(y) * size_t(w) * 4;
                            for (GLint x = 0; x < w; ++x)
                                fwrite(row + size_t(x) * 4, 1, 3, f);
                        }
                        fclose(f);
                        const int rc = rename(tmp, dst);

                        u32 mx = 0;
                        for (size_t i = 0; i < rgbaBytes; ++i)
                            if (rgba[i] > mx)
                                mx = rgba[i];
                        Msg("* iOS diag: shot %dx%d maxByte=%u rename=%d", int(w), int(h), mx, rc);
                    }
                    else
                        Msg("* iOS diag: shot fopen FAILED (%s)", tmp);
                    xr_free(rgba);
                }
            }
        }
    }
#endif

    // Upscaler (launcher FSR option is the master switch; rs_upscaler picks
    // the algorithm): 0 = bilinear blit, 1 = FSR1 EASU, 2 = SGSR v1.
    // The launcher's algorithm choice is applied HERE — on the first frame,
    // because user.ltx (executed after CreateDevice) would otherwise override
    // it with a stale persisted rs_upscaler value.
    if (!g_upscale_startup_done)
    {
        if (FILE* f = fopen("/storage/emulated/0/OpenXRay/_appdata_/launcher.cfg", "r"))
        {
            char line[256] = {};
            while (fgets(line, sizeof(line), f))
            {
                if (!strncmp(line, "upscaler", 8))
                {
                    if (strstr(line, "sgsr2"))
                        g_upscaler = 3;
                    else if (strstr(line, "sgsr"))
                        g_upscaler = 2;
                    else if (strstr(line, "fsr"))
                        g_upscaler = 1;
                    else if (strstr(line, "off") || strstr(line, "bilinear"))
                        g_upscaler = 0;
                }
            }
            fclose(f);
        }
        // fsr=off closes the upscale gate no matter what user.ltx says, so
        // report "off" — the menu combo must show what actually runs. From
        // here on CCC_UpscalerToken mirrors live changes back into
        // launcher.cfg (g_upscale_startup_done gates the write-back).
        if (!g_launcher_fsr)
            g_upscaler = 0;
        g_upscale_startup_done = true;
        Msg("* upscale mode: %u (fsr gate %s)", g_upscaler, g_launcher_fsr ? "on" : "off");
    }
    const int upMode = int(g_upscaler);
    // publish the SGSR2 gate for the engine-side jitter (device.cpp): the
    // projection of the NEXT frame gets the Halton offset once mode 3 runs
    {
        static int s_prevUpMode = -1;
        if (upMode != s_prevUpMode)
        {
            g_sgsr2_enabled = upMode == 3 ? 1 : 0;
            s_prevUpMode = upMode;
        }
    }
    if (g_launcher_fsr && upMode != 0 && (Device.dwWidth != u32(dstW) || Device.dwHeight != u32(dstH)))
    {
        static int s_loggedMode = -1;
        if (s_loggedMode != upMode)
        {
            s_loggedMode = upMode;
            Msg("* upscale: render %ux%u -> %dx%d (mode %d)", Device.dwWidth, Device.dwHeight,
                int(dstW), int(dstH), upMode);
        }
        if (upMode == 3)
        {
            const u64 t = PpUsNow();
            Sgsr2Upscale(screenFB, pFB, dstW, dstH);
            s_ppUpUs += PpUsNow() - t;
        }
        else if (upMode == 2)
        {
            const u64 t = PpUsNow();
            SgsrUpscale(screenFB, pFB, dstW, dstH);
            s_ppUpUs += PpUsNow() - t;
        }
        else
        {
            const u64 t = PpUsNow();
            FsrUpscale(screenFB, pFB, dstW, dstH);
            s_ppUpUs += PpUsNow() - t;
        }
    }
    else
        glBlitFramebuffer(
            0, 0, Device.dwWidth, Device.dwHeight,
            0, 0, dstW, dstH,
            GL_COLOR_BUFFER_BIT, GL_LINEAR);

#if defined(XR_PLATFORM_ANDROID)
    // The frame is now in screenFB in every upscale path — apply the
    // gamma/brightness/contrast the GL context itself cannot (no-op ramp).
    ApplyDisplayGamma(screenFB, dstW, dstH);
#endif
#endif

    // Android: while the app is in the background the EGL surface is destroyed
    // and the context ends up current against NO surface; SDL recreates the
    // surface on resume but the context is only re-attached lazily. The draw
    // into the default framebuffer then goes nowhere and the swap fails, so the
    // screen stays black after un-minimizing. Detect the failed swap, re-attach
    // the context against the window (which uses the recreated surface) and
    // swap again — this self-heals once the surface is ready.
#if defined(XR_PLATFORM_ANDROID)
    {
        static bool s_present_swap_broken = false;
        static int s_present_swap_logs = 0;
        if (s_present_swap_broken)
        {
            SDL_GL_MakeCurrent(m_window, m_context);
            if (s_present_swap_logs < 6)
                Msg("* present: re-attached GL context after failed swap");
            s_present_swap_broken = false;
        }
        SDL_ClearError();
        {
            // Qualcomm silent-stall probe: capture the frame id this swap is
            // about to queue, then ask the compositor when it completed it.
            typedef EGLBoolean(EGLAPIENTRYP PFNEGLGETNEXTFRAMEIDANDROID)(EGLDisplay, EGLuint64KHR*);
            typedef EGLBoolean(EGLAPIENTRYP PFNEGLGETFRAMETIMESTAMPSANDROID)(EGLDisplay, EGLSurface,
                EGLuint64KHR, EGLint, const EGLint*, EGLint, EGLuint64KHR*, EGLint*);
            static PFNEGLGETNEXTFRAMEIDANDROID s_eglGetNextFrameId =
                (PFNEGLGETNEXTFRAMEIDANDROID)eglGetProcAddress("eglGetNextFrameIdANDROID");
            static PFNEGLGETFRAMETIMESTAMPSANDROID s_eglGetFrameTimestamps =
                (PFNEGLGETFRAMETIMESTAMPSANDROID)eglGetProcAddress("eglGetFrameTimestampsANDROID");
            EGLDisplay probeDpy = EGL_NO_DISPLAY;
            EGLSurface probeSurf = EGL_NO_SURFACE;
            EGLuint64KHR submitId = 0;
            if (s_eglGetNextFrameId && s_eglGetFrameTimestamps)
            {
                probeDpy = eglGetDisplay(EGL_DEFAULT_DISPLAY);
                probeSurf = eglGetCurrentSurface(EGL_DRAW);
                if (probeDpy != EGL_NO_DISPLAY && probeSurf != EGL_NO_SURFACE)
                    s_eglGetNextFrameId(probeDpy, &submitId);
            }
            const u64 t = PpUsNow();
            SDL_GL_SwapWindow(m_window);
            s_ppSwapUs += PpUsNow() - t;
            if (submitId && probeDpy != EGL_NO_DISPLAY && probeSurf != EGL_NO_SURFACE)
            {
                EGLuint64KHR completedNs = 0;
                const EGLint name = EGL_LAST_FRAME_COMPLETE_ANDROID;
                // 0 = the compositor has not completed this frame yet; the
                // watchdog interprets a long non-advancing value as a stall.
                if (s_eglGetFrameTimestamps(probeDpy, probeSurf, submitId, 1, &name, 1,
                        &completedNs, nullptr) && completedNs)
                    g_last_frame_completed_tick.store(PpUsNow() / 1000);
            }
        }
        const char* present_err = SDL_GetError();
        if (present_err && *present_err)
        {
            s_present_swap_broken = true;
            if (s_present_swap_logs < 6)
            {
                Msg("* present: swap FAILED (surface lost), will re-attach (%s)", present_err);
                s_present_swap_logs++;
            }
        }
    }
#else
    SDL_GL_SwapWindow(m_window);
#endif
    CurrentBackBuffer = (CurrentBackBuffer + 1) % BackBufferCount;
#if defined(XR_PLATFORM_ANDROID)
    g_last_present_tick.store(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count());
    // Render-phase breakdown, every 150 presents when frames run heavy.
    // (Lives here — not in DumpStatistics — because that only runs with the
    // stats overlay enabled. We also own the BasicStats FrameEnd/FrameStart
    // cycle: without the overlay nobody finalizes the phase accumulators.)
    {
        static u32 s_phase_diag = 0;
        static u64 s_phase_last = 0, s_phase_acc = 0;
        const u64 nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        RImplementation.BasicStats.FrameEnd();
        if (s_phase_last)
            s_phase_acc += nowMs - s_phase_last;
        s_phase_last = nowMs;
        if ((++s_phase_diag % 150) == 0)
        {
            const double avgMs = double(s_phase_acc) / 150.0;
            if (avgMs > 40.0)
            {
                const auto& bs = RImplementation.BasicStats;
                Msg("* rphases: frame=%.1f calc=%.1f skel=%.1f prim=%.1f waitL=%.1f waitS=%.1f "
                    "skin=%.1f dtVis=%.1f/%u dtR=%.1f dtCache=%.1f wm=%.1f glows=%.1f "
                    "lights=%.1f/%u rt=%.1f hud=%.1f scalc=%.1f sren=%.1f calls=%u",
                    avgMs,
                    bs.Culling.result, bs.Animation.result, bs.Animation.count,
                    bs.Primitives.result, bs.Wait.result, bs.WaitS.result,
                    bs.Skinning.result,
                    bs.DetailVisibility.result, bs.DetailCount,
                    bs.DetailRender.result, bs.DetailCache.result,
                    bs.Wallmarks.result, bs.Glows.result,
                    bs.Lights.result, bs.Lights.count,
                    bs.RenderTargets.result, bs.HUD.result,
                    bs.ShadowsCalc.result, bs.ShadowsRender.result,
                    RCache.stat.render.calls);
            }
            s_phase_acc = 0;
        }
        RImplementation.BasicStats.FrameStart();
    }
    if ((++s_ppFrames % 150) == 0)
    {
        Msg("* rpresent: upscale=%.1f swap=%.1f",
            double(s_ppUpUs) / 1000.0 / 150.0, double(s_ppSwapUs) / 1000.0 / 150.0);
        s_ppUpUs = s_ppSwapUs = 0;
    }
#endif
}

DeviceState CHW::GetDeviceState() const
{
    //  TODO: OGL: Implement GetDeviceState
    return DeviceState::Normal;
}

std::pair<u32, u32> CHW::GetSurfaceSize()
{
    // The EFFECTIVE render resolution: Device.dwWidth/Height already account for
    // rs_upscale_scale (display x N%). Returning psDeviceMode here (the window /
    // combo mode) would desync every RT created from this call from the size the
    // engine presents, breaking any scaled mode.
    return
    {
        Device.dwWidth,
        Device.dwHeight
    };
}

bool CHW::ThisInstanceIsGlobal() const
{
    return this == &HW;
}

void CHW::BeginPixEvent(pcstr name) const
{
    if (glPushDebugGroup)
        glPushDebugGroup(GL_DEBUG_SOURCE_APPLICATION, 0, -1, name);
}

void CHW::EndPixEvent() const
{
    if (glPushDebugGroup)
        glPopDebugGroup();
}
} // namespace xray::render::RENDER_NAMESPACE
