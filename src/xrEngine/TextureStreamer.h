#pragma once

#include "xrCore/xrCore.h"
#include "xrCommon/xr_string.h"
#include "xrEngine/Engine.h" // ENGINE_API

#include <functional>
#include <map>

//! GPU texture streaming for memory-constrained devices (Android).
//!
//! OpenGL ES has no way to release individual mip levels of a texture, so
//! streaming works on whole textures:
//!   * every texture uploaded by the render backend is registered here;
//!   * the streamer tracks the last frame in which a texture was actually
//!     bound for drawing (see CTexture::apply_normal);
//!   * when the resident set exceeds the configured GPU budget, the least
//!     recently used textures are released through a callback provided by the
//!     backend (CTexture::Unload deletes the GL objects);
//!   * reloading is lazy and automatic: CTexture::Unload() resets the texture
//!     to its unloaded state, so the engine re-runs CTexture::Load() the next
//!     time the texture is bound (this includes the backend bind-state cache,
//!     which is invalidated together with the release).
class ENGINE_API CTextureStreamer
{
public:
    using ReleaseCallback = std::function<void()>;

    CTextureStreamer();
    ~CTextureStreamer();

    void BeginFrame();
    void EndFrame();

    //! Called by the backend right after a texture was uploaded to the GPU.
    void RegisterTexture(LPCSTR name, u64 gpu_bytes, ReleaseCallback release);
    //! Must be called before the CTexture instance dies so the callback won't dangle.
    void UnregisterTexture(LPCSTR name);
    //! Called when a texture is bound for drawing (one lookup per frame is enough).
    void RegisterVisible(LPCSTR name);

    void SetEnabled(bool enabled)
    {
        // When streaming is turned back on, don't evict textures that were in
        // active use while it was off: give them a fresh stamp.
        if (enabled && !m_enabled)
        {
            for (auto& pair : m_textures)
                pair.second.last_use_frame = m_frame;
        }
        m_enabled = enabled;
    }
    bool IsEnabled() const { return m_enabled; }

    void SetBudgetGPUBytes(u64 bytes) { m_budget_bytes = bytes; }
    u64 GetBudgetGPUBytes() const { return m_budget_bytes; }
    u64 GetUsedGPUBytes() const { return m_used_bytes; }
    u32 GetEvictionCount() const { return m_eviction_count; }

    void DumpStats() const;

private:
    struct Entry
    {
        u64 bytes = 0;
        u64 last_use_frame = 0;
        bool resident = false;
        ReleaseCallback release;
    };

    void EvictOverBudget();

    std::map<xr_string, Entry> m_textures;
    u64 m_budget_bytes;
    u64 m_used_bytes; //!< bytes of currently resident (uploaded) textures
    u64 m_frame;
    u32 m_eviction_count;
    u32 m_min_idle_frames; //!< textures used more recently than this are never evicted
    bool m_enabled;
};

extern ENGINE_API CTextureStreamer* g_texture_streamer;
