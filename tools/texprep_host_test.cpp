// Host side check of the on-device converter (src/utils/texprep/texture_convert.cpp).
// Builds a few DDS files in memory, converts them and verifies what comes out:
//   * the KTX1 header gli's loader reads back
//   * the ASTC 4x4 format and the payload size of every mip level
//   * that unsupported pixel formats are rejected instead of crashing the loader
// Not part of the game build; see tools/texprep_host_test.sh.

#include "texture_convert.h"

#include <gli/gli.hpp>

#include <astcenc.h>

#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>

namespace
{
int g_failures = 0;

void Check(bool condition, const char* what)
{
    if (!condition)
    {
        ++g_failures;
        std::printf("  FAIL: %s\n", what);
    }
}

void WriteU32(std::vector<uint8_t>& out, uint32_t value)
{
    out.push_back(uint8_t(value & 0xFF));
    out.push_back(uint8_t((value >> 8) & 0xFF));
    out.push_back(uint8_t((value >> 16) & 0xFF));
    out.push_back(uint8_t((value >> 24) & 0xFF));
}

void WriteFourCC(std::vector<uint8_t>& out, const char* fourCC)
{
    for (int i = 0; i < 4; ++i)
        out.push_back(uint8_t(fourCC[i]));
}

// Minimal DDS writer: one mip level, little endian, like the files in the game.
std::vector<uint8_t> MakeDds(uint32_t width, uint32_t height, uint32_t pixelFlags, const char* fourCC,
    uint32_t bitsPerPixel, uint32_t rMask, uint32_t gMask, uint32_t bMask, uint32_t aMask,
    const std::vector<uint8_t>& payload)
{
    std::vector<uint8_t> dds;
    WriteFourCC(dds, "DDS ");
    WriteU32(dds, 124);            // header size
    WriteU32(dds, 0x0002100F);     // flags: caps|height|width|pitch|pixelformat|mipmapcount
    WriteU32(dds, height);
    WriteU32(dds, width);
    WriteU32(dds, uint32_t(payload.size()));
    WriteU32(dds, 0);              // depth
    WriteU32(dds, 1);              // mip map count
    for (int i = 0; i < 11; ++i)
        WriteU32(dds, 0);          // reserved1
    WriteU32(dds, 32);             // pixel format size
    WriteU32(dds, pixelFlags);
    WriteFourCC(dds, fourCC);
    WriteU32(dds, bitsPerPixel);
    WriteU32(dds, rMask);
    WriteU32(dds, gMask);
    WriteU32(dds, bMask);
    WriteU32(dds, aMask);
    WriteU32(dds, 0x00001000);     // DDSCAPS_TEXTURE
    WriteU32(dds, 0);
    WriteU32(dds, 0);
    WriteU32(dds, 0);
    WriteU32(dds, 0);
    dds.insert(dds.end(), payload.begin(), payload.end());
    return dds;
}

std::vector<uint8_t> MakeDxt1Blocks(uint32_t blocksX, uint32_t blocksY)
{
    std::vector<uint8_t> payload;
    for (uint32_t i = 0; i < blocksX * blocksY; ++i)
    {
        // color0 = red (565), color1 = green, all indices 0
        payload.push_back(0x00); payload.push_back(0xF8);
        payload.push_back(0xE0); payload.push_back(0x07);
        for (int b = 0; b < 4; ++b)
            payload.push_back(0x00);
    }
    return payload;
}

std::vector<uint8_t> MakeDxt5Blocks(uint32_t blocksX, uint32_t blocksY)
{
    std::vector<uint8_t> payload;
    for (uint32_t i = 0; i < blocksX * blocksY; ++i)
    {
        payload.push_back(0xFF); payload.push_back(0xFF); // alpha: a0 = a1 = 255
        for (int b = 0; b < 6; ++b)
            payload.push_back(0x00);
        payload.push_back(0x00); payload.push_back(0xF8); // color: red (565)
        payload.push_back(0xE0); payload.push_back(0x07); // color1: green
        for (int b = 0; b < 4; ++b)
            payload.push_back(0x00);
    }
    return payload;
}

std::vector<uint8_t> MakeGreyPixels(uint32_t width, uint32_t height)
{
    std::vector<uint8_t> pixels;
    for (uint32_t i = 0; i < width * height; ++i)
        pixels.push_back(uint8_t(0x40 + i * 4)); // 0x40 .. 0x7C
    return pixels;
}

std::vector<uint8_t> MakeAlphaPixels(uint32_t width, uint32_t height)
{
    std::vector<uint8_t> pixels;
    for (uint32_t i = 0; i < width * height; ++i)
        pixels.push_back(uint8_t(0x80 + i * 4)); // 0x80 .. 0xBC
    return pixels;
}

std::vector<uint8_t> MakeBgraPixels(uint32_t width, uint32_t height)
{
    std::vector<uint8_t> pixels;
    for (uint32_t y = 0; y < height; ++y)
    {
        for (uint32_t x = 0; x < width; ++x)
        {
            pixels.push_back(0x20);                            // blue
            pixels.push_back(uint8_t(0x40 + x * 8));           // green
            pixels.push_back(uint8_t(0x80 + y * 8));           // red
            pixels.push_back(0xFF);                            // alpha
        }
    }
    return pixels;
}

// Decodes the base level of the container back and returns the average color.
// Catches channel swaps (RGBA vs BGRA) that a structural check cannot see.
bool DecodeBaseLevelAverage(const std::vector<uint8_t>& ktx, uint32_t width, uint32_t height,
    float* outRgba)
{
    const uint32_t payloadSize = uint32_t(ktx[64]) | (uint32_t(ktx[65]) << 8)
        | (uint32_t(ktx[66]) << 16) | (uint32_t(ktx[67]) << 24);

    astcenc_config config{};
    if (astcenc_config_init(ASTCENC_PRF_LDR, 4, 4, 1, 60.0f, 0, &config) != ASTCENC_SUCCESS)
        return false;
    astcenc_context* context = nullptr;
    if (astcenc_context_alloc(&config, 1, &context) != ASTCENC_SUCCESS || !context)
        return false;

    std::vector<uint8_t> pixels(size_t(width) * height * 4, 0);
    astcenc_image image{};
    image.dim_x = width;
    image.dim_y = height;
    image.dim_z = 1;
    image.data_type = ASTCENC_TYPE_U8;
    void* slices[1] = { pixels.data() };
    image.data = slices;

    const astcenc_swizzle swizzle{ ASTCENC_SWZ_R, ASTCENC_SWZ_G, ASTCENC_SWZ_B, ASTCENC_SWZ_A };
    const astcenc_error error = astcenc_decompress_image(
        context, ktx.data() + 68, payloadSize, &image, &swizzle, 0);
    astcenc_context_free(context);
    if (error != ASTCENC_SUCCESS)
        return false;

    double sums[4] = { 0.0, 0.0, 0.0, 0.0 };
    for (size_t i = 0; i < pixels.size(); i += 4)
    {
        for (int channel = 0; channel < 4; ++channel)
            sums[channel] += pixels[i + channel];
    }
    const double count = double(width) * height;
    for (int channel = 0; channel < 4; ++channel)
        outRgba[channel] = float(sums[channel] / count);
    return true;
}

void CheckAverageColor(const std::vector<uint8_t>& ktx, uint32_t width, uint32_t height,
    float expectedR, float expectedG, float expectedB, float expectedA, float tolerance)
{
    float average[4] = { 0, 0, 0, 0 };
    Check(DecodeBaseLevelAverage(ktx, width, height, average), "the encoded level decodes");
    std::printf("  average color: r=%.1f g=%.1f b=%.1f a=%.1f (expected %.1f %.1f %.1f %.1f)\n",
        average[0], average[1], average[2], average[3], expectedR, expectedG, expectedB, expectedA);
    const float expected[4] = { expectedR, expectedG, expectedB, expectedA };
    for (int channel = 0; channel < 4; ++channel)
    {
        const float delta = average[channel] - expected[channel];
        Check(delta > -tolerance && delta < tolerance, "channel is inside the tolerance");
    }
}

// Reads back what the engine's loader will see.
void CheckKtx1(const std::vector<uint8_t>& ktx, uint32_t width, uint32_t height, uint32_t expectedLevels)
{
    Check(ktx.size() > 64, "container has a header");
    if (ktx.size() <= 64)
        return;

    Check(std::memcmp(ktx.data(), "\xABKTX 11\xBB\r\n\x1A\n", 12) == 0, "KTX1 identifier");
    Check(ktx[12] == 1 && ktx[13] == 2 && ktx[14] == 3 && ktx[15] == 4, "little endian marker");
    Check(ktx[16] == 0 && ktx[17] == 0 && ktx[18] == 0 && ktx[19] == 0, "glType is 0 (compressed)");
    Check(ktx[24] == 0 && ktx[25] == 0 && ktx[26] == 0 && ktx[27] == 0, "glFormat is 0 (compressed)");
    const uint32_t internalFormat = uint32_t(ktx[28]) | (uint32_t(ktx[29]) << 8) | (uint32_t(ktx[30]) << 16) | (uint32_t(ktx[31]) << 24);
    Check(internalFormat == 0x93B0, "glInternalFormat is GL_COMPRESSED_RGBA_ASTC_4x4_KHR");
    const uint32_t baseFormat = uint32_t(ktx[32]) | (uint32_t(ktx[33]) << 8) | (uint32_t(ktx[34]) << 16) | (uint32_t(ktx[35]) << 24);
    Check(baseFormat == 0x1908, "glBaseInternalFormat is GL_RGBA");
    const uint32_t storedWidth = uint32_t(ktx[36]) | (uint32_t(ktx[37]) << 8) | (uint32_t(ktx[38]) << 16) | (uint32_t(ktx[39]) << 24);
    const uint32_t storedHeight = uint32_t(ktx[40]) | (uint32_t(ktx[41]) << 8) | (uint32_t(ktx[42]) << 16) | (uint32_t(ktx[43]) << 24);
    Check(storedWidth == width && storedHeight == height, "base level size");
    const uint32_t levels = uint32_t(ktx[56]) | (uint32_t(ktx[57]) << 8) | (uint32_t(ktx[58]) << 16) | (uint32_t(ktx[59]) << 24);
    Check(levels == expectedLevels, "mip map count");

    // Every level starts with its size and holds 16 bytes per 4x4 block.
    size_t offset = 64;
    uint32_t levelWidth = width;
    uint32_t levelHeight = height;
    for (uint32_t level = 0; level < expectedLevels; ++level)
    {
        Check(offset + 4 <= ktx.size(), "level header fits");
        if (offset + 4 > ktx.size())
            return;
        const uint32_t size = uint32_t(ktx[offset]) | (uint32_t(ktx[offset + 1]) << 8)
            | (uint32_t(ktx[offset + 2]) << 16) | (uint32_t(ktx[offset + 3]) << 24);
        const uint32_t blocks = ((levelWidth + 3) / 4) * ((levelHeight + 3) / 4);
        Check(size == blocks * 16, "level payload is 16 bytes per 4x4 block");
        offset += 4 + size;
        offset = (offset + 3) & ~size_t(3); // rows are padded to four bytes
        Check(offset <= ktx.size(), "level payload fits");
        levelWidth = levelWidth > 1 ? levelWidth / 2 : 1;
        levelHeight = levelHeight > 1 ? levelHeight / 2 : 1;
    }
    Check(offset == ktx.size(), "container ends after the last level");

    // The engine reads the container through gli, so check it the same way.
    gli::texture texture = gli::load(reinterpret_cast<const char*>(ktx.data()), ktx.size());
    Check(!texture.empty(), "gli loads the container");
    if (texture.empty())
        return;
    Check(texture.target() == gli::TARGET_2D, "gli target is 2D");
    Check(texture.format() == gli::FORMAT_RGBA_ASTC_4X4_UNORM_BLOCK16, "gli format is ASTC 4x4");
    Check(gli::is_compressed(texture.format()), "gli reports a compressed format");
    Check(texture.levels() == expectedLevels, "gli sees every level");
    Check(texture.extent(0).x == width && texture.extent(0).y == height, "gli base level extent");
}

void RunCase(const char* name, const std::vector<uint8_t>& dds, bool expectConverted, uint32_t expectedLevels,
    float expectedR, float expectedG, float expectedB, float expectedA, float tolerance)
{
    texprep::TextureConverter converter;
    if (!converter.IsReady())
    {
        std::printf("ASTC encoder is not available\n");
        ++g_failures;
        return;
    }

    std::vector<uint8_t> ktx;
    const texprep::TextureConverter::Outcome outcome = converter.Convert(dds.data(), dds.size(), ktx);

    std::printf("%s: %s (%zu bytes in, %zu bytes out)\n", name,
        outcome == texprep::TextureConverter::Outcome::Converted ? "converted"
        : outcome == texprep::TextureConverter::Outcome::Skipped ? "skipped (kept as .dds)" : "FAILED",
        dds.size(), ktx.size());

    if (!expectConverted)
    {
        Check(outcome == texprep::TextureConverter::Outcome::Skipped, "expected to be skipped");
        return;
    }

    Check(outcome == texprep::TextureConverter::Outcome::Converted, "expected to be converted");
    if (outcome != texprep::TextureConverter::Outcome::Converted)
        return;

    const uint32_t width = uint32_t(dds[16]) | (uint32_t(dds[17]) << 8) | (uint32_t(dds[18]) << 16) | (uint32_t(dds[19]) << 24);
    const uint32_t height = uint32_t(dds[12]) | (uint32_t(dds[13]) << 8) | (uint32_t(dds[14]) << 16) | (uint32_t(dds[15]) << 24);
    CheckKtx1(ktx, width, height, expectedLevels);
    CheckAverageColor(ktx, width, height, expectedR, expectedG, expectedB, expectedA, tolerance);
}
} // namespace

