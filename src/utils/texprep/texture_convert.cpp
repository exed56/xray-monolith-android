#include "texture_convert.h"

// bcdec: the same DXT1/3/5 decoder the renderer uses for its CPU fallback.
// BCDEC_STATIC keeps the implementation private to this translation unit, so it
// cannot clash with the copy inside libxrRender_GL.
#define BCDEC_STATIC
#define BCDEC_IMPLEMENTATION
#include "../../Layers/xrRenderGL/bcdec.h"

#include <gli/gli.hpp>

#include <astcenc.h>

#include <algorithm>
#include <cstring>
#include <iterator>
#include <utility>

#include <glm/glm.hpp>

namespace texprep
{
namespace
{
// 4x4 blocks: the lowest common denominator that every Adreno/Mali part with
// ASTC support understands, and the same block size the desktop tool uses.
constexpr unsigned kAstcBlockX = 4;
constexpr unsigned kAstcBlockY = 4;
// Search preset "medium": the value tools/texconv.py passes to the astcenc
// command line tool. astcenc.h declares the preset as `static const float`
// (not constexpr), so the number is spelled out here.
constexpr float kAstcQuality = 60.0f;

// KTX1 container constants (the only container format gli can read).
constexpr uint8_t kKtx1Identifier[12] = { 0xAB, 'K', 'T', 'X', ' ', '1', '1', 0xBB, '\r', '\n', 0x1A, '\n' };
constexpr uint32_t kKtx1Endianness = 0x04030201;
constexpr uint32_t kGlInternalFormatAstc4x4 = 0x93B0; // GL_COMPRESSED_RGBA_ASTC_4x4_KHR
constexpr uint32_t kGlBaseInternalFormatRgba = 0x1908; // GL_RGBA

struct DecodedLevel
{
    uint32_t width = 0;
    uint32_t height = 0;
    std::vector<uint8_t> pixels; // RGBA8
};

struct DecodedTexture
{
    // Level 0 first; every level is a full mip level of the chain.
    std::vector<DecodedLevel> levels;
};

enum class FastDxtKind
{
    None,
    BC1,
    BC2,
    BC3,
};

FastDxtKind FastDxtKindOf(gli::format format)
{
    switch (format)
    {
    case gli::FORMAT_RGB_DXT1_UNORM_BLOCK8:
    case gli::FORMAT_RGB_DXT1_SRGB_BLOCK8:
    case gli::FORMAT_RGBA_DXT1_UNORM_BLOCK8:
    case gli::FORMAT_RGBA_DXT1_SRGB_BLOCK8:
        return FastDxtKind::BC1;
    case gli::FORMAT_RGBA_DXT3_UNORM_BLOCK16:
    case gli::FORMAT_RGBA_DXT3_SRGB_BLOCK16:
        return FastDxtKind::BC2;
    case gli::FORMAT_RGBA_DXT5_UNORM_BLOCK16:
    case gli::FORMAT_RGBA_DXT5_SRGB_BLOCK16:
        return FastDxtKind::BC3;
    default:
        return FastDxtKind::None;
    }
}

// Reads a little endian 32 bit value; DDS headers are little endian regardless
// of the host.
uint32_t ReadU32(const uint8_t* data)
{
    return uint32_t(data[0]) | (uint32_t(data[1]) << 8) | (uint32_t(data[2]) << 16) | (uint32_t(data[3]) << 24);
}

bool MasksMatch(const gli::dx& ddsFormats, const glm::u32vec4& mask, gli::format format)
{
    return glm::all(glm::equal(mask, ddsFormats.translate(format).Mask));
}

// Every uncompressed layout the DDS loader recognises, keyed by the bit count
// of the header (the loader asserts on all other bit counts).
bool UncompressedDdsFormatIsSupported(const gli::dx& ddsFormats, const glm::u32vec4& mask, uint32_t bitsPerPixel)
{
    switch (bitsPerPixel)
    {
    case 8:
        return MasksMatch(ddsFormats, mask, gli::FORMAT_RG4_UNORM_PACK8)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_L8_UNORM_PACK8)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_A8_UNORM_PACK8)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_R8_UNORM_PACK8)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_RG3B2_UNORM_PACK8);
    case 16:
        return MasksMatch(ddsFormats, mask, gli::FORMAT_RGBA4_UNORM_PACK16)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_BGRA4_UNORM_PACK16)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_R5G6B5_UNORM_PACK16)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_B5G6R5_UNORM_PACK16)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_RGB5A1_UNORM_PACK16)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_BGR5A1_UNORM_PACK16)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_LA8_UNORM_PACK8)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_RG8_UNORM_PACK8)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_L16_UNORM_PACK16)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_A16_UNORM_PACK16)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_R16_UNORM_PACK16);
    case 24:
        return MasksMatch(ddsFormats, mask, gli::FORMAT_RGB8_UNORM_PACK8)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_BGR8_UNORM_PACK8);
    case 32:
        return MasksMatch(ddsFormats, mask, gli::FORMAT_BGR8_UNORM_PACK32)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_BGRA8_UNORM_PACK8)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_RGBA8_UNORM_PACK8)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_RGB10A2_UNORM_PACK32)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_LA16_UNORM_PACK16)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_RG16_UNORM_PACK16)
            || MasksMatch(ddsFormats, mask, gli::FORMAT_R32_SFLOAT_PACK32);
    default:
        return false;
    }
}

