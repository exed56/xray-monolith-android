// XR_MONOLITH_PORT: os_clipboard на POSIX.
//
// Оригинал целиком на WinAPI (OpenClipboard/EmptyClipboard/GlobalAlloc).
// Он нужен только чтобы положить stack trace в буфер обмена, когда игра
// падает под отладчиком — на Android/Nothing, куда его положить, просто нет.
// Поэтому здесь заглушка с честным логом: полезная информация не теряется.

#include "stdafx.h"
#pragma hdrstop

#include "os_clipboard.h"
#include "log.h"

#if !defined(XR_PLATFORM_WINDOWS)

namespace os_clipboard
{
    void copy_to_clipboard(const char* text)
    {
        Msg("* [x-ray]: clipboard is not available on this platform; stack trace follows:\n%s",
            text ? text : "(null)");
    }

    // XR_MONOLITH_PORT: на Android обращение к буферу обмена из фонового
    // потока роняет ART, поэтому вставка и чтение — безопасные заглушки.
    void paste_from_clipboard(LPSTR buf, u32 const& buf_size)
    {
        if (buf && buf_size)
            buf[0] = 0;
    }

    void update_clipboard(LPCSTR /*str*/)
    {
        // на Android буфер обмена недоступен из фонового потока
    }
} // namespace os_clipboard

#endif