int main()
{
    // 64x64 BC1 (DXT1) without mips: the chain is generated down to 1x1.
    RunCase("dxt1_64x64_1mip", MakeDds(64, 64, 0x4, "DXT1", 0, 0, 0, 0, 0, MakeDxt1Blocks(16, 16)),
        true, 7, 255.0f, 0.0f, 0.0f, 255.0f, 8.0f);

    // 8x4 keeps the partial block path busy (two blocks wide, one block high).
    RunCase("dxt5_8x4_1mip", MakeDds(8, 4, 0x4, "DXT5", 0, 0, 0, 0, 0, MakeDxt5Blocks(2, 1)),
        true, 4, 255.0f, 0.0f, 0.0f, 255.0f, 8.0f);

    // Uncompressed A8R8G8B8 (32 bit, BGRA masks) like the UI textures use.
    RunCase("bgra8_4x4", MakeDds(4, 4, 0x41, "\0\0\0\0", 32, 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000,
        MakeBgraPixels(4, 4)), true, 3, 140.0f, 76.0f, 32.0f, 255.0f, 6.0f);

    // Luminance (8 bit, DDPF_LUMINANCE) must end up grey, not red: the format
    // stores one channel, the renderer would replicate it with swizzles.
    RunCase("l8_4x4", MakeDds(4, 4, 0x20000, "\0\0\0\0", 8, 0x000000FF, 0, 0, 0, MakeGreyPixels(4, 4)),
        true, 3, 94.0f, 94.0f, 94.0f, 255.0f, 8.0f);

    // Alpha only (8 bit, DDPF_ALPHA) has to stay black with an alpha ramp.
    RunCase("a8_4x4", MakeDds(4, 4, 0x2, "\0\0\0\0", 8, 0, 0, 0, 0x000000FF, MakeAlphaPixels(4, 4)),
        true, 3, 0.0f, 0.0f, 0.0f, 158.0f, 10.0f);

    // Unknown fourCC: the loader would build a texture from an out of bounds
    // format table entry (releases compile its assert out), so it must be
    // rejected before it reaches gli.
    RunCase("unknown_fourcc", MakeDds(4, 4, 0x4, "ZZZZ", 0, 0, 0, 0, 0, MakeDxt1Blocks(1, 1)),
        false, 0, 0, 0, 0, 0, 0);

    // Truncated header: same reasoning.
    std::vector<uint8_t> truncated(64, 0);
    std::memcpy(truncated.data(), "DDS ", 4);
    RunCase("truncated_header", truncated, false, 0, 0, 0, 0, 0, 0);

    // Not a DDS at all: gli rejects it on its own, no conversion.
    std::vector<uint8_t> notADds(256, 0xAB);
    RunCase("not_a_dds", notADds, false, 0, 0, 0, 0, 0, 0);

    std::printf("%s\n", g_failures == 0 ? "ALL CHECKS PASSED" : "CHECKS FAILED");
    return g_failures == 0 ? 0 : 1;
}