// The DDS loader resolves the pixel format without a fallback: a file whose
// format it does not know keeps the undefined format, and the storage size is
// then computed from an out of bounds format table lookup (release builds
// compile the assert away). texprep walks over every texture of a game --
// including the ones a level may never load -- so the header is checked
// against the very tables the loader uses before the file is handed over.
// Returns true when a file is not a DDS at all: the loader rejects those
// before it touches any format.
bool DdsFormatIsKnown(const gli::dx& ddsFormats, const uint8_t* data, size_t size)
{
    constexpr size_t kDdsHeaderSize = 128; // magic + DDS_HEADER
    if (!data || size < 4 || memcmp(data, "DDS ", 4) != 0)
        return true;
    if (size < kDdsHeaderSize)
        return false; // a truncated DDS: the loader would read past the buffer
    if (ReadU32(data + 4) != 124) // DDS_HEADER size
        return false;

    // DDS_HEADER: the pixel format descriptor starts at offset 76
    // (43 DWORDs of header plus the 4 byte magic).
    const uint8_t* pixelFormat = data + 76;
    if (ReadU32(pixelFormat) != 32) // DDS_PIXELFORMAT size
        return false;

    const uint32_t flags = ReadU32(pixelFormat + 4);
    const uint32_t fourCC = ReadU32(pixelFormat + 8);
    const uint32_t bitsPerPixel = ReadU32(pixelFormat + 12);
    const glm::u32vec4 mask(ReadU32(pixelFormat + 16), ReadU32(pixelFormat + 20),
        ReadU32(pixelFormat + 24), ReadU32(pixelFormat + 28));

    constexpr uint32_t kRgbFlags = uint32_t(gli::dx::DDPF_RGB | gli::dx::DDPF_ALPHAPIXELS | gli::dx::DDPF_ALPHA
        | gli::dx::DDPF_YUV | gli::dx::DDPF_LUMINANCE);

    // Same order as the loader: the mask based layouts come first, the
    // four character codes only when the bit count rules them out.
    if ((flags & kRgbFlags) != 0 && bitsPerPixel > 0 && bitsPerPixel < 64)
        return UncompressedDdsFormatIsSupported(ddsFormats, mask, bitsPerPixel);

    if ((flags & uint32_t(gli::dx::DDPF_FOURCC)) == 0)
        return false;

    // DX10 and GLI1 files carry a second header with another format
    // enumeration. These games are D3D9 era and never use them, so they are
    // left alone instead of being guessed at.
    if (fourCC == uint32_t(gli::dx::D3DFMT_DX10) || fourCC == uint32_t(gli::dx::D3DFMT_GLI1))
        return false;

    // Same lookup as the loader, including the BC4/BC5 aliases it applies to
    // the four character code before the format table is searched.
    uint32_t remapped = fourCC;
    switch (remapped)
    {
    case uint32_t(gli::dx::D3DFMT_BC4U): remapped = uint32_t(gli::dx::D3DFMT_ATI1); break;
    case uint32_t(gli::dx::D3DFMT_BC4S): remapped = uint32_t(gli::dx::D3DFMT_AT1N); break;
    case uint32_t(gli::dx::D3DFMT_BC5U): remapped = uint32_t(gli::dx::D3DFMT_ATI2); break;
    case uint32_t(gli::dx::D3DFMT_BC5S): remapped = uint32_t(gli::dx::D3DFMT_AT2N); break;
    default: break;
    }

    for (int index = gli::FORMAT_FIRST; index <= gli::FORMAT_LAST; ++index)
    {
        if (uint32_t(ddsFormats.translate(gli::format(index)).D3DFormat) == remapped)
            return true;
    }
    return false;
}

