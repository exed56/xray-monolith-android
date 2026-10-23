#include "stdafx.h"

#include "xr_sha.h"

#include <string.h>

// XR_MONOLITH_PORT: в монолите здесь используется OpenSSL (SHA_Init/SHA_Update/
// SHA_Final), но OpenSSL на Android недоступен. Класс с историческим именем
// xr_sha256 внутри считает SHA-1 (digest_length = 20 байт) — именно так он
// работает и в монолите, поэтому хеши совпадают с оригиналом.
//
// Реализация SHA-1 (RFC 3174) — своя, без внешних зависимостей.

// Контекст SHA-1 (объявлен в заголовке как непрозрачный SHAstate_st).
struct SHAstate_st
{
    u32 state[5];
    u64 count;  // всего байт
    u8 buffer[64];
};

namespace
{
    inline u32 rol(u32 v, u32 b) { return (v << b) | (v >> (32 - b)); }

    void sha1_transform(u32 state[5], u8 const block[64])
    {
        u32 w[80];
        for (int i = 0; i < 16; i++)
        {
            w[i] = (u32(block[i * 4 + 0]) << 24) | (u32(block[i * 4 + 1]) << 16) |
                   (u32(block[i * 4 + 2]) << 8) | (u32(block[i * 4 + 3]));
        }
        for (int i = 16; i < 80; i++)
            w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);

        u32 a = state[0], b = state[1], c = state[2], d = state[3], e = state[4];
        for (int i = 0; i < 80; i++)
        {
            u32 f, k;
            if (i < 20)
            {
                f = (b & c) | ((~b) & d);
                k = 0x5A827999u;
            }
            else if (i < 40)
            {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1u;
            }
            else if (i < 60)
            {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDCu;
            }
            else
            {
                f = b ^ c ^ d;
                k = 0xCA62C1D6u;
            }
            u32 tmp = rol(a, 5) + f + e + k + w[i];
            e = d;
            d = c;
            c = rol(b, 30);
            b = a;
            a = tmp;
        }
        state[0] += a;
        state[1] += b;
        state[2] += c;
        state[3] += d;
        state[4] += e;
    }

    void sha1_init(SHAstate_st* ctx)
    {
        ctx->state[0] = 0x67452301u;
        ctx->state[1] = 0xEFCDAB89u;
        ctx->state[2] = 0x98BADCFEu;
        ctx->state[3] = 0x10325476u;
        ctx->state[4] = 0xC3D2E1F0u;
        ctx->count = 0;
        memset(ctx->buffer, 0, sizeof(ctx->buffer));
    }

    void sha1_update(SHAstate_st* ctx, u8 const* data, u32 size)
    {
        u32 idx = u32(ctx->count % 64);
        ctx->count += size;
        while (size > 0)
        {
            u32 const part = (64 - idx < size) ? (64 - idx) : size;
            memcpy(ctx->buffer + idx, data, part);
            idx += part;
            data += part;
            size -= part;
            if (idx == 64)
            {
                sha1_transform(ctx->state, ctx->buffer);
                idx = 0;
            }
        }
    }

    void sha1_final(SHAstate_st* ctx, u8 digest[20])
    {
        u8 finalcount[8];
        for (int i = 0; i < 8; i++)
            finalcount[i] = u8((ctx->count >> ((7 - i) * 8)) & 0xFF);

        u8 c = 0x80;
        sha1_update(ctx, &c, 1);
        u8 zero = 0x00;
        while ((ctx->count % 64) != 56)
            sha1_update(ctx, &zero, 1);
        sha1_update(ctx, finalcount, 8);

        for (int i = 0; i < 20; i++)
            digest[i] = u8((ctx->state[i >> 2] >> ((3 - (i & 3)) * 8)) & 0xFF);
    }
} // namespace

namespace crypto
{
    // XR_MONOLITH_PORT: инициализация библиотеки. В монолите здесь
    // поднимался OpenSSL (инициализация его контекстов) — на Android
    // OpenSSL нет, а собственная реализация SHA-1 не требует настройки.
    void xr_crypto_init() {}

    xr_sha256::xr_sha256() : m_data_src(nullptr), m_data_size(0), m_sha_ctx(nullptr)
    {
        m_sha_ctx = xr_new<SHAstate_st>();
        memset(m_result, 0, sizeof(m_result));
    }

    xr_sha256::~xr_sha256()
    {
        if (m_sha_ctx)
            xr_delete(m_sha_ctx);
        m_sha_ctx = nullptr;
    }

    void xr_sha256::start_calculate(u8 const* data, u32 data_size)
    {
        sha1_init(m_sha_ctx);
        memset(m_result, 0, sizeof(m_result));
        m_data_src = data;
        m_data_size = data_size;
    }

    bool xr_sha256::continue_calculate()
    {
        u32 const to_calc = m_data_size >= calc_chunk_size ? calc_chunk_size : m_data_size;

        sha1_update(m_sha_ctx, m_data_src, to_calc);

        m_data_src += to_calc;
        m_data_size -= to_calc;

        if (!m_data_size)
        {
            sha1_final(m_sha_ctx, m_result);
            return true;
        }
        return false;
    }
} // namespace crypto
