#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

// Single-texture conversion: DDS in, ASTC 4x4 KTX1 out.
//
// Used by the on-device texture preparation (texprep.cpp). The desktop
// equivalent is tools/texconv.py, which produces the same containers with the
// astcenc command line tool.
//
// Why KTX1 with an ASTC payload: the renderer loads texture containers through
// gli (Externals/gli), and gli only understands KTX1 ("KTX 11"); KTX2 is not
// supported. The container therefore carries the ASTC 4x4 internal format that
// the GLES driver expects (GL_COMPRESSED_RGBA_ASTC_4x4_KHR, 0x93B0), and the
// file is stored with a .ktx2 suffix, which is the slot the renderer prefers on
// ASTC capable devices (see glTexture.cpp).

namespace texprep
{
class TextureConverter
{
public:
    enum class Outcome
    {
        Converted, // outKtx holds a complete KTX1 container
        Skipped,   // source not supported (cubemap, unknown format, ...)
        Failed,    // ASTC encoder error
    };

    // One instance owns one astcenc context; astcenc contexts are not
    // thread-safe, so create one converter per worker thread.
    TextureConverter();
    ~TextureConverter();

    TextureConverter(const TextureConverter&) = delete;
    TextureConverter& operator=(const TextureConverter&) = delete;

    // False when the ASTC encoder could not be initialised.
    bool IsReady() const;

    // Decodes `data` (a whole DDS file) and encodes every mip level as ASTC
    // 4x4. Textures that ship without mip levels get a box filtered chain, so
    // minification does not alias. outKtx is only touched on success.
    Outcome Convert(const void* data, size_t size, std::vector<uint8_t>& outKtx);

private:
    struct Impl;
    Impl* m_impl;
};
} // namespace texprep
