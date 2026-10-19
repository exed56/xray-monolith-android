// XR_MONOLITH_PORT: слой совместимости монолитовского xrDebug.
//
// xrDebug.cpp в этой ветке заменён на openxray-версию (она даёт нормальное
// поведение на Android: лог вместо модального окна, SDL-диалоги, разбор
// backtrace через <unwind.h>). Но весь код движка — а это тысячи вызовов —
// использует монолитовский интерфейс:
//
//   Debug.fail(...) / Debug.error(...) / Debug.fatal(DEBUG_INFO, ...)
//   Debug.error2string(hr) / Debug.do_exit(...)
//
// Макросы VERIFY/R_ASSERT/R_CHK в xrDebug_macros.h разворачиваются именно в
// него. Поэтому здесь монолитовские методы реализованы поверх openxray-API
// (Fail/Fatal/DoExit/ErrorToString), а не наоборот: так сохраняются и
// проверки VERIFY, и Android-поведение диалогов.

#include "stdafx.h"
#pragma hdrstop

#include "xrDebug.h"
#include "log.h"
#include "xrSyncronize.h"

// Глобальный объект, который монолитовский код использует как `Debug`.
XRCORE_API xrDebug Debug;

namespace
{
    // Собирает монолитовскую строку "причина / выражение / аргументы" в том же
    // виде, в котором она попадала в лог на Windows.
    struct MonolithErrorText
    {
        string2048 buffer;

        void reset(const char* reason)
        {
            buffer[0] = '\0';
            xr_strcat(buffer, sizeof(buffer), reason ? reason : "");
        }

        void append(const char* what)
        {
            if (!what || !what[0])
                return;
            xr_strcat(buffer, sizeof(buffer), "\n  ");
            xr_strcat(buffer, sizeof(buffer), what);
        }
    };
}

// ---------------------------------------------------------------------------
// Монолитовский интерфейс
// ---------------------------------------------------------------------------

LPCSTR xrDebug::error2string(long code)
{
    // XR_MONOLITH_PORT: оригинал звал DXGetErrorDescription + FormatMessage —
    // обе Win32. В openxray-версии есть свой ErrorToString, он уже умеет
    // разбирать HRESULT без Windows.
    return (LPCSTR)ErrorToString(code);
}

void xrDebug::error(long code, const char* e1, const char* file, int line, const char* function, bool& ignore_always)
{
    error(code, e1, nullptr, file, line, function, ignore_always);
}

void xrDebug::error(long code, const char* e1, const char* e2, const char* file, int line, const char* function,
                    bool& ignore_always)
{
    MonolithErrorText text;
    text.reset(error2string(code));
    text.append(e1);
    text.append(e2);

    Fail(ignore_always, file, line, function, text.buffer);
}

void xrDebug::fail(const char* e1, const char* file, int line, const char* function, bool& ignore_always)
{
    fail(e1, nullptr, nullptr, nullptr, file, line, function, ignore_always);
}

void xrDebug::fail(const char* e1, const char* e2, const char* file, int line, const char* function,
                   bool& ignore_always)
{
    fail(e1, e2, nullptr, nullptr, file, line, function, ignore_always);
}

void xrDebug::fail(const char* e1, const char* e2, const char* e3, const char* file, int line, const char* function,
                   bool& ignore_always)
{
    fail(e1, e2, e3, nullptr, file, line, function, ignore_always);
}

void xrDebug::fail(const char* e1, const char* e2, const char* e3, const char* e4, const char* file, int line,
                   const char* function, bool& ignore_always)
{
    MonolithErrorText text;
    text.reset(e1 ? e1 : "assertion failed");
    text.append(e2);
    text.append(e3);
    text.append(e4);

    Fail(ignore_always, file, line, function, text.buffer);
}

