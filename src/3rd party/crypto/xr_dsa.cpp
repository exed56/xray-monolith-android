#include "stdafx.h"

#include "xr_dsa.h"

// XR_MONOLITH_PORT: в монолите DSA реализован через OpenSSL (BIGNUM), а
// OpenSSL на Android недоступен. DSA используется только для подписи
// скриншотов и дампов конфигов (проверка на стороне сервера GameSpy) —
// в одиночной игре и в модовом режиме это не работает. Поэтому здесь
// заглушка: подпись пустая, проверка всегда ложная. Всё, что связано с
// сетевыми сервисами X-Ray, в порту отключено.

namespace crypto
{
    xr_dsa::xr_dsa(u8 const /*p*/[public_key_length], u8 const /*q*/[private_key_length],
                   u8 const /*g*/[public_key_length]) : m_dsa(nullptr)
    {
    }

    xr_dsa::~xr_dsa() {}

    shared_str const xr_dsa::sign(private_key_t const& /*priv_key*/, u8 const* /*data*/,
                                  u32 const /*data_size*/)
    {
        return shared_str();
    }

    bool xr_dsa::verify(public_key_t const& /*pub_key*/, u8 const* /*data*/,
                        u32 const /*data_size*/, shared_str const& /*dsign*/)
    {
        return false;
    }

#ifdef DEBUG
    void xr_dsa::generate_params() {}
#endif
} // namespace crypto