// Channel source of one output component, as the format asks for it (see the
// swizzle column of gli's format table).
uint8_t SwizzleValue(gli::swizzle channel, const uint8_t* stored)
{
    switch (channel)
    {
    case gli::SWIZZLE_RED: return stored[0];
    case gli::SWIZZLE_GREEN: return stored[1];
    case gli::SWIZZLE_BLUE: return stored[2];
    case gli::SWIZZLE_ALPHA: return stored[3];
    case gli::SWIZZLE_ONE: return 255;
    case gli::SWIZZLE_ZERO:
    default: return 0;
    }
}

// gli hands the pixel data over in the order the file stores it: a BGRA texture
// reads back as "blue, green, red, alpha" and a luminance texture as a single
// red channel. The renderer compensates with GL_TEXTURE_SWIZZLE_* when such a
// texture is uploaded, but an encoded texture has to be sampled as plain RGBA,
// so the swizzle of the source format is baked into the pixels here. For the
// DXT formats the swizzle is the identity, so this is a no-op for them.
void ApplySwizzles(const gli::swizzles& swizzles, DecodedTexture& texture)
{
    if (swizzles.r == gli::SWIZZLE_RED && swizzles.g == gli::SWIZZLE_GREEN
        && swizzles.b == gli::SWIZZLE_BLUE && swizzles.a == gli::SWIZZLE_ALPHA)
    {
        return;
    }

    for (DecodedLevel& level : texture.levels)
    {
        for (size_t offset = 0; offset + 4 <= level.pixels.size(); offset += 4)
        {
            const uint8_t stored[4] = { level.pixels[offset + 0], level.pixels[offset + 1],
                level.pixels[offset + 2], level.pixels[offset + 3] };
            level.pixels[offset + 0] = SwizzleValue(swizzles.r, stored);
            level.pixels[offset + 1] = SwizzleValue(swizzles.g, stored);
            level.pixels[offset + 2] = SwizzleValue(swizzles.b, stored);
            level.pixels[offset + 3] = SwizzleValue(swizzles.a, stored);
        }
    }
}

void DecodeDxtBlock(FastDxtKind kind, const uint8_t* src, uint8_t* dst, int dstPitch)
{
    switch (kind)
    {
    case FastDxtKind::BC1:
        bcdec_bc1(src, dst, dstPitch);
        break;
    case FastDxtKind::BC2:
        bcdec_bc2(src, dst, dstPitch);
        break;
    case FastDxtKind::BC3:
        bcdec_bc3(src, dst, dstPitch);
        break;
    default:
        break;
    }
}

