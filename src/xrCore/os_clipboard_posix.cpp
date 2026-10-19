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
} // namespace os_clipboard

#endif