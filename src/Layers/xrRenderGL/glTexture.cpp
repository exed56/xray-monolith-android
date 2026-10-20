// Texture.cpp: implementation of the CTexture class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"

#include <gli/gli.hpp>

#if defined(XR_PLATFORM_ANDROID)
// etcpak (BSD-3, wolfpld): ETC2 encoder used to re-encode the DXT gamedata assets
// for GLES 3.0 devices (ETC2 is mandatory on every ES 3.0 GPU, s3tc is not).
#include "etcpak/ProcessRGB.hpp"
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#if defined(XR_PLATFORM_ANDROID)
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/resource.h>
#include <atomic>
#endif
#endif // XR_PLATFORM_ANDROID

namespace xray::render::RENDER_NAMESPACE
{
#if defined(XR_PLATFORM_APPLE_IOS) || defined(XR_PLATFORM_ANDROID)
// ---- DXT/S3TC software decode -------------------------------------------------------
// Apple's GL-on-Metal (OpenGL ES 3.0) exposes no S3TC/DXT texture formats, and virtually
// every CoP .dds asset is DXT1/3/5 — every upload failed (GL 0x500/0x501) leaving a black
// screen under a perfectly healthy engine. Decode DXT blocks on the CPU to RGBA8 at load
// time. Memory cost is 4-8x per texture; correctness first (the long-term plan is an
// offline ASTC transcode of the gamedata, iOS-Port-Plan 4.9).
namespace dxt
{
struct rgba { u8 r, g, b, a; };

static void decode_color_block(const u8* s, rgba out[16], bool dxt1)
{
    const u16 c0 = u16(s[0] | (s[1] << 8));
    const u16 c1 = u16(s[2] | (s[3] << 8));
    const auto expand = [](u16 c) -> rgba {
        return { u8(((c >> 11) & 31) * 255 / 31), u8(((c >> 5) & 63) * 255 / 63),
                 u8((c & 31) * 255 / 31), 255 };
    };
    rgba pal[4];
    pal[0] = expand(c0);
    pal[1] = expand(c1);
    if (!dxt1 || c0 > c1)
    {
        pal[2] = { u8((2 * pal[0].r + pal[1].r) / 3), u8((2 * pal[0].g + pal[1].g) / 3),
                   u8((2 * pal[0].b + pal[1].b) / 3), 255 };
        pal[3] = { u8((pal[0].r + 2 * pal[1].r) / 3), u8((pal[0].g + 2 * pal[1].g) / 3),
                   u8((pal[0].b + 2 * pal[1].b) / 3), 255 };
    }
    else // 1-bit-alpha DXT1 mode
    {
        pal[2] = { u8((pal[0].r + pal[1].r) / 2), u8((pal[0].g + pal[1].g) / 2),
                   u8((pal[0].b + pal[1].b) / 2), 255 };
        pal[3] = { 0, 0, 0, 0 };
    }
    const u32 bits = u32(s[4]) | (u32(s[5]) << 8) | (u32(s[6]) << 16) | (u32(s[7]) << 24);
    for (int i = 0; i < 16; ++i)
        out[i] = pal[(bits >> (2 * i)) & 3];
}

static void decode_alpha_block(const u8* s, u8 out[16]) // BC3 alpha / BC4-BC5 channel
{
    const u8 a0 = s[0], a1 = s[1];
    u8 pal[8];
    pal[0] = a0;
    pal[1] = a1;
    if (a0 > a1)
        for (int i = 1; i < 7; ++i)
            pal[1 + i] = u8(((7 - i) * a0 + i * a1) / 7);
    else
    {
        for (int i = 1; i < 5; ++i)
            pal[1 + i] = u8(((5 - i) * a0 + i * a1) / 5);
        pal[6] = 0;
        pal[7] = 255;
    }
    u64 bits = 0;
    for (int i = 0; i < 6; ++i)
        bits |= u64(s[2 + i]) << (8 * i);
    for (int i = 0; i < 16; ++i)
        out[i] = pal[(bits >> (3 * i)) & 7];
}

enum class kind { bc1, bc2, bc3, bc4, bc5, none };

static kind classify(gli::format f)
{
    switch (f)
    {
    case gli::FORMAT_RGB_DXT1_UNORM_BLOCK8:
    case gli::FORMAT_RGB_DXT1_SRGB_BLOCK8:
    case gli::FORMAT_RGBA_DXT1_UNORM_BLOCK8:
    case gli::FORMAT_RGBA_DXT1_SRGB_BLOCK8: return kind::bc1;
    case gli::FORMAT_RGBA_DXT3_UNORM_BLOCK16:
    case gli::FORMAT_RGBA_DXT3_SRGB_BLOCK16: return kind::bc2;
    case gli::FORMAT_RGBA_DXT5_UNORM_BLOCK16:
    case gli::FORMAT_RGBA_DXT5_SRGB_BLOCK16: return kind::bc3;
    case gli::FORMAT_R_ATI1N_UNORM_BLOCK8: return kind::bc4;
    case gli::FORMAT_RG_ATI2N_UNORM_BLOCK16: return kind::bc5;
    default: return kind::none;
    }
}

// Decode one mip level (tightly packed blocks) into w*h RGBA8 pixels.
static void decode_level(kind k, const u8* src, int w, int h, u8* dst, int stride = 0)
{
    if (!stride)
        stride = w;
    const int bw = (w + 3) / 4, bh = (h + 3) / 4;
    const size_t block_size = (k == kind::bc1 || k == kind::bc4) ? 8 : 16;
    rgba color[16];
    u8 alpha[16], red[16], green[16];

    for (int by = 0; by < bh; ++by)
    {
        for (int bx = 0; bx < bw; ++bx)
        {
            const u8* b = src + (size_t(by) * bw + bx) * block_size;
            switch (k)
            {
            case kind::bc1: decode_color_block(b, color, true); break;
            case kind::bc2:
                decode_color_block(b + 8, color, false);
                for (int i = 0; i < 16; ++i) // explicit 4-bit alpha
                {
                    const u8 nib = u8((b[i / 2] >> ((i & 1) * 4)) & 0xF);
                    color[i].a = u8(nib * 17);
                }
                break;
            case kind::bc3:
                decode_color_block(b + 8, color, false);
                decode_alpha_block(b, alpha);
                for (int i = 0; i < 16; ++i)
                    color[i].a = alpha[i];
                break;
            case kind::bc4:
                decode_alpha_block(b, red);
                for (int i = 0; i < 16; ++i)
                    color[i] = { red[i], red[i], red[i], 255 };
                break;
            case kind::bc5:
                decode_alpha_block(b, red);
                decode_alpha_block(b + 8, green);
                for (int i = 0; i < 16; ++i)
                    color[i] = { red[i], green[i], 0, 255 };
                break;
            default: return;
            }
            for (int py = 0; py < 4; ++py)
            {
                const int y = by * 4 + py;
                if (y >= h)
                    break;
                for (int px = 0; px < 4; ++px)
                {
                    const int x = bx * 4 + px;
                    if (x >= w)
                        break;
                    const rgba& c = color[py * 4 + px];
                    u8* d = dst + (size_t(y) * stride + x) * 4;
                    d[0] = c.r; d[1] = c.g; d[2] = c.b; d[3] = c.a;
                }
            }
        }
    }
}
} // namespace dxt

#if defined(XR_PLATFORM_ANDROID)
// ETC2 is mandatory on every OpenGL ES 3.0 device (unlike s3tc), so this is the
// universal fallback when the driver has no GL_EXT_texture_compression_s3tc:
// decode the DXT block data to RGBA8 (dxt::decode_level above) and re-encode it
// as ETC2 via etcpak (BSD-3, wolfpld). ETC2 blocks are 8B (RGB) / 16B (RGBA) vs
// 64B for RGBA8, so GPU texture memory drops ~4x and the RGBA8 decode path's
// 1024px mip cap is no longer needed (full authored mip chain is kept).
//
// The decode+encode is pure CPU and the texture phase loads hundreds of levels —
// run it on a small worker pool so the level load finishes several times faster
// on multicore devices. GL uploads stay on the calling (GL) thread.

class Etc2WorkerPool
{
public:
    Etc2WorkerPool()
    {
        unsigned hw = std::thread::hardware_concurrency();
        if (hw < 2)
            hw = 2;
        if (hw > 8)
            hw = 8;
        for (unsigned i = 0; i < hw; ++i)
            m_threads.emplace_back(&Etc2WorkerPool::worker, this);
    }
    ~Etc2WorkerPool() { stop(); }

    struct EncodeJob
    {
        xr_vector<u8> rgba; // decoded/swapped pixels (worker output)
        GLsizei w{ 0 }, h{ 0 };
        GLenum fmt{ 0 };
        // DXT source level: workers also do the DXT decode + R/B swap so the
        // GL thread doesn't serialize it ahead of the encode pool.
        dxt::kind kind{ dxt::kind::none };
        const u8* src{ nullptr };
        xr_vector<u64> enc;
        bool done{ false };
        std::mutex mtx;
        std::condition_variable cv;
    };

    void submit(EncodeJob& job)
    {
        {
            std::lock_guard<std::mutex> lk(m_mtx);
            m_jobs.push(&job);
        }
        m_cv.notify_one();
    }

    void wait(EncodeJob& job)
    {
        std::unique_lock<std::mutex> lk(job.mtx);
        job.cv.wait(lk, [&] { return job.done; });
    }

    static Etc2WorkerPool& Get()
    {
        static Etc2WorkerPool pool;
        return pool;
    }

private:
    void worker()
    {
        for (;;)
        {
            EncodeJob* job = nullptr;
            {
                std::unique_lock<std::mutex> lk(m_mtx);
                m_cv.wait(lk, [&] { return m_stop || !m_jobs.empty(); });
                if (m_stop && m_jobs.empty())
                    return;
                if (!m_jobs.empty())
                {
                    job = m_jobs.front();
                    m_jobs.pop();
                }
            }
            if (!job)
                continue;
            // decode this level's DXT blocks to RGBA and swap R/B for etcpak.
            // job->w/h are block-aligned (padded) extents, stride == w.
            const GLsizei bw = (job->w + 3) / 4, bh = (job->h + 3) / 4;
            job->rgba.resize(size_t(job->w) * job->h * 4, 0);
            dxt::decode_level(job->kind, job->src, job->w, job->h, job->rgba.data(), job->w);
            for (size_t i = 0; i < job->rgba.size(); i += 4)
                std::swap(job->rgba[i], job->rgba[i + 2]);
            const GLsizei blocks = bw * bh;
            job->enc.resize(size_t(blocks) * (job->fmt == GL_COMPRESSED_RGB8_ETC2 ? 1 : 2));
            if (job->fmt == GL_COMPRESSED_RGB8_ETC2)
                CompressEtc2Rgb(reinterpret_cast<const u32*>(job->rgba.data()), job->enc.data(),
                                u32(blocks), size_t(job->w), true);
            else
                CompressEtc2Rgba(reinterpret_cast<const u32*>(job->rgba.data()), job->enc.data(),
                                 u32(blocks), size_t(job->w), true);
            {
                std::lock_guard<std::mutex> lk(job->mtx);
                job->done = true;
            }
            job->cv.notify_one();
        }
    }

    void stop()
    {
        {
            std::lock_guard<std::mutex> lk(m_mtx);
            m_stop = true;
        }
        m_cv.notify_all();
        for (auto& t : m_threads)
            if (t.joinable())
                t.join();
        m_threads.clear();
    }

    std::vector<std::thread> m_threads;
    std::queue<EncodeJob*> m_jobs;
    std::mutex m_mtx;
    std::condition_variable m_cv;
    bool m_stop{ false };
};

// ---------------------------------------------------------------------------
// ETC2 disk cache: re-encoding every DDS costs minutes on every launch (the
// texture phase of a zaton load measured ~310 s). The encoded blocks are
// deterministic, so store them under $app_data_root$/etc2cache keyed by the
// lowercased source path + file size and skip decode+encode entirely on hits.
// ---------------------------------------------------------------------------
namespace etc2cache
{
static constexpr u32 MAGIC = 'E' | ('2' << 8) | ('C' << 16) | ('1' << 24);

struct Header
{
    u32 magic{ MAGIC };
    u32 fmt{ 0 };     // GL_COMPRESSED_RGB8_ETC2 / GL_COMPRESSED_RGBA8_ETC2_EAC
    u32 target{ 0 };  // GL_TEXTURE_2D / GL_TEXTURE_CUBE_MAP
    u32 levels{ 0 };
    u32 faces{ 0 };
    u32 w{ 0 }, h{ 0 };
};

static u64 fnv1a64(const void* data, size_t n, u64 h)
{
    const u8* p = (const u8*)data;
    while (n--)
    {
        h ^= *p++;
        h *= 1099511628211ull;
    }
    return h;
}

static void build_path(string_path& out, cpcstr fn, const size_t img_size)
{
    string_path lfn;
    xr_strcpy(lfn, sizeof(lfn), fn);
    xr_strlwr(lfn);
    u64 h = fnv1a64(&img_size, sizeof(img_size), 1469598103934665603ull);
    h = fnv1a64(lfn, xr_strlen(lfn), h);
    FS.update_path(out, "$app_data_root$", make_string("etc2cache\\%016llx.e2c", h).c_str());
}

// Uploads cached ETC2 blocks straight to GL. Returns 0 on any mismatch.
static GLuint load(const Header& hdr, const xr_vector<u8>& payload, GLenum target,
                   cpcstr fn, GLint& out_w, GLint& out_h)
{
    while (glGetError() != GL_NO_ERROR)
        ;
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(target, tex);
    glTexParameteri(target, GL_TEXTURE_BASE_LEVEL, 0);
    glTexParameteri(target, GL_TEXTURE_MAX_LEVEL, static_cast<GLint>(hdr.levels - 1));
    glTexStorage2D(target, static_cast<GLint>(hdr.levels), hdr.fmt, hdr.w, hdr.h);
    if (glGetError() != GL_NO_ERROR)
    {
        glDeleteTextures(1, &tex);
        return 0;
    }
    const size_t bsize = hdr.fmt == GL_COMPRESSED_RGB8_ETC2 ? 8 : 16;
    size_t off = 0;
    for (u32 face = 0; face < hdr.faces; ++face)
    {
        for (u32 level = 0; level < hdr.levels; ++level)
        {
            // extents from the header chain (matches gli math for pow2/POT edges)
            const GLsizei lw = std::max<GLsizei>(1, hdr.w >> level);
            const GLsizei lh = std::max<GLsizei>(1, hdr.h >> level);
            const size_t bytes = size_t((lw + 3) / 4) * ((lh + 3) / 4) * bsize;
            if (off + bytes > payload.size())
            {
                glDeleteTextures(1, &tex);
                return 0;
            }
            const GLenum st = target == GL_TEXTURE_CUBE_MAP
                ? static_cast<GLenum>(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face)
                : target;
            glCompressedTexSubImage2D(st, static_cast<GLint>(level), 0, 0, lw, lh, hdr.fmt,
                                      static_cast<GLsizei>(bytes), payload.data() + off);
            off += bytes;
        }
    }
    if (glGetError() != GL_NO_ERROR)
    {
        glDeleteTextures(1, &tex);
        return 0;
    }
    out_w = hdr.w;
    out_h = hdr.h;
    Msg("* ETC2 cache hit: '%s'", fn);
    return tex;
}

static void store_raw(pcstr cpath, const Header& hdr, const u8* payload, const size_t payloadBytes);
void kick_prefetch();

static void store(cpcstr fn, const size_t img_size, const Header& hdr, const u8* payload,
                  const size_t payloadBytes)
{
    string_path path;
    build_path(path, fn, img_size);
    store_raw(path, hdr, payload, payloadBytes);

    static std::atomic<u32> stores{ 0 };
    const u32 n = ++stores;

    // once the level's own textures are stored (a zaton load writes ~1100), a
    // background pass fills the cache with the rest of gamedata (actor, pfx,
    // glow, ...). Those load lazily during gameplay and each first encode
    // freezes a frame for 0.3-7 s; prefetching turns them into fast hits.
    if (n == 500)
        kick_prefetch();

    // every level set adds ~0.5 GB; keep the cache from filling the storage by
    // wiping it wholesale once it outgrows the cap (it self-rebuilds afterwards)
    if ((n & 127) != 1)
        return;
    string_path root;
    FS.update_path(root, "$app_data_root$", "etc2cache");
    DIR* d = opendir(root);
    if (!d)
        return;
    u64 total = 0;
    while (dirent* e = readdir(d))
    {
        const size_t len = strlen(e->d_name);
        if (len < 5 || strcmp(e->d_name + len - 4, ".e2c") != 0)
            continue;
        string_path p;
        xr_strcpy(p, sizeof(p), root);
        xr_strcat(p, sizeof(p), make_string("\\%s", e->d_name).c_str());
        struct stat st;
        if (stat(p, &st) == 0 && S_ISREG(st.st_mode))
            total += u64(st.st_size);
    }
    closedir(d);
    constexpr u64 CAP_BYTES = 3ull << 30; // 3 GB
    if (total > CAP_BYTES)
    {
        Msg("* ETC2 cache: %llu MB exceeds the %u MB cap - wiping for rebuild",
            (unsigned long long)(total >> 20), unsigned(CAP_BYTES >> 20));
        d = opendir(root);
        if (!d)
            return;
        while (dirent* e = readdir(d))
        {
            const size_t len = strlen(e->d_name);
            if (len < 5 || strcmp(e->d_name + len - 4, ".e2c") != 0)
                continue;
            string_path p;
            xr_strcpy(p, sizeof(p), root);
            xr_strcat(p, sizeof(p), make_string("\\%s", e->d_name).c_str());
            unlink(p);
        }
        closedir(d);
    }
}

static void store_raw(pcstr cpath, const Header& hdr, const u8* payload, const size_t payloadBytes)
{
    IWriter* w = FS.w_open(cpath);
    if (!w)
        return;
    w->w(&hdr, sizeof(hdr));
    w->w(payload, payloadBytes);
    FS.w_close(w);
}

static void collect_dds_recursive(pcstr dir, const int depth, xr_vector<xr_string>& out)
{
    DIR* d = opendir(dir);
    if (!d)
        return;
    while (dirent* e = readdir(d))
    {
        if (e->d_name[0] == '.')
            continue;
        string_path p;
        xr_strcpy(p, sizeof(p), dir);
        xr_strcat(p, sizeof(p), make_string("\\%s", e->d_name).c_str());
        struct stat st;
        if (stat(p, &st) != 0)
            continue;
        if (S_ISDIR(st.st_mode))
        {
            if (depth > 0)
                collect_dds_recursive(p, depth - 1, out);
        }
        else if (S_ISREG(st.st_mode))
        {
            const size_t len = strlen(e->d_name);
            if (len > 4 && !strcmp(e->d_name + len - 4, ".dds"))
                out.emplace_back(p);
        }
    }
    closedir(d);
}

// Encodes one DDS into the cache without touching GL. Returns false when the
// file isn't a DXT 2D/cube asset (those never take the ETC2 path).
static bool prefetch_encode_file(pcstr fn)
{
    string_path cpath;
    IReader* src = FS.r_open(fn);
    if (!src)
        return false;
    const size_t img_size = src->length();
    build_path(cpath, fn, img_size);
    if (FS.exist(cpath))
    {
        FS.r_close(src);
        return true;
    }

    gli::texture texture = gli::load((char*)src->pointer(), img_size);
    FS.r_close(src);
    if (texture.empty())
        return false;

    const dxt::kind k = dxt::classify(texture.format());
    if (k == dxt::kind::none || (texture.target() != gli::TARGET_2D && texture.target() != gli::TARGET_CUBE))
        return false;

    const glm::tvec3<GLsizei> ext0(texture.extent());
    GLenum fmt = GL_COMPRESSED_RGBA8_ETC2_EAC;
    if (k == dxt::kind::bc1)
    {
        xr_vector<u8> probe(size_t(ext0.x) * ext0.y * 4);
        dxt::decode_level(k, static_cast<const u8*>(texture.data(0, 0, 0)),
                          ext0.x, ext0.y, probe.data());
        bool has_alpha = false;
        for (size_t i = 3; i < probe.size() && !has_alpha; i += 4)
            has_alpha = probe[i] < 255;
        if (!has_alpha)
            fmt = GL_COMPRESSED_RGB8_ETC2;
    }

    const size_t bsize = fmt == GL_COMPRESSED_RGB8_ETC2 ? 8 : 16;
    size_t total = 0;
    for (size_t face = 0; face < texture.faces(); ++face)
        for (size_t level = 0; level < texture.levels(); ++level)
        {
            const glm::tvec3<GLsizei> ext(texture.extent(level));
            total += size_t((ext.x + 3) / 4) * ((ext.y + 3) / 4) * bsize;
        }
    xr_vector<u8> payload(total);
    size_t off = 0;

    std::vector<std::unique_ptr<Etc2WorkerPool::EncodeJob>> jobs;
    jobs.reserve(texture.faces() * texture.levels());
    for (size_t face = 0; face < texture.faces(); ++face)
        for (size_t level = 0; level < texture.levels(); ++level)
        {
            const glm::tvec3<GLsizei> ext(texture.extent(level));
            auto job = std::make_unique<Etc2WorkerPool::EncodeJob>();
            job->w = (ext.x + 3) & ~3;
            job->h = (ext.y + 3) & ~3;
            job->fmt = fmt;
            job->kind = k;
            job->src = static_cast<const u8*>(texture.data(0, face, level));
            Etc2WorkerPool::Get().submit(*job);
            jobs.push_back(std::move(job));
        }
    for (size_t face = 0; face < texture.faces(); ++face)
        for (size_t level = 0; level < texture.levels(); ++level)
        {
            Etc2WorkerPool::EncodeJob& job = *jobs[face * texture.levels() + level];
            Etc2WorkerPool::Get().wait(job);
            const glm::tvec3<GLsizei> ext(texture.extent(level));
            const size_t bytes = size_t((ext.x + 3) / 4) * ((ext.y + 3) / 4) * bsize;
            memcpy(payload.data() + off, job.enc.data(), bytes);
            off += bytes;
        }
    jobs.clear();

    Header whdr;
    whdr.fmt = fmt;
    whdr.target = texture.target() == gli::TARGET_CUBE ? GL_TEXTURE_CUBE_MAP : GL_TEXTURE_2D;
    whdr.levels = static_cast<u32>(texture.levels());
    whdr.faces = static_cast<u32>(texture.faces());
    whdr.w = ext0.x;
    whdr.h = ext0.y;
    store_raw(cpath, whdr, payload.data(), payload.size());
    return true;
}

void kick_prefetch()
{
    static std::atomic<bool> kicked{ false };
    if (kicked.exchange(true))
        return;

    string_path texRoot;
    FS.update_path(texRoot, "$game_textures$", "");
    xr_vector<xr_string> files;
    collect_dds_recursive(texRoot, 1, files);
    if (files.empty())
        return;

    Msg("* ETC2 cache: prefetching %zu gamedata textures in background", files.size());
    // two low-priority workers: gameplay stays responsive, the cache fills up
    // over a few minutes and lazy in-game loads become fast disk hits
    static std::atomic<u32> workersRunning{ 0 };
    workersRunning = 2;
    auto workerFn = [](const xr_vector<xr_string>& list, const size_t from, const size_t to)
    {
        setpriority(PRIO_PROCESS, 0, 10);
        for (size_t i = from; i < to; ++i)
            prefetch_encode_file(list[i].c_str());
        if (--workersRunning == 0)
            Msg("* ETC2 cache: prefetch done");
    };
    const size_t half = files.size() / 2;
    std::thread(workerFn, files, size_t(0), half).detach();
    std::thread(workerFn, files, half, files.size()).detach();
}
} // namespace etc2cache

static void etc2_upload_level(const u8* rgba, GLsizei w, GLsizei h, GLenum target,
                              GLint level, GLenum fmt)
{
    const GLsizei bw = (w + 3) / 4, bh = (h + 3) / 4;
    const GLsizei blocks = bw * bh;
    xr_vector<u64> enc(size_t(blocks) * (fmt == GL_COMPRESSED_RGB8_ETC2 ? 1 : 2));
    if (fmt == GL_COMPRESSED_RGB8_ETC2)
        CompressEtc2Rgb(reinterpret_cast<const u32*>(rgba), enc.data(), u32(blocks), size_t(w), true);
    else
        CompressEtc2Rgba(reinterpret_cast<const u32*>(rgba), enc.data(), u32(blocks), size_t(w), true);
    glCompressedTexSubImage2D(target, level, 0, 0, w, h, fmt,
                              blocks * (fmt == GL_COMPRESSED_RGB8_ETC2 ? 8 : 16), enc.data());
}

// Returns 0 when the format/target isn't a DXT 2D/cube texture (caller falls through).
static GLuint android_upload_dxt_as_etc2(const gli::texture& texture, cpcstr fn,
                                         const size_t img_size, GLint& out_w, GLint& out_h)
{
    const dxt::kind k = dxt::classify(texture.format());
    if (k == dxt::kind::none)
        return 0;
    if (texture.target() != gli::TARGET_2D && texture.target() != gli::TARGET_CUBE)
        return 0;

    while (glGetError() != GL_NO_ERROR)
        ;

    const glm::tvec3<GLsizei> ext0(texture.extent());
    const GLenum target = texture.target() == gli::TARGET_CUBE ? GL_TEXTURE_CUBE_MAP : GL_TEXTURE_2D;

    // disk cache: skip decode+encode entirely when this DDS was encoded before
    etc2cache::Header chdr;
    {
        string_path cpath;
        etc2cache::build_path(cpath, fn, img_size);
        if (IReader* r = FS.r_open(cpath))
        {
            etc2cache::Header h2;
            r->r(&h2, sizeof(h2));
            const bool dims_ok = h2.magic == etc2cache::MAGIC && h2.w == u32(ext0.x) &&
                h2.h == u32(ext0.y) && h2.levels == texture.levels() && h2.faces == texture.faces();
            if (dims_ok)
            {
                xr_vector<u8> payload(r->length() - sizeof(h2));
                r->r(payload.data(), payload.size());
                FS.r_close(r);
                chdr = h2;
                if (const GLuint tex = etc2cache::load(chdr, payload, target, fn, out_w, out_h))
                {
                    // warm-cache case: the level load produces ~1000 hits and
                    // no stores, so the prefetcher keys off hits as well
                    static std::atomic<u32> hits{ 0 };
                    if (++hits == 500)
                        etc2cache::kick_prefetch();
                    return tex;
                }
            }
            else
                FS.r_close(r);
        }
    }

    // The storage format is fixed for the whole texture. BC2/BC3 always carry
    // alpha; BC1 may use 1-bit transparency — decide once from the base level.
    GLenum fmt = GL_COMPRESSED_RGBA8_ETC2_EAC;
    if (k == dxt::kind::bc1)
    {
        xr_vector<u8> probe(size_t(ext0.x) * ext0.y * 4);
        dxt::decode_level(k, static_cast<const u8*>(texture.data(0, 0, 0)),
                          ext0.x, ext0.y, probe.data());
        bool has_alpha = false;
        for (size_t i = 3; i < probe.size() && !has_alpha; i += 4)
            has_alpha = probe[i] < 255;
        if (!has_alpha)
            fmt = GL_COMPRESSED_RGB8_ETC2;
    }

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(target, tex);
    glTexParameteri(target, GL_TEXTURE_BASE_LEVEL, 0);
    glTexParameteri(target, GL_TEXTURE_MAX_LEVEL, static_cast<GLint>(texture.levels() - 1));
    glTexStorage2D(target, static_cast<GLint>(texture.levels()), fmt, ext0.x, ext0.y);
    GLenum err = glGetError();
    if (err != GL_NO_ERROR)
    {
        Msg("! OpenGL: 0x%x: ETC2 storage (%dx%d, %zu levels) failed: '%s'",
            err, ext0.x, ext0.y, texture.levels(), fn);
        glDeleteTextures(1, &tex);
        return 0;
    }

    // Decode + encode all levels in parallel on the worker pool; uploads happen
    // on the GL thread as each level's encode completes. The encode is the CPU
    // bottleneck of the texture phase (hundreds of levels per level load).
    // unique_ptr: EncodeJob holds a mutex/condvar (non-movable)
    std::vector<std::unique_ptr<Etc2WorkerPool::EncodeJob>> jobs;
    jobs.reserve(texture.faces() * texture.levels());
    std::vector<size_t> jobIdx; // face*levels+level -> job index (upload order)
    jobIdx.reserve(texture.faces() * texture.levels());

    for (size_t face = 0; face < texture.faces(); ++face)
    {
        for (size_t level = 0; level < texture.levels(); ++level)
        {
            const glm::tvec3<GLsizei> ext(texture.extent(level));
            // etcpak reads full 4x4 blocks, so use the block-aligned size
            // (DXT files carry full blocks for partial edges).
            const GLsizei pad_w = (ext.x + 3) & ~3, pad_h = (ext.y + 3) & ~3;
            auto job = std::make_unique<Etc2WorkerPool::EncodeJob>();
            job->w = pad_w;
            job->h = pad_h;
            job->fmt = fmt;
            job->kind = k;
            job->src = static_cast<const u8*>(texture.data(0, face, level));
            jobIdx.push_back(jobs.size());
            Etc2WorkerPool::Get().submit(*job);
            jobs.push_back(std::move(job));
        }
    }

    // cache writer: accumulate every uploaded level so a successful upload can
    // be stored as one file
    xr_vector<u8> cachePayload;
    size_t cacheOff = 0;
    const size_t cbsize = fmt == GL_COMPRESSED_RGB8_ETC2 ? 8 : 16;
    {
        size_t total = 0;
        for (size_t face = 0; face < texture.faces(); ++face)
            for (size_t level = 0; level < texture.levels(); ++level)
            {
                const glm::tvec3<GLsizei> ext(texture.extent(level));
                total += size_t((ext.x + 3) / 4) * ((ext.y + 3) / 4) * cbsize;
            }
        cachePayload.resize(total);
    }

    size_t ji = 0;
    for (size_t face = 0; face < texture.faces(); ++face)
    {
        for (size_t level = 0; level < texture.levels(); ++level)
        {
            const glm::tvec3<GLsizei> ext(texture.extent(level));
            Etc2WorkerPool::EncodeJob& job = *jobs[jobIdx[ji++]];
            Etc2WorkerPool::Get().wait(job);
            const GLenum sub_target = texture.target() == gli::TARGET_CUBE
                ? static_cast<GLenum>(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face)
                : target;
            const GLsizei blocks = ((ext.x + 3) / 4) * ((ext.y + 3) / 4);
            const size_t bytes = size_t(blocks) * cbsize;
            glCompressedTexSubImage2D(sub_target, static_cast<GLint>(level), 0, 0, ext.x, ext.y,
                                      fmt, static_cast<GLsizei>(bytes), job.enc.data());
            memcpy(cachePayload.data() + cacheOff, job.enc.data(), bytes);
            cacheOff += bytes;
            err = glGetError();
            if (err != GL_NO_ERROR)
            {
                Msg("! OpenGL: 0x%x: ETC2 upload (face %zu level %zu) failed: '%s'",
                    err, face, level, fn);
                glDeleteTextures(1, &tex);
                return 0;
            }
            job.enc.clear();
            job.enc.shrink_to_fit();
            job.rgba.clear();
            job.rgba.shrink_to_fit();
        }
    }

    // persist for the next launches (keyed by path+size, so updated DDS re-encodes)
    {
        etc2cache::Header whdr;
        whdr.fmt = fmt;
        whdr.target = target;
        whdr.levels = static_cast<u32>(texture.levels());
        whdr.faces = static_cast<u32>(texture.faces());
        whdr.w = ext0.x;
        whdr.h = ext0.y;
        etc2cache::store(fn, img_size, whdr, cachePayload.data(), cachePayload.size());
        string_path lfn;
        xr_strcpy(lfn, sizeof(lfn), fn);
        xr_strlwr(lfn);
        Msg("* DXT -> ETC2: '%s'", lfn);
    }

    out_w = ext0.x;
    out_h = ext0.y;
    return tex;
}
#endif // XR_PLATFORM_ANDROID

// Upload a DXT-compressed gli texture as decoded RGBA8. Returns 0 when the format/target
// isn't a DXT 2D/cube texture (caller falls through to the regular path). out_w/out_h
// report the uploaded base-level size (may be smaller than the file's — see mip-skip).
static GLuint ios_upload_dxt_as_rgba8(const gli::texture& texture, cpcstr fn,
                                      GLint& out_w, GLint& out_h)
{
    const dxt::kind k = dxt::classify(texture.format());
    if (k == dxt::kind::none)
        return 0;

    // Volume textures (water_sbumpvolume): decode each depth slice of each level.
    // A DXT 3D level stores its slices' 4x4-block data consecutively.
    if (texture.target() == gli::TARGET_3D)
    {
        while (glGetError() != GL_NO_ERROR)
            ;
        const glm::tvec3<GLsizei> e0(texture.extent());
        GLuint tex = 0;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_3D, tex);
        glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_BASE_LEVEL, 0);
        glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAX_LEVEL, static_cast<GLint>(texture.levels() - 1));
        glTexStorage3D(GL_TEXTURE_3D, static_cast<GLint>(texture.levels()), GL_RGBA8, e0.x, e0.y, e0.z);
        GLenum err3 = glGetError();
        if (err3 != GL_NO_ERROR)
            Msg("! OpenGL: 0x%x: iOS DXT->RGBA8 3D storage (%dx%dx%d) failed: '%s'",
                err3, e0.x, e0.y, e0.z, fn);
        xr_vector<u8> slice(size_t(e0.x) * e0.y * 4);
        const size_t block_bytes = (k == dxt::kind::bc1 || k == dxt::kind::bc4) ? 8 : 16;
        for (size_t level = 0; level < texture.levels(); ++level)
        {
            const glm::tvec3<GLsizei> e(texture.extent(level));
            const size_t slice_bytes = size_t((e.x + 3) / 4) * ((e.y + 3) / 4) * block_bytes;
            const u8* src = static_cast<const u8*>(texture.data(0, 0, level));
            for (GLsizei z = 0; z < e.z; ++z)
            {
                dxt::decode_level(k, src + slice_bytes * z, e.x, e.y, slice.data());
                glTexSubImage3D(GL_TEXTURE_3D, static_cast<GLint>(level), 0, 0, z,
                                e.x, e.y, 1, GL_RGBA, GL_UNSIGNED_BYTE, slice.data());
                err3 = glGetError();
                if (err3 != GL_NO_ERROR)
                    Msg("! OpenGL: 0x%x: iOS DXT->RGBA8 3D upload (level %zu slice %d) failed: '%s'",
                        err3, level, z, fn);
            }
        }
        out_w = e0.x;
        out_h = e0.y;
        return tex;
    }

    if (texture.target() != gli::TARGET_2D && texture.target() != gli::TARGET_CUBE)
    {
        Msg("! iOS DXT decode: unsupported target for '%s' — skipped", fn);
        return 0;
    }

    // Decoding DXT to RGBA8 inflates GPU memory 4-8x and Apple Silicon memory is unified,
    // so it all counts toward the ~few-GB jetsam limit — a full CoP level prefetch hit
    // 1.6 GB and the process was killed on the first world frame. Drop top mip levels
    // until the base fits 1024px: one skipped level = 4x less memory for that texture,
    // and the on-screen difference on a phone display is negligible. UI textures are
    // exempt — font atlases and HUD art are sampled by texel position and must keep
    // their authored size.
    constexpr GLsizei k_ios_tex_cap = 1024;
    size_t skip = 0;
    const bool size_sensitive = strstr(fn, "ui\\") || strstr(fn, "ui/");
    if (!size_sensitive)
    {
        while (skip + 1 < texture.levels())
        {
            const glm::tvec3<GLsizei> e(texture.extent(skip));
            if (e.x <= k_ios_tex_cap && e.y <= k_ios_tex_cap)
                break;
            ++skip;
        }
    }

    const size_t gl_levels = texture.levels() - skip;
    const glm::tvec3<GLsizei> ext0(texture.extent(skip));
    const GLenum target = texture.target() == gli::TARGET_CUBE ? GL_TEXTURE_CUBE_MAP : GL_TEXTURE_2D;

    // GL error flags are STICKY: whatever some earlier path left pending (the unported
    // video-texture wrapper was raising 0x500/0x506 around texture loads) would show up in
    // OUR check and mis-attribute the failure. Drain the queue first, then check per stage.
    while (glGetError() != GL_NO_ERROR)
        ;

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(target, tex);
    glTexParameteri(target, GL_TEXTURE_BASE_LEVEL, 0);
    glTexParameteri(target, GL_TEXTURE_MAX_LEVEL, static_cast<GLint>(gl_levels - 1));
    glTexStorage2D(target, static_cast<GLint>(gl_levels), GL_RGBA8, ext0.x, ext0.y);
    GLenum err = glGetError();
    if (err != GL_NO_ERROR)
        Msg("! OpenGL: 0x%x: iOS DXT->RGBA8 storage (%dx%d, %zu levels) failed: '%s'",
            err, ext0.x, ext0.y, gl_levels, fn);

    xr_vector<u8> buf(size_t(ext0.x) * ext0.y * 4);
    for (size_t face = 0; face < texture.faces(); ++face)
    {
        for (size_t level = skip; level < texture.levels(); ++level)
        {
            const glm::tvec3<GLsizei> ext(texture.extent(level));
            dxt::decode_level(k, static_cast<const u8*>(texture.data(0, face, level)),
                              ext.x, ext.y, buf.data());
            // iOS diag (temporary, Track E): prove decoded channel order via telemetry.
            // Expected: sky cubemaps blue-dominant (B > R); terrain/grass warm/green
            // (R or G dominant). A B-dominant terrain or R-dominant sky here would mean
            // a channel swap between decode and sampling — remove once verified.
            if (face == 0 && level == skip
                && (strstr(fn, "sky\\") || strstr(fn, "sky/")
                    || strstr(fn, "terrain") || strstr(fn, "grass")))
            {
                u64 sum[4] = {};
                const size_t n = size_t(ext.x) * ext.y;
                for (size_t i = 0; i < n; ++i)
                {
                    sum[0] += buf[i * 4 + 0]; sum[1] += buf[i * 4 + 1];
                    sum[2] += buf[i * 4 + 2]; sum[3] += buf[i * 4 + 3];
                }
                Msg("* iOS diag: DXT '%s' gli_fmt=%d base %dx%d avg RGBA %u %u %u %u",
                    fn, int(texture.format()), ext.x, ext.y,
                    u32(sum[0] / n), u32(sum[1] / n), u32(sum[2] / n), u32(sum[3] / n));
            }
            const GLenum sub_target = texture.target() == gli::TARGET_CUBE
                ? static_cast<GLenum>(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face)
                : target;
            glTexSubImage2D(sub_target, static_cast<GLint>(level - skip), 0, 0, ext.x, ext.y,
                            GL_RGBA, GL_UNSIGNED_BYTE, buf.data());
            err = glGetError();
            if (err != GL_NO_ERROR)
                Msg("! OpenGL: 0x%x: iOS DXT->RGBA8 upload (face %zu level %zu) failed: '%s'",
                    err, face, level, fn);
        }
    }
    out_w = ext0.x;
    out_h = ext0.y;
    return tex;
}
#endif // XR_PLATFORM_APPLE_IOS

void fix_texture_name(pstr fn)
{
    pstr _ext = strext(fn);
    if (_ext &&
        (0 == xr_stricmp(_ext, ".tga") ||
            0 == xr_stricmp(_ext, ".dds") ||
            0 == xr_stricmp(_ext, ".bmp") ||
            0 == xr_stricmp(_ext, ".ogm")))
        *_ext = 0;
}

int get_texture_load_lod(LPCSTR fn)
{
    CInifile::Sect& sect = pSettings->r_section("reduce_lod_texture_list");

    for (const auto& item : sect.Data)
    {
        if (strstr(fn, item.first.c_str()))
        {
            if (psTextureLOD < 1)
                return 0;
            if (psTextureLOD < 3)
                return 1;
            return 2;
        }
    }

    if (psTextureLOD < 2)
        return 0;
    if (psTextureLOD < 4)
        return 1;
    return 2;
}

u32 calc_texture_size(int lod, u32 mip_cnt, size_t orig_size)
{
    if (1 == mip_cnt)
        return orig_size;

    int _lod = lod;
    float res = float(orig_size);

    while (_lod > 0)
    {
        --_lod;
        res -= res / 1.333f;
    }
    return iFloor(res);
}

GLuint CRender::texture_load(LPCSTR fRName, u32& ret_msize, GLenum& ret_desc, GLint& ret_width, GLint& ret_height)
{
    // Level-0 extents are reported from the image itself: OpenGL ES 3.0 has no
    // glGetTexLevelParameteriv (it's 3.1+), so CTexture::desc_update can't query them
    // back from GL on device — the font renderer crashed to a NULL glad entry doing so.
    ret_width = ret_height = 0;
    ret_msize = 0;
    R_ASSERT1_CURE(fRName && fRName[0], { return 0; });

    GLuint pTexture = 0;
    string_path fn;
    {
        // make file name
        string_path fname;
        xr_strcpy(fname, fRName);
        fix_texture_name(fname);

        // Call to FS.exist WRITES to fn !

        if (!FS.exist(fn, "$game_textures$", fname, ".dds") && strstr(fname, "_bump"))
        {
            Msg("! Fallback to default bump map: %s", fname);
            if (strstr(fname, "_bump#"))
                R_ASSERT1_CURE(FS.exist(fn, "$game_textures$", "ed\\ed_dummy_bump#", ".dds"), return 0);
            else
                R_ASSERT1_CURE(FS.exist(fn, "$game_textures$", "ed\\ed_dummy_bump", ".dds"), return 0);
        }
        else
        {
            bool exist = false;

            for (cpcstr folder : { "$level$", "$game_saves$", "$game_textures$" })
            {
                exist = FS.exist(fn, folder, fname, ".dds");
                if (exist)
                    break;
            }

            if (!exist)
            {
                Msg("! Can't find texture '%s'", fname);
                if (!FS.exist(fn, "$game_textures$", "ed\\ed_not_existing_texture", ".dds"))
                    return 0;
            }
        }
    }

    // Load and get header
    IReader* S = FS.r_open(fn);
    R_ASSERT2_CURE(S, fn, { return 0; });
    size_t img_size = S->length();
#ifdef DEBUG
    Msg("* Loaded: %s[%d]b", fn, img_size);
#endif // DEBUG
    gli::texture texture = gli::load((char*)S->pointer(), img_size);
    R_ASSERT2(!texture.empty(), fn);

    u32 mip_cnt = u32(-1); // XXX: write to it when reading with GLI!

#if defined(XR_PLATFORM_APPLE_IOS) || defined(XR_PLATFORM_ANDROID)
#if defined(XR_PLATFORM_ANDROID)
    // Android: re-encode DXT as ETC2 (mandatory on every GLES 3.0 device).
    // ~4x less GPU memory than RGBA8 decode and the full mip chain is kept
    // (the decode path below caps at 1024px). Falls back to decode on failure.
    if (const GLuint enc = android_upload_dxt_as_etc2(texture, fn, img_size, ret_width, ret_height))
    {
        FS.r_close(S);
        xr_strlwr(fn);
        ret_desc = texture.target() == gli::TARGET_CUBE ? GL_TEXTURE_CUBE_MAP : GL_TEXTURE_2D;
        const int lod = is_target_cube(texture.target()) ? 0 : get_texture_load_lod(fn);
        ret_msize = calc_texture_size(lod, static_cast<u32>(texture.levels()), img_size);
        // the encode/cache-hit messages are printed inside android_upload_dxt_as_etc2
        return enc;
    }
#endif // XR_PLATFORM_ANDROID
    // DXT assets can't be uploaded on ES — decode to RGBA8 (see ios_upload_dxt_as_rgba8).
    if (const GLuint decoded = ios_upload_dxt_as_rgba8(texture, fn, ret_width, ret_height))
    {
        FS.r_close(S);
        xr_strlwr(fn);
        ret_desc = texture.target() == gli::TARGET_CUBE ? GL_TEXTURE_CUBE_MAP
            : texture.target() == gli::TARGET_3D ? GL_TEXTURE_3D
                                                 : GL_TEXTURE_2D;
        const int lod = is_target_cube(texture.target()) ? 0 : get_texture_load_lod(fn);
        ret_msize = calc_texture_size(lod, static_cast<u32>(texture.levels()), img_size);
        return decoded;
    }
    // Non-DXT path: translate with the ES profile so external formats/types are ES-legal
    // (ES 3.0 has no GL_BGRA upload; the ES profile maps BGRA8 to RGBA + texture swizzle).
    gli::gl GL(gli::gl::PROFILE_ES30);

    // Legacy uncompressed layouts (BGR8, luminance/alpha fonts, V8U8 water normals, ...)
    // translate to enums core ES 3.0 rejects — ~130 pfx/water/ui files died with 0x500 at
    // glTexStorage2D on device (no particles, no water). Whitelist the ES-legal externals
    // and CPU-convert everything else to plain RGBA8 (gli::convert unpacks any
    // uncompressed source). Log the original format id so leftovers stay diagnosable.
    if (!gli::is_compressed(texture.format()) && texture.format() != gli::FORMAT_RGBA8_UNORM_PACK8)
    {
        const gli::gl::format probe = GL.translate(texture.format(), texture.swizzles());
        // ES 3.0 validates the FULL internal/external/type triple at glTexSubImage2D.
        // Checking internal and external independently let inconsistent pairs through:
        // X8R8G8B8 -> gli BGRX8 translates to internal RGB8 + external RGBA, which is
        // 0x502 on ES. Whitelist consistent pairs, and only ES-3.0 types (the *_REV
        // packed types of some gli formats do not exist in ES).
        const bool pair_ok =
            (probe.External == gli::gl::EXTERNAL_RED && probe.Internal == gli::gl::INTERNAL_R8_UNORM)
            || (probe.External == gli::gl::EXTERNAL_RG && probe.Internal == gli::gl::INTERNAL_RG8_UNORM)
            || (probe.External == gli::gl::EXTERNAL_RGB
                && (probe.Internal == gli::gl::INTERNAL_RGB8_UNORM
                    || probe.Internal == gli::gl::INTERNAL_SRGB8
                    || probe.Internal == gli::gl::INTERNAL_R5G6B5))
            || (probe.External == gli::gl::EXTERNAL_RGBA
                && (probe.Internal == gli::gl::INTERNAL_RGBA8_UNORM
                    || probe.Internal == gli::gl::INTERNAL_SRGB8_ALPHA8
                    || probe.Internal == gli::gl::INTERNAL_RGB5A1
                    || probe.Internal == gli::gl::INTERNAL_RGBA4));
        const bool type_ok = probe.Type == gli::gl::TYPE_U8
            || probe.Type == gli::gl::TYPE_UINT16_R5G6B5
            || probe.Type == gli::gl::TYPE_UINT16_RGB5A1
            || probe.Type == gli::gl::TYPE_UINT16_RGBA4;
        if (!pair_ok || !type_ok)
        {
            const int orig_fmt = int(texture.format());
            switch (texture.target())
            {
            case gli::TARGET_2D:
                texture = gli::convert(gli::texture2d(texture), gli::FORMAT_RGBA8_UNORM_PACK8);
                break;
            case gli::TARGET_CUBE:
                texture = gli::convert(gli::texture_cube(texture), gli::FORMAT_RGBA8_UNORM_PACK8);
                break;
            case gli::TARGET_3D:
                texture = gli::convert(gli::texture3d(texture), gli::FORMAT_RGBA8_UNORM_PACK8);
                break;
            default:
                break;
            }
            Msg("* iOS: converted legacy texture format %d (internal 0x%x external 0x%x) -> RGBA8: '%s'",
                orig_fmt, probe.Internal, probe.External, fn);
        }
    }
#else
    gli::gl GL(gli::gl::PROFILE_GL33);
#endif

    gli::gl::format const format = GL.translate(texture.format(), texture.swizzles());
    GLenum target = GL.translate(texture.target());

#if defined(XR_PLATFORM_APPLE_IOS) || defined(XR_PLATFORM_ANDROID)
    // GL error flags are STICKY. The DXT branch drains them before its checks; this path
    // did NOT — a single unchecked error from an earlier op (video path, sampler setup)
    // gets mis-attributed to the first normal-path texture that checks. The device logged
    // 129 identical "Invalid 2D texture" 0x500s here whose conversions never triggered —
    // drain first so a real failure is really ours, and make the message carry the format.
    while (glGetError() != GL_NO_ERROR)
        ;

    // gli keeps texel rows tightly packed, but GL's default GL_UNPACK_ALIGNMENT is 4:
    // any 24-bit (BGR8/RGB8) level whose row size isn't a multiple of 4 — e.g. the
    // 2-px-wide tail mips of every power-of-two chain — uploads with a wrong row
    // stride (skewed/garbage texels). Tight packing is always correct for gli data.
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
#endif

    glGenTextures(1, &pTexture);
    glBindTexture(target, pTexture);

    glTexParameteri(target, GL_TEXTURE_BASE_LEVEL, 0);
    glTexParameteri(target, GL_TEXTURE_MAX_LEVEL, static_cast<GLint>(texture.levels() - 1));

    if (gli::gl::EXTERNAL_RED != format.External) // skip for proper greyscale-alpha font textures
    {
#if defined(XR_PLATFORM_APPLE_IOS) || defined(XR_PLATFORM_ANDROID)
        // The vector GL_TEXTURE_SWIZZLE_RGBA pname is desktop-GL only — OpenGL ES 3.0 has
        // just the per-channel pnames. The vector call raised GL_INVALID_ENUM on EVERY
        // normal-path texture (the sticky error behind all 129 phantom "Invalid 2D
        // texture" logs) and the swizzle silently never applied (BGRA assets showed with
        // red/blue swapped). Set the four channels individually — legal on both APIs.
        glTexParameteri(target, GL_TEXTURE_SWIZZLE_R, format.Swizzles[gli::SWIZZLE_RED]);
        glTexParameteri(target, GL_TEXTURE_SWIZZLE_G, format.Swizzles[gli::SWIZZLE_GREEN]);
        glTexParameteri(target, GL_TEXTURE_SWIZZLE_B, format.Swizzles[gli::SWIZZLE_BLUE]);
        glTexParameteri(target, GL_TEXTURE_SWIZZLE_A, format.Swizzles[gli::SWIZZLE_ALPHA]);
#else
        glTexParameteriv(target, GL_TEXTURE_SWIZZLE_RGBA, &format.Swizzles[gli::SWIZZLE_RED]);
#endif
    }

    glm::tvec3<GLsizei> const tex_extent(texture.extent());

    GLenum err;
    switch (texture.target())
    {
    case gli::TARGET_2D:
    case gli::TARGET_CUBE:
        glTexStorage2D(target, static_cast<GLint>(texture.levels()), format.Internal,
                       tex_extent.x, tex_extent.y);
        err = glGetError();
        if (err != GL_NO_ERROR)
        {
            VERIFY(err == GL_NO_ERROR);
            Msg("! OpenGL: 0x%x: Invalid 2D texture (gli fmt %d, int 0x%x ext 0x%x type 0x%x, compressed %d): '%s'",
                err, int(texture.format()), format.Internal, format.External, format.Type,
                int(gli::is_compressed(texture.format())), fn);
        }
        break;
    case gli::TARGET_3D:
    case gli::TARGET_CUBE_ARRAY:
        glTexStorage3D(target, static_cast<GLint>(texture.levels()), format.Internal,
                       tex_extent.x, tex_extent.y, tex_extent.z);
        err = glGetError();
        if (err != GL_NO_ERROR)
        {
            VERIFY(err == GL_NO_ERROR);
            Msg("! OpenGL: 0x%x: Invalid 3D texture: '%s'", err, fn);
        }
        break;
    default:
        NODEFAULT;
        break;
    }

    for (size_t layer = 0; layer < texture.layers(); ++layer)
    {
        for (size_t face = 0; face < texture.faces(); ++face)
        {
            for (size_t level = 0; level < texture.levels(); ++level)
            {
                glm::tvec3<GLsizei> const tex_level_extent(texture.extent(level));
                GLenum sub_target = gli::is_target_cube(texture.target())
                         ? static_cast<GLenum>(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face)
                         : target;

                switch (texture.target())
                {
                case gli::TARGET_2D:
                case gli::TARGET_CUBE:
                {
                    if (gli::is_compressed(texture.format()))
                    {
                        glCompressedTexSubImage2D(sub_target, static_cast<GLint>(level),
                                    0, 0, tex_level_extent.x, tex_level_extent.y,
                                    format.Internal, static_cast<GLsizei>(texture.size(level)),
                                    texture.data(layer, face, level));
                        err = glGetError();
                        if (err != GL_NO_ERROR)
                        {
                            VERIFY(err == GL_NO_ERROR);
                            Msg("! OpenGL: 0x%x: Invalid 2D compressed subtexture: '%s'", err, fn);
                        }
                    }
                    else
                    {
                        glTexSubImage2D(sub_target, static_cast<GLint>(level),
                                    0, 0, tex_level_extent.x, tex_level_extent.y,
                                    format.External, format.Type,
                                    texture.data(layer, face, level));
                        err = glGetError();
                        if (err != GL_NO_ERROR)
                        {
                            VERIFY(err == GL_NO_ERROR);
                            Msg("! OpenGL: 0x%x: Invalid 2D subtexture: '%s'", err, fn);
                        }

                    }
                    break;
                }
                case gli::TARGET_3D:
                case gli::TARGET_CUBE_ARRAY:
                {
                    if (gli::is_compressed(texture.format()))
                    {
                        glCompressedTexSubImage3D(target, static_cast<GLint>(level),
                                    0, 0, 0, tex_level_extent.x, tex_level_extent.y, tex_level_extent.z,
                                    format.Internal, static_cast<GLsizei>(texture.size(level)),
                                    texture.data(layer, face, level));
                        err = glGetError();
                        if (err != GL_NO_ERROR)
                        {
                            VERIFY(err == GL_NO_ERROR);
                            Msg("! OpenGL: 0x%x: Invalid compressed 3D subtexture: '%s'", err, fn);
                        }
                    }
                    else
                    {
                        glTexSubImage3D(target, static_cast<GLint>(level),
                                    0, 0, 0, tex_level_extent.x, tex_level_extent.y, tex_level_extent.z,
                                    format.External, format.Type,
                                    texture.data(layer, face, level));
                        err = glGetError();
                        if (err != GL_NO_ERROR)
                        {
                            VERIFY(err == GL_NO_ERROR);
                            Msg("! OpenGL: 0x%x: Invalid 3D subtexture: '%s'", err, fn);
                        }
                    }
                    break;
                }
                default:
                    NODEFAULT;
                    break;
                }
            }
        }
    }

    FS.r_close(S);

    xr_strlwr(fn);
    ret_desc = target;
    ret_width = tex_extent.x;
    ret_height = tex_extent.y;
    int img_loaded_lod = is_target_cube(texture.target()) ? 0 : get_texture_load_lod(fn);
    ret_msize = calc_texture_size(img_loaded_lod, mip_cnt, img_size);
    return pTexture;
}
} // namespace xray::render::RENDER_NAMESPACE