// Decodes one mip level. Sizes that are not a multiple of four use a scratch
// block for the right/bottom edge so nothing is written past the end of the
// destination buffer.
void DecodeDxtLevel(FastDxtKind kind, const uint8_t* src, uint8_t* dst, uint32_t width, uint32_t height,
    size_t blockBytes)
{
    const uint32_t blocksX = (width + 3) / 4;
    const uint32_t blocksY = (height + 3) / 4;
    const size_t dstPitch = size_t(width) * 4;
    uint8_t scratch[4 * 4 * 4];
    for (uint32_t by = 0; by < blocksY; ++by)
    {
        for (uint32_t bx = 0; bx < blocksX; ++bx)
        {
            const uint8_t* srcBlock = src + (size_t(by) * blocksX + bx) * blockBytes;
            uint8_t* dstBlock = dst + size_t(by) * 4 * dstPitch + size_t(bx) * 4 * 4;
            const uint32_t copyWidth = (bx + 1) * 4 <= width ? 4 : width - bx * 4;
            const uint32_t copyHeight = (by + 1) * 4 <= height ? 4 : height - by * 4;
            if (copyWidth == 4 && copyHeight == 4)
            {
                DecodeDxtBlock(kind, srcBlock, dstBlock, int(dstPitch));
            }
            else
            {
                DecodeDxtBlock(kind, srcBlock, scratch, 16);
                for (uint32_t row = 0; row < copyHeight; ++row)
                    memcpy(dstBlock + size_t(row) * dstPitch, scratch + size_t(row) * 4 * 4, size_t(copyWidth) * 4);
            }
        }
    }
}

bool DecodeWithBcdec(const gli::texture& source, FastDxtKind kind, DecodedTexture& out)
{
    const size_t blockBytes = kind == FastDxtKind::BC1 ? 8 : 16;
    out.levels.clear();
    out.levels.reserve(source.levels());
    for (gli::texture::size_type level = 0; level < source.levels(); ++level)
    {
        DecodedLevel decoded;
        decoded.width = uint32_t(source.extent(level).x);
        decoded.height = uint32_t(source.extent(level).y);
        if (decoded.width == 0 || decoded.height == 0)
            return false;

        decoded.pixels.resize(size_t(decoded.width) * decoded.height * 4);
        DecodeDxtLevel(kind, static_cast<const uint8_t*>(source.data(0, 0, level)), decoded.pixels.data(),
            decoded.width, decoded.height, blockBytes);
        out.levels.emplace_back(std::move(decoded));
    }
    return !out.levels.empty();
}

bool DecodeWithGli(const gli::texture& source, DecodedTexture& out)
{
    // gli decodes every compressed format the engine can load (DXT, ATI1N/2N,
    // BPTC) and also converts plain RGBA/BGRA/RGB/L8 sources. Unsupported
    // combinations come back empty, which makes the caller skip the texture.
    gli::texture converted = gli::convert(gli::texture2d(source), gli::FORMAT_RGBA8_UNORM_PACK8);
    if (converted.empty())
        return false;

    out.levels.clear();
    out.levels.reserve(converted.levels());
    for (gli::texture::size_type level = 0; level < converted.levels(); ++level)
    {
        DecodedLevel decoded;
        decoded.width = uint32_t(converted.extent(level).x);
        decoded.height = uint32_t(converted.extent(level).y);
        const uint8_t* data = static_cast<const uint8_t*>(converted.data(0, 0, level));
        decoded.pixels.assign(data, data + size_t(decoded.width) * decoded.height * 4);
        out.levels.emplace_back(std::move(decoded));
    }
    return !out.levels.empty();
}

