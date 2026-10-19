#include "stdafx.h"
#include "TextureStreamer.h"

#include "../xrCore/log.h"

#include <algorithm>

CTextureStreamer* g_texture_streamer = nullptr;

CTextureStreamer::CTextureStreamer()
    : m_budget_bytes(256ull * 1024 * 1024)
    , m_used_bytes(0)
    , m_frame(0)
    , m_eviction_count(0)
    , m_min_idle_frames(240) // ~4 s at 60 fps / ~8 s at 30 fps
    , m_enabled(true)
{
    g_texture_streamer = this;
}

CTextureStreamer::~CTextureStreamer()
{
    if (g_texture_streamer == this)
        g_texture_streamer = nullptr;
}

void CTextureStreamer::BeginFrame()
{
    if (!m_enabled)
        return;

    ++m_frame;
}

void CTextureStreamer::EndFrame()
{
    if (!m_enabled)
        return;

    if (m_used_bytes > m_budget_bytes)
        EvictOverBudget();
}

void CTextureStreamer::RegisterTexture(LPCSTR name, u64 gpu_bytes, ReleaseCallback release)
{
    if (!name || !name[0] || !gpu_bytes)
        return;

    Entry& entry = m_textures[name];

    // A texture that got unloaded and reloaded re-registers here while its
    // previous entry is still tracked; account for the stale size first.
    if (entry.resident)
        m_used_bytes -= entry.bytes;

    entry.bytes = gpu_bytes;
    entry.last_use_frame = m_frame;
    entry.resident = true;
    entry.release = std::move(release);

    m_used_bytes += gpu_bytes;
}

void CTextureStreamer::UnregisterTexture(LPCSTR name)
{
    auto it = m_textures.find(name);
    if (it == m_textures.end())
        return;

    if (it->second.resident && m_used_bytes >= it->second.bytes)
        m_used_bytes -= it->second.bytes;

    m_textures.erase(it);
}

void CTextureStreamer::RegisterVisible(LPCSTR name)
{
    if (!m_enabled)
        return;

    auto it = m_textures.find(name);
    if (it != m_textures.end())
        it->second.last_use_frame = m_frame;
}

void CTextureStreamer::EvictOverBudget()
{
    struct Candidate
    {
        xr_string name;
        u64 last_use;
    };

    xr_vector<Candidate> candidates;
    candidates.reserve(m_textures.size());

    for (const auto& [name, entry] : m_textures)
    {
        if (!entry.resident || entry.bytes == 0)
            continue;
        // Never evict textures that are still in active use: that would
        // reload them on the very next frame and thrash the I/O.
        if (m_frame - entry.last_use_frame <= m_min_idle_frames)
            continue;
        candidates.push_back({name, entry.last_use_frame});
    }

    std::sort(candidates.begin(), candidates.end(),
        [](const Candidate& a, const Candidate& b) { return a.last_use < b.last_use; });

    // Free a little more than required (10% hysteresis) so eviction runs
    // rarely instead of every frame.
    const u64 target = m_budget_bytes - m_budget_bytes / 10;
    u32 evicted = 0;

    for (const Candidate& candidate : candidates)
    {
        if (m_used_bytes <= target)
            break;

        auto it = m_textures.find(candidate.name);
        if (it == m_textures.end())
            continue;

        Entry& entry = it->second;
        if (!entry.resident)
            continue;

        // Mark as dropped before invoking the callback: the callback deletes
        // the GL objects and resets the texture to the "not loaded" state, so
        // the next bind re-runs CTexture::Load().
        entry.resident = false;
        entry.last_use_frame = m_frame;
        m_used_bytes -= entry.bytes;
        ++m_eviction_count;
        ++evicted;

        if (entry.release)
            entry.release();
    }

    if (evicted)
    {
        Msg("* TextureStreamer: evicted %u texture(s), resident %.1f/%.1f MB, total evictions: %u",
            evicted, float(m_used_bytes) / (1024.f * 1024.f),
            float(m_budget_bytes) / (1024.f * 1024.f), m_eviction_count);
    }
}

void CTextureStreamer::DumpStats() const
{
    u32 tracked = 0;
    u32 resident = 0;

    for (const auto& [name, entry] : m_textures)
    {
        ++tracked;
        if (entry.resident)
            ++resident;
    }

    Msg("* TextureStreamer: %s", m_enabled ? "enabled" : "disabled");
    Msg("*   budget:   %.1f MB", float(m_budget_bytes) / (1024.f * 1024.f));
    Msg("*   resident: %.1f MB across %u/%u texture(s)",
        float(m_used_bytes) / (1024.f * 1024.f), resident, tracked);
    Msg("*   evictions: %u, frame: %llu, min idle frames: %u",
        m_eviction_count, static_cast<unsigned long long>(m_frame), m_min_idle_frames);
}