void xrDebug::soft_fail(LPCSTR e1, LPCSTR file, int line, LPCSTR function)
{
    // «мягкий» вариант: только лог, без диалога и без остановки. Раньше это
    // делал xpbdMsg через ShowMessage, но на Android окна нет — лога достаточно.
    Msg("***STOP*** file '%s', line %d.\n %s", file, line, e1);
}

void xrDebug::soft_fail(LPCSTR e1, const std::string& e2, LPCSTR file, int line, LPCSTR function)
{
    soft_fail(e1, e2.c_str(), file, line, function);
}

void xrDebug::soft_fail(LPCSTR e1, LPCSTR e2, LPCSTR file, int line, LPCSTR function)
{
    MonolithErrorText text;
    text.reset(e1);
    text.append(e2);
    soft_fail(text.buffer, file, line, function);
}

void xrDebug::soft_fail(LPCSTR e1, LPCSTR e2, LPCSTR e3, LPCSTR file, int line, LPCSTR function)
{
    MonolithErrorText text;
    text.reset(e1);
    text.append(e2);
    text.append(e3);
    soft_fail(text.buffer, file, line, function);
}

void xrDebug::soft_fail(LPCSTR e1, LPCSTR e2, LPCSTR e3, LPCSTR e4, LPCSTR file, int line, LPCSTR function)
{
    MonolithErrorText text;
    text.reset(e1);
    text.append(e2);
    text.append(e3);
    text.append(e4);
    soft_fail(text.buffer, file, line, function);
}

void xrDebug::soft_fail(LPCSTR e1, LPCSTR e2, LPCSTR e3, LPCSTR e4, LPCSTR e5, LPCSTR file, int line,
                        LPCSTR function)
{
    MonolithErrorText text;
    text.reset(e1);
    text.append(e2);
    text.append(e3);
    text.append(e4);
    text.append(e5);
    soft_fail(text.buffer, file, line, function);
}

void xrDebug::fail(const char* e1, const std::string& e2, const char* file, int line, const char* function,
                   bool& ignore_always)
{
    fail(e1, e2.c_str(), nullptr, nullptr, file, line, function, ignore_always);
}

void __cdecl xrDebug::fatal(const char* file, int line, const char* function, const char* F, ...)
{
    string2048 buffer;

    va_list p;
    va_start(p, F);
    vsnprintf(buffer, sizeof(buffer), F, p);
    va_end(p);

    bool ignore_always = true;
    fail("fatal error", "<no expression>", buffer, nullptr, file, line, function, ignore_always);
}

void xrDebug::do_exit(const std::string& message)
{
    // XR_MONOLITH_PORT: оригинал показывал MessageBox и звал TerminateProcess.
    // В openxray-версии DoExit делает то же, но без WinAPI.
    DoExit(message);
}

void xrDebug::backend(const char* reason, const char* expression, const char* argument0, const char* argument1,
                      const char* file, int line, const char* function, bool& ignore_always)
{
    // Это «сердце» монолитовского xrDebug — от него шли все fail/error.
    // openxray-версия называет его Fail и делает ровно то же самое, поэтому
    // просто переадресуем.
    MonolithErrorText text;
    text.reset(reason);
    text.append(expression);
    text.append(argument0);
    text.append(argument1);

    Fail(ignore_always, file, line, function, text.buffer);
}

void xrDebug::_initialize(const bool& dedicated)
{
    handler = nullptr;
    m_on_dialog = nullptr;
}

void xrDebug::_destroy()
{
    handler = nullptr;
    m_on_dialog = nullptr;
}

void xrDebug::gather_info(const char* expression, const char* description, const char* argument0,
                          const char* argument1, const char* file, int line, const char* function,
                          LPSTR assertion_info, unsigned int assertion_info_size)
{
    GatherInfo(assertion_info, assertion_info_size, file, line, function, expression, description, argument0,
               argument1);
}

void LogStackTrace(LPCSTR header)
{
    xrDebug::LogStackTrace(header);
}