// Box filter, used only when the source has no mip levels of its own: a
// texture without mips aliases badly when it is minified in the distance.
void DownsampleLevel(const DecodedLevel& source, DecodedLevel& out)
{
    out.width = std::max(1u, source.width / 2);
    out.height = std::max(1u, source.height / 2);
    out.pixels.resize(size_t(out.width) * out.height * 4);
    for (uint32_t y = 0; y < out.height; ++y)
    {
        const uint32_t y0 = std::min(y * 2, source.height - 1);
        const uint32_t y1 = std::min(y * 2 + 1, source.height - 1);
        for (uint32_t x = 0; x < out.width; ++x)
        {
            const uint32_t x0 = std::min(x * 2, source.width - 1);
            const uint32_t x1 = std::min(x * 2 + 1, source.width - 1);
            const uint8_t* p00 = source.pixels.data() + (size_t(y0) * source.width + x0) * 4;
            const uint8_t* p10 = source.pixels.data() + (size_t(y0) * source.width + x1) * 4;
            const uint8_t* p01 = source.pixels.data() + (size_t(y1) * source.width + x0) * 4;
            const uint8_t* p11 = source.pixels.data() + (size_t(y1) * source.width + x1) * 4;
            uint8_t* dst = out.pixels.data() + (size_t(y) * out.width + x) * 4;
            for (int channel = 0; channel < 4; ++channel)
                dst[channel] = uint8_t((p00[channel] + p10[channel] + p01[channel] + p11[channel] + 2) / 4);
        }
    }
}

void CompleteMipChain(DecodedTexture& texture)
{
    if (texture.levels.size() != 1)
        return; // the source already ships a chain

    for (;;)
    {
        const DecodedLevel& previous = texture.levels.back();
        if (previous.width <= 1 && previous.height <= 1)
            return;

        DecodedLevel next;
        DownsampleLevel(previous, next);
        texture.levels.emplace_back(std::move(next));
    }
}

void AppendU32(std::vector<uint8_t>& out, uint32_t value)
{
    out.push_back(uint8_t(value & 0xFF));
    out.push_back(uint8_t((value >> 8) & 0xFF));
    out.push_back(uint8_t((value >> 16) & 0xFF));
    out.push_back(uint8_t((value >> 24) & 0xFF));
}

bool EncodeAstcLevel(astcenc_context* context, const std::vector<uint8_t>& rgba, uint32_t width, uint32_t height,
    std::vector<uint8_t>& out)
{
    astcenc_image image{};
    image.dim_x = width;
    image.dim_y = height;
    image.dim_z = 1;
    image.data_type = ASTCENC_TYPE_U8;
    void* slices[1] = { const_cast<uint8_t*>(rgba.data()) };
    image.data = slices;

    const astcenc_swizzle swizzle{ ASTCENC_SWZ_R, ASTCENC_SWZ_G, ASTCENC_SWZ_B, ASTCENC_SWZ_A };

    const size_t blocksX = (width + kAstcBlockX - 1) / kAstcBlockX;
    const size_t blocksY = (height + kAstcBlockY - 1) / kAstcBlockY;
    out.resize(blocksX * blocksY * 16);

    const astcenc_error error =
        astcenc_compress_image(context, &image, &swizzle, out.data(), out.size(), /*thread_index*/ 0);
    if (error != ASTCENC_SUCCESS)
        return false;

    astcenc_compress_reset(context);
    return true;
}

// Packs the encoded levels into a KTX1 container with the layout gli expects:
// the 64 byte header, then per level a 32 bit size followed by the payload,
// each padded to a four byte boundary.
void BuildKtx1(const DecodedTexture& texture, const std::vector<std::vector<uint8_t>>& payloads,
    std::vector<uint8_t>& out)
{
    size_t total = 64;
    for (const auto& payload : payloads)
        total += 4 + payload.size() + 3;
    out.clear();
    out.reserve(total);

    out.insert(out.end(), std::begin(kKtx1Identifier), std::end(kKtx1Identifier));
    AppendU32(out, kKtx1Endianness);           // endianness
    AppendU32(out, 0);                         // glType (0 for compressed data)
    AppendU32(out, 1);                         // glTypeSize
    AppendU32(out, 0);                         // glFormat (0 for compressed data)
    AppendU32(out, kGlInternalFormatAstc4x4);  // glInternalFormat
    AppendU32(out, kGlBaseInternalFormatRgba); // glBaseInternalFormat
    AppendU32(out, texture.levels.front().width);
    AppendU32(out, texture.levels.front().height);
    AppendU32(out, 0);                         // pixelDepth
    AppendU32(out, 0);                         // numberOfArrayElements
    AppendU32(out, 1);                         // numberOfFaces
    AppendU32(out, uint32_t(payloads.size())); // numberOfMipmapLevels
    AppendU32(out, 0);                         // bytesOfKeyValueData

    for (const auto& payload : payloads)
    {
        AppendU32(out, uint32_t(payload.size()));
        out.insert(out.end(), payload.begin(), payload.end());
        while (out.size() % 4 != 0)
            out.push_back(0);
    }
}
} // namespace

struct TextureConverter::Impl
{
    astcenc_context* context = nullptr;
    // Format table of the DDS container; see DdsFormatIsKnown().
    gli::dx ddsFormats;

    Impl()
    {
        astcenc_config config{};
        astcenc_error error = astcenc_config_init(
            ASTCENC_PRF_LDR, kAstcBlockX, kAstcBlockY, 1, kAstcQuality, /*flags*/ 0, &config);
        if (error != ASTCENC_SUCCESS)
            return;

        // One encoder thread per context: texprep runs several converters in
        // parallel, one per worker thread, instead of sharing one context.
        error = astcenc_context_alloc(&config, 1, &context);
        if (error != ASTCENC_SUCCESS)
            context = nullptr;
    }

    ~Impl()
    {
        if (context)
            astcenc_context_free(context);
    }
};

TextureConverter::TextureConverter() : m_impl(new Impl()) {}

TextureConverter::~TextureConverter() { delete m_impl; }

bool TextureConverter::IsReady() const { return m_impl->context != nullptr; }

TextureConverter::Outcome TextureConverter::Convert(const void* data, size_t size, std::vector<uint8_t>& outKtx)
{
    if (!m_impl->context)
        return Outcome::Failed;

    // Reject files whose DDS pixel format gli cannot resolve before they reach
    // the loader (see DdsFormatIsKnown). They keep their .dds and are decoded
    // by the renderer, which is exactly what a GPU without ASTC would do.
    if (!DdsFormatIsKnown(m_impl->ddsFormats, static_cast<const uint8_t*>(data), size))
        return Outcome::Skipped;

    gli::texture texture = gli::load(static_cast<const char*>(data), size);
    if (texture.empty())
        return Outcome::Skipped;

    // Cubemaps, arrays and volumes keep their .dds: the renderer looks
    // containers up by extension and still finds the original in that case.
    if (texture.target() != gli::TARGET_2D)
        return Outcome::Skipped;

    // FORMAT_UNDEFINED (unknown fourcc in the DDS) cannot be passed to any of
    // the gli helpers below: they index the format tables directly.
    const gli::format format = texture.format();
    if (!gli::is_valid(format))
        return Outcome::Skipped;

    const FastDxtKind dxtKind = FastDxtKindOf(format);
    if (dxtKind == FastDxtKind::None && gli::is_compressed(format) && !gli::has_decoder(format))
        return Outcome::Skipped;

    DecodedTexture decoded;
    const bool decodedOk = dxtKind != FastDxtKind::None ? DecodeWithBcdec(texture, dxtKind, decoded)
                                                        : DecodeWithGli(texture, decoded);
    if (!decodedOk || decoded.levels.empty() || decoded.levels.front().width == 0 || decoded.levels.front().height == 0)
        return Outcome::Skipped;

    // Bake in the channel order of the source (see ApplySwizzles) before the
    // mip chain is completed and the levels are encoded.
    ApplySwizzles(texture.swizzles(), decoded);

    CompleteMipChain(decoded);

    std::vector<std::vector<uint8_t>> payloads;
    payloads.resize(decoded.levels.size());
    for (size_t level = 0; level < decoded.levels.size(); ++level)
    {
        const DecodedLevel& source = decoded.levels[level];
        if (!EncodeAstcLevel(m_impl->context, source.pixels, source.width, source.height, payloads[level]))
            return Outcome::Failed;
    }

    BuildKtx1(decoded, payloads, outKtx);
    return Outcome::Converted;
}
} // namespace texprep
