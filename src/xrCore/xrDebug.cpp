#include "stdafx.h"
#pragma hdrstop

#include "xrDebug.h"
#include "Debug/StackTrace.h"
#include "os_clipboard.h"
#include "log.h"
#include "Threading/ScopeLock.hpp"

#include <SDL.h>

#include <csignal>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <unwind.h>

#if defined(XR_PLATFORM_WINDOWS)
#   include <dbghelp.h>
#   include <direct.h>
#   include <new.h> // for _set_new_mode
#   include <errorrep.h> // ReportFault

#   define USE_BUG_TRAP
#   ifdef USE_BUG_TRAP
#       include "BugTrap.h"
#   endif

#   include "Debug/dxerr.h"
#endif

#if defined(XR_PLATFORM_APPLE)
#   include <sys/proc.h>
#   include <sys/sysctl.h>
#   include <unistd.h>
#elif defined(XR_PLATFORM_LINUX) || defined(XR_PLATFORM_BSD)
#   if __has_include(<sys/ptrace.h>)
#       include <sys/ptrace.h>
#       define PTRACE_AVAILABLE

#       if defined(XR_PLATFORM_BSD)
#           define PTRACE_TRACEME PT_TRACE_ME
#           define PTRACE_DETACH PT_DETACH
#       endif
#   endif
#endif

constexpr SDL_MessageBoxButtonData buttons[] =
{
    /* .flags, .buttonid, .text */
    { 0, (int)AssertionResult::ignore, "Continue"  },
    { 0, (int)AssertionResult::tryAgain, "Try again" },

    { SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT |
      SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT,
         (int)AssertionResult::abort, "Cancel" }
};

AssertionResult xrDebug::ShowMessage(pcstr title, pcstr message, bool simpleMode)
{
#ifdef XR_PLATFORM_WINDOWS // because Windows default Message box is fancy
    HWND hwnd = nullptr;
    if (windowHandler)
        hwnd = static_cast<HWND>(windowHandler->GetApplicationWindowHandle());

    if (simpleMode)
    {
        MessageBox(hwnd, message, title, MB_OK | MB_ICONERROR | MB_SYSTEMMODAL);
        return AssertionResult::ok;
    }

    const int result = MessageBox(hwnd, message, title,
        MB_CANCELTRYCONTINUE | MB_ICONERROR | MB_SYSTEMMODAL);

    switch (result)
    {
    case IDCANCEL: return AssertionResult::abort;
    case IDTRYAGAIN: return AssertionResult::tryAgain;
    case IDCONTINUE: return AssertionResult::ignore;
    default: return AssertionResult::undefined;
    }
#else
#if defined(__ANDROID__)
    // Android has no message box and nobody to press a button on it: the
    // desktop path pops up a modal dialog where the player can pick
    // "Continue". Returning `abort` here meant that *every* R_ASSERT and every
    // Lua error in a game script raised SIGTRAP (DEBUG_BREAK) and killed the
    // process on the spot - the reason sessions ended with
    // "FATAL ERROR ... application is aborting" right after a harmless script
    // hiccup. Log the whole assertion first, then honour it: abort.
    //
    // Returning `ignore` here (the obvious "nobody can click Cancel, so
    // pretend they clicked Continue") is what made this port undebuggable.
    // Fail() uses the result to decide whether to keep running, so ignore
    // meant every failed R_ASSERT and every Lua error returned into the
    // middle of a half-updated object: the level finished loading, one frame
    // was drawn, and then the process vanished with no tombstone and no
    // message. Stopping at the assertion gives the actual site and the
    // actual text, which is the only version of this that can be fixed.
    Msg("* [%s] %s", title ? title : "X-Ray error", message ? message : "");
    return AssertionResult::abort;
#else
    if (simpleMode)
    {
        SDL_Window* parent = windowHandler ? windowHandler->GetApplicationWindow() : nullptr;
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, title, message, parent);
        return AssertionResult::ok;
    }

    SDL_MessageBoxData data =
    {
        SDL_MESSAGEBOX_ERROR,
        windowHandler ? windowHandler->GetApplicationWindow() : nullptr,
        title, message, SDL_arraysize(buttons), buttons, nullptr
    };

    int button = -1;
    SDL_ShowMessageBox(&data, &button);
    return (AssertionResult)button;
#endif
#endif
}

SDL_AssertState SDLAssertionHandler(const SDL_AssertData* data,
    void* /*userdata*/)
{
    if (data->always_ignore)
        return SDL_ASSERTION_ALWAYS_IGNORE;

    static constexpr pcstr desc = "SDL2 assertion triggered";
    bool alwaysIgnore = false;

    const auto result = xrDebug::Fail(alwaysIgnore,
        { data->filename, data->linenum, data->function },
        data->condition, desc);

    switch (result)
    {
    case AssertionResult::ignore:
        return SDL_ASSERTION_ALWAYS_IGNORE;

    case AssertionResult::tryAgain:
        return SDL_ASSERTION_RETRY;

    case AssertionResult::abort:
        return SDL_ASSERTION_ABORT;

    case AssertionResult::undefined:
    case AssertionResult::ok:
    default:
        return SDL_ASSERTION_IGNORE;
    }
}

IWindowHandler* xrDebug::windowHandler = nullptr;
IUserConfigHandler* xrDebug::userConfigHandler = nullptr;
xrDebug::UnhandledExceptionFilter xrDebug::PrevFilter = nullptr;
xrDebug::OutOfMemoryCallbackFunc xrDebug::OutOfMemoryCallback = nullptr;
string_path xrDebug::BugReportFile;
bool xrDebug::ErrorAfterDialog = false;
bool xrDebug::ShowErrorMessage = true;

#ifdef PROFILE_CRITICAL_SECTIONS
Lock xrDebug::failLock(MUTEX_PROFILE_ID(xrDebug::Backend));
#else
Lock xrDebug::failLock;
#endif

void xrDebug::SetBugReportFile(const char* fileName) { xr_strcpy(BugReportFile, fileName); }

void xrDebug::LogStackTrace(const char* header)
{
    xr_vector<xr_string> stackTrace = BuildStackTrace();
    Msg("%s", header);
    for (const auto& frame : stackTrace)
    {
        Msg("%s", frame.c_str());
    }
}


void xrDebug::GatherInfo(char* assertionInfo, size_t bufferSize, const ErrorLocation& loc, const char* expr,
                         const char* desc, const char* arg1, const char* arg2)
{
    char* buffer = assertionInfo;
    if (!expr)
        expr = "<no expression>";
    bool extendedDesc = desc && strchr(desc, '\n');
    pcstr prefix = "[error] ";
    const char* oneAboveBuffer = assertionInfo + bufferSize;
    buffer += xr_sprintf(buffer, oneAboveBuffer - buffer, "\nFATAL ERROR\n\n");
    buffer += xr_sprintf(buffer, oneAboveBuffer - buffer, "%sExpression    : %s\n", prefix, expr);
    buffer += xr_sprintf(buffer, oneAboveBuffer - buffer, "%sFunction      : %s\n", prefix, loc.Function);
    buffer += xr_sprintf(buffer, oneAboveBuffer - buffer, "%sFile          : %s\n", prefix, loc.File);
    buffer += xr_sprintf(buffer, oneAboveBuffer - buffer, "%sLine          : %d\n", prefix, loc.Line);
    if (extendedDesc)
    {
        buffer += xr_sprintf(buffer, oneAboveBuffer - buffer, "\n%s\n", desc);
        if (arg1)
        {
            buffer += xr_sprintf(buffer, oneAboveBuffer - buffer, "%s\n", arg1);
            if (arg2)
                buffer += xr_sprintf(buffer, oneAboveBuffer - buffer, "%s\n", arg2);
        }
    }
    else
    {
        buffer += xr_sprintf(buffer, oneAboveBuffer - buffer, "%sDescription   : %s\n", prefix, desc);
        if (arg1)
        {
            if (arg2)
            {
                buffer += xr_sprintf(buffer, oneAboveBuffer - buffer, "%sArgument 0    : %s\n", prefix, arg1);
                buffer += xr_sprintf(buffer, oneAboveBuffer - buffer, "%sArgument 1    : %s\n", prefix, arg2);
            }
            else
                buffer += xr_sprintf(buffer, oneAboveBuffer - buffer, "%sArguments     : %s\n", prefix, arg1);
        }
    }
    buffer += xr_sprintf(buffer, oneAboveBuffer - buffer, "\n");

    Log(assertionInfo);
    FlushLog();

    buffer = assertionInfo;
#if defined(XR_PLATFORM_WINDOWS)
    if (DebuggerIsPresent() || !strstr(GetCommandLine(), "-no_call_stack_assert"))
        return;
#endif

    Log("stack trace:\n");
    buffer += xr_sprintf(buffer, oneAboveBuffer - buffer, "stack trace:\n\n");

    xr_vector<xr_string> stackTrace = BuildStackTrace();
    for (size_t i = 2; i < stackTrace.size(); i++)
    {
        Log(stackTrace[i].c_str());
        buffer += xr_sprintf(buffer, oneAboveBuffer - buffer, "%s\n", stackTrace[i].c_str());
    }

    FlushLog();
    os_clipboard::copy_to_clipboard(assertionInfo);
}

void xrDebug::Fatal(const ErrorLocation& loc, const char* format, ...)
{
    string1024 desc;
    va_list args;
    va_start(args, format);
    vsnprintf(desc, sizeof(desc), format, args);
    va_end(args);
    bool ignoreAlways = true;
#if defined(__ANDROID__)
    // Fail() is deliberately non-fatal on Android (see ShowMessage): a dialog
    // nobody can answer used to turn every script error into a SIGTRAP kill.
    // Fatal() is the explicit "this cannot continue" path though, so honour it
    // here instead of returning into the middle of the failing call site.
    Log("[error] FATAL: %s", desc);
    Fail(ignoreAlways, loc, nullptr, "fatal error", desc);
    fflush(nullptr);
    std::_Exit(1);
#else
    Fail(ignoreAlways, loc, nullptr, "fatal error", desc);
#endif
}

AssertionResult xrDebug::Fail(bool& ignoreAlways, const ErrorLocation& loc, const char* expr, long hresult, const char* arg1,
                   const char* arg2)
{
    return Fail(ignoreAlways, loc, expr, xrDebug::ErrorToString(hresult), arg1, arg2);
}

AssertionResult xrDebug::Fail(bool& ignoreAlways, const ErrorLocation& loc, const char* expr, const char* desc, const char* arg1,
                   const char* arg2)
{
    ScopeLock lock(&failLock);

    if (windowHandler)
        windowHandler->OnErrorDialog(true); // Call it only after locking so that multiple threads won't call this function simultaneously.

    ErrorAfterDialog = true;
    string4096 assertionInfo;
    GatherInfo(assertionInfo, sizeof(assertionInfo), loc, expr, desc, arg1, arg2);

    if (ShowErrorMessage)
    {
        xr_strcat(assertionInfo,
            "\r\n"
            "Press CANCEL to abort execution\r\n"
            "Press TRY AGAIN to continue execution\r\n"
            "Press CONTINUE to continue execution and ignore all the errors of this type\r\n"
            "\r\n");
    }

    FlushLog();

    bool resetFullscreen = false;
    AssertionResult result = AssertionResult::abort;
    if (Core.PluginMode)
        /*result =*/ ShowMessage("X-Ray error", assertionInfo); // Do not assign 'result'
    else
    {
        if (ShowErrorMessage)
            result = ShowMessage("Fatal error", assertionInfo, false);

        switch (result)
        {
        case AssertionResult::tryAgain:
            ErrorAfterDialog = false;
            resetFullscreen = windowHandler != nullptr;
            break;

        case AssertionResult::ignore:
            ErrorAfterDialog = false;
            ignoreAlways = true;
            resetFullscreen = windowHandler != nullptr;
            break;

        case AssertionResult::undefined:
            xr_strcat(assertionInfo, SDL_GetError());
            [[fallthrough]];
        case AssertionResult::abort:
            [[fallthrough]];
        default:
#ifdef USE_BUG_TRAP
            BT_SetUserMessage(assertionInfo);
#endif
            // calling DEBUG_BREAK with no debugger will trigger BugTrap
            // we must hide the window
            if (windowHandler && !DebuggerIsPresent())
                windowHandler->OnFatalError();
            DEBUG_BREAK;
        } // switch (result)
    }

    if (resetFullscreen)
        windowHandler->OnErrorDialog(false); // Call it only before unlocking so that multiple threads won't call this function simultaneously.

    return result;
}

AssertionResult xrDebug::Fail(bool& ignoreAlways, const ErrorLocation& loc, const char* expr, const std::string& desc,
                   const char* arg1, const char* arg2)
{
    return Fail(ignoreAlways, loc, expr, desc.c_str(), arg1, arg2);
}

// XR_MONOLITH_PORT: мосты между макросом DEBUG_INFO (__FILE__, __LINE__,
// __FUNCTION__) и openxray-API, который ждёт ErrorLocation. Монолитовские
// макросы VERIFY/R_ASSERT вызывают Debug.fail(), но переписанный xrDebug.cpp
// и StackTrace/PreErrorHandler зовут статические методы напрямую.
void xrDebug::GatherInfo(char* assertionInfo, size_t bufferSize, const char* file, int line, const char* function,
                         const char* expr, const char* desc, const char* arg1, const char* arg2)
{
    GatherInfo(assertionInfo, bufferSize, ErrorLocation(file, line, function), expr, desc, arg1, arg2);
}

void xrDebug::Fatal(const char* file, int line, const char* function, const char* format, ...)
{
    int line_copy = line;
    pcstr file_copy = file;
    pcstr func_copy = function;
    Fatal(ErrorLocation(file_copy, line_copy, func_copy), format);
}

AssertionResult xrDebug::Fail(bool& ignoreAlways, const char* file, int line, const char* function, const char* expr,
                              long hresult, const char* arg1, const char* arg2)
{
    return Fail(ignoreAlways, ErrorLocation(file, line, function), expr, hresult, arg1, arg2);
}

AssertionResult xrDebug::Fail(bool& ignoreAlways, const char* file, int line, const char* function, const char* expr,
                              const char* desc, const char* arg1, const char* arg2)
{
    return Fail(ignoreAlways, ErrorLocation(file, line, function), expr, desc, arg1, arg2);
}

AssertionResult xrDebug::Fail(bool& ignoreAlways, const char* file, int line, const char* function, const char* expr,
                              const std::string& desc, const char* arg1, const char* arg2)
{
    return Fail(ignoreAlways, ErrorLocation(file, line, function), expr, desc, arg1, arg2);
}

[[noreturn]]
void xrDebug::DoExit(const std::string& message)
{
    ScopeLock lock(&failLock);

    if (windowHandler)
        windowHandler->OnErrorDialog(true);

    // There is no user-visible dialog on mobile, so this message would be lost
    // completely. Write it to the engine log / logcat before terminating,
    // otherwise a CHECK_OR_EXIT looks exactly like a silent process kill in bug
    // reports. DoExit stays [[noreturn]]: ShowMessage() now answers `ignore` on
    // Android, but falling off the end of this function still exits.
    // Log(msg, const char*) — это конкатенация, а не printf: строка "%s"
    // оставалась в логе, а текст ошибки приклеивался следом. Нужен Msg().
    Msg("[error] FATAL EXIT: %s", message.c_str());
    FlushLog();

    if (ShowErrorMessage)
    {
        const auto result = ShowMessage(Core.ApplicationName, message.c_str(), false);
        if (result != AssertionResult::abort && DebuggerIsPresent())
            DEBUG_BREAK;
    }
    else
        ShowMessage(Core.ApplicationName, message.c_str());

    if (windowHandler)
        windowHandler->OnFatalError();

#if defined(XR_PLATFORM_WINDOWS)
    TerminateProcess(GetCurrentProcess(), 1);
#elif defined(XR_PLATFORM_ANDROID)
    // XR_MONOLITH_PORT: не запускаем статические деструкторы движка на пути
    // фатальной ошибки. Они успевают уронить процесс ещё раз (например,
    // IRender_Light::~IRender_Light при уже обнулённом GEnv.Render), и вместо
    // исходного сообщения в tombstone попадает мусорный SIGSEGV.
    _exit(1);
#else
    exit(1);
#endif
    // if you're under debugger, you can jump here manually
    if (windowHandler)
        windowHandler->OnErrorDialog(false);
}

pcstr xrDebug::ErrorToString(long code)
{
    const char* result = nullptr;
#if defined(XR_PLATFORM_WINDOWS)
    static string1024 descStorage;
    DXGetErrorDescription(code, descStorage, sizeof(descStorage));
    if (!result)
    {
        FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM, 0, code, 0, descStorage, sizeof(descStorage) - 1, 0);
        result = descStorage;
    }
#endif
    return result;
}

int out_of_memory_handler(size_t size)
{
    xrDebug::OutOfMemoryCallbackFunc cb = xrDebug::GetOutOfMemoryCallback();
    if (cb)
        cb();
    else
    {
        Memory.mem_compact();
        const size_t processHeap = Memory.mem_usage();
        // XR_MONOLITH_PORT: в monolith stat_economy возвращает байты и отдаёт
        // количество через out-параметр (в openxray возвращалась пара).
        u32 ecoStringsCount = 0;
        const size_t ecoStringsBytes = g_pStringContainer->stat_economy(ecoStringsCount);
        const size_t ecoSmem = g_pSharedMemoryContainer->stat_economy();
        Msg("* [x-ray]: process heap[%zu K]", processHeap / 1024);
        Msg("* [x-ray]: shared strings: memory[%zu K], count[%zu]", ecoStringsBytes / 1024, ecoStringsCount);
        Msg("* [x-ray]: shared memory[%zu K]", ecoSmem);
    }
    xrDebug::Fatal(DEBUG_INFO, "Out of memory. Memory request: %zu K", size / 1024);
    return 1;
}

extern pcstr log_name();

void WINAPI xrDebug::PreErrorHandler(INT_PTR)
{
#if defined(USE_BUG_TRAP) && defined(XR_PLATFORM_WINDOWS)
    if (xr_FS && FS.m_Flags.test(CLocatorAPI::flReady))
    {
        string_path cfg_full_name;
        __try
        {
            // Code below copied from CCC_LoadCFG::Execute (xr_ioc_cmd.cpp)
            // XXX: Refactor Console to accept user config filename on initialization or even construction!
            // XXX: Maybe refactor CCC_LoadCFG, move code for loading user.ltx into a generic function
            const auto cfg_name = userConfigHandler ? userConfigHandler->GetUserConfigFileName() : "user.ltx";
            FS.update_path(cfg_full_name, "$app_data_root$", cfg_name);

            if (!FS.exist(cfg_full_name))
                FS.update_path(cfg_full_name, "$fs_root$", cfg_name);

            if (!FS.exist(cfg_full_name))
                xr_strcpy(cfg_full_name, cfg_name);
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            xr_strcpy(cfg_full_name, "user.ltx");
        }
        BT_AddLogFile(cfg_full_name);
    }

    if (*BugReportFile)
        BT_AddLogFile(BugReportFile);

    BT_SaveSnapshot(nullptr);
#endif
}

void xrDebug::SetupExceptionHandler()
{
#if defined(USE_BUG_TRAP) && defined(XR_PLATFORM_WINDOWS)
    const auto commandLine = GetCommandLine();

    // disable 'appname has stopped working' popup dialog
    const auto prevMode = SetErrorMode(SEM_NOGPFAULTERRORBOX);
    SetErrorMode(prevMode | SEM_NOGPFAULTERRORBOX);
    BT_InstallSehFilter();

    if (!GEnv.isDedicatedServer && !strstr(commandLine, "-silent_error_mode"))
        BT_SetActivityType(BTA_SHOWUI);
    else
        BT_SetActivityType(BTA_SAVEREPORT);
    BT_SetDialogMessage(BTDM_INTRO2,
                        "This is OpenXRay crash reporting client. "
                        "To help the development process, "
                        "please Submit Bug or save report and email it manually (button More...)."
                        "\r\n"
                        "Many thanks in advance and sorry for the inconvenience.");
    BT_SetPreErrHandler(PreErrorHandler, 0);
    BT_SetAppName("OpenXRay");
    BT_SetReportFormat(BTRF_TEXT);
    BT_SetFlags(BTF_DETAILEDMODE | BTF_ATTACHREPORT);

    auto minidumpFlags = MiniDumpWithDataSegs|
        MiniDumpWithIndirectlyReferencedMemory |
        MiniDumpScanMemory |
        MiniDumpWithProcessThreadData |
        MiniDumpWithThreadInfo;

    if (strstr(commandLine, "-full_memory_dump"))
        minidumpFlags |= MiniDumpWithFullMemory | MiniDumpIgnoreInaccessibleMemory;
    else if (strstr(commandLine, "-detailed_minidump"))
        minidumpFlags |= MiniDumpWithIndirectlyReferencedMemory;

    BT_SetDumpType(minidumpFlags);
    //BT_SetSupportEMail("cop-crash-report@stalker-game.com");
    BT_SetSupportEMail("openxray@yahoo.com");
    BT_SetSupportURL("https://github.com/OpenXRay/xray-16/issues");
#endif
}

void xrDebug::OnFilesystemInitialized()
{
#ifdef USE_BUG_TRAP
    string_path path{};
    FS.update_path(path, "$logs$", "", false);
    if (!path[0] || path[0] != _DELIMITER && path[1] != ':') // relative path
    {
        string_path currentDir;
        _getcwd(currentDir, sizeof(currentDir));
        string_path relDir;
        xr_strcpy(relDir, path);
        strconcat(path, currentDir, DELIMITER, relDir);
    }
    xr_strcat(path, log_name());
    BT_AddLogFile(path);

    if (FS.update_path(path, "$app_data_root$", "reports", false))
    {
        BT_SetReportFilePath(path);
    }
#endif
}

bool xrDebug::DebuggerIsPresent()
{
#ifdef XR_PLATFORM_WINDOWS
    return IsDebuggerPresent();
#elif defined(XR_PLATFORM_APPLE)
    int mib[] = { CTL_KERN, KERN_PROC, KERN_PROC_PID, getpid() };
    kinfo_proc processInfo{};
    size_t processInfoSize = sizeof(processInfo);

    if (sysctl(mib, std::size(mib), &processInfo, &processInfoSize, nullptr, 0) != 0)
        return false;

    return (processInfo.kp_proc.p_flag & P_TRACED) != 0;
#elif defined(PTRACE_AVAILABLE)
    // Ask the kernel who is tracing us instead of poking ptrace ourselves.
    // PTRACE_TRACEME hands the calling thread to its parent, and PTRACE_DETACH
    // does not undo that: DETACH only applies when we are the tracer, not when
    // we traced ourselves. On Android the parent is zygote, which never consumes
    // trace events, so the frame thread later parks in ptrace_stop ('t') with the
    // level already rendered and no further frames. That is a permanent freeze
    // the engine causes on itself the first time anything asks IsDebuggerPresent.
    {
        FILE* status = fopen("/proc/self/status", "r");
        if (!status)
            return false;
        char line[256];
        bool traced = false;
        while (fgets(line, sizeof(line), status))
        {
            if (strncmp(line, "TracerPid:", 10) == 0)
            {
                traced = strtol(line + 10, nullptr, 10) != 0;
                break;
            }
        }
        fclose(status);
        return traced;
    }
#else
    return false;
#endif
}

void xrDebug::FormatLastError(char* buffer, const size_t& bufferSize)
{
#if defined(XR_PLATFORM_WINDOWS)
    const int lastErr = GetLastError();
    if (lastErr == ERROR_SUCCESS)
    {
        *buffer = 0;
        return;
    }
    void* msg = nullptr;
    FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM, nullptr, lastErr,
                  MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (pstr)&msg, 0, nullptr);
    // XXX nitrocaster: check buffer overflow
    xr_sprintf(buffer, bufferSize, "[error][%8d]: %s", lastErr, (char*)msg);
    LocalFree(msg);
#endif
}

// XR_MONOLITH_PORT: SEH-фильтр существует только в Windows. На POSIX его роль
// выполняет обработчик сигналов в entry_point.cpp / StackTrace.
#if defined(XR_PLATFORM_WINDOWS)
LONG WINAPI xrDebug::UnhandledFilter(EXCEPTION_POINTERS* exPtrs)
{
#if defined(XR_PLATFORM_WINDOWS)
    ScopeLock lock(&failLock);

    string256 errMsg;
    FormatLastError(errMsg, sizeof(errMsg));
    if (!ErrorAfterDialog && !strstr(GetCommandLine(), "-no_call_stack_assert"))
    {
        CONTEXT save = *exPtrs->ContextRecord;
        xr_vector<xr_string> stackTrace = BuildStackTrace(exPtrs->ContextRecord, 1024);
        *exPtrs->ContextRecord = save;
        Msg("stack trace:\n");
#ifdef DEBUG
        if (!DebuggerIsPresent())
            os_clipboard::copy_to_clipboard("stack trace:\r\n\r\n");
#endif
        string4096 buffer;
        for (size_t i = 0; i < stackTrace.size(); i++)
        {
            Log(stackTrace[i].c_str());
            xr_sprintf(buffer, sizeof(buffer), "%s\r\n", stackTrace[i].c_str());
#ifdef DEBUG
            if (!DebuggerIsPresent())
                os_clipboard::update_clipboard(buffer);
#endif
        }
        if (*errMsg)
        {
            Msg("\n%s", errMsg);
            xr_strcat(errMsg, "\r\n");
#ifdef DEBUG
            if (!DebuggerIsPresent())
                os_clipboard::update_clipboard(buffer);
#endif
        }
    }
    FlushLog();

    if (windowHandler)
        windowHandler->OnErrorDialog(true);

    static constexpr pcstr fatalError = "Fatal error";

    AssertionResult msgRes = AssertionResult::abort;

    if (!ErrorAfterDialog && ShowErrorMessage)
    {
        static constexpr pcstr msg = "Fatal error occurred\n\n"
            "Press OK to abort program execution";
        msgRes = ShowMessage(fatalError, msg);
    }

    BT_SetUserMessage(fatalError);
    BT_SaveSnapshotEx(exPtrs, nullptr);

    const auto reportRes = ReportFault(exPtrs, 0);
    if (msgRes != AssertionResult::abort ||
        reportRes == frrvLaunchDebugger)
    {
        constexpr cpcstr debugger = "Please, attach the debugger to the process"
            " if you want to debug this fatal error.";
        ShowMessage("xrDebug", debugger);
        if (DebuggerIsPresent())
            DEBUG_BREAK;
    }

    // Typically, PrevFilter is BugTrap filter
    if (PrevFilter)
    {
        if (windowHandler)
            windowHandler->OnFatalError();
        PrevFilter(exPtrs);
    }

    if (windowHandler)
        windowHandler->OnErrorDialog(false);

    return EXCEPTION_CONTINUE_SEARCH;
#else
    return 0;
#endif
}
#endif // XR_PLATFORM_WINDOWS

#ifndef USE_BUG_TRAP
[[noreturn]]
void xr_terminate()
{
#if defined(XR_PLATFORM_WINDOWS)
    if (strstr(GetCommandLine(), "-silent_error_mode"))
        exit(-1);
#endif
    //ScopeLock lock(&failLock);

    string4096 assertionInfo;
    xrDebug::GatherInfo(assertionInfo,sizeof(assertionInfo), DEBUG_INFO, nullptr, "Unexpected application termination");
    xr_strcat(assertionInfo, "Press OK to abort execution\r\n");
    // std::terminate is reached for an uncaught exception or a failed noexcept,
    // and exit(-1) below is just as silent as _Exit(): no signal, no tombstone,
    // nothing in logcat. Record it before leaving, so "the game just vanished"
    // at least leaves a trace of what unterminated.
    {
        const char* msg = "std::terminate: uncaught exception or failed noexcept";
        char line[512];
        const int n = xr_sprintf(line, sizeof(line), "*** OpenXRay TERMINATE: %s ***\n", msg);
        if (n > 0)
        {
            write(2, line, (size_t)n);
            FILE* f = fopen("/sdcard/OpenXRay/crash.log", "ae");
            if (f)
            {
                fwrite(line, 1, (size_t)n, f);
                fclose(f);
            }
        }
    }
    xrDebug::ShowMessage("Fatal Error", assertionInfo);
    fflush(nullptr);
    exit(-1);
}
#endif // USE_BUG_TRAP

struct XRStackTrace
{
    void** frames;
    int max;
    int n;
};

static _Unwind_Reason_Code xr_unwind_cb(struct _Unwind_Context* ctx, void* arg)
{
    XRStackTrace* st = static_cast<XRStackTrace*>(arg);
    if (st->n >= st->max)
        return _URC_END_OF_STACK;
    const uintptr_t pc = _Unwind_GetIP(ctx);
    if (pc)
        st->frames[st->n++] = reinterpret_cast<void*>(pc);
    return _URC_NO_REASON;
}

static int xr_unwind_stack(void** frames, int max)
{
    // Fill forwards from index 0. _Unwind_Backtrace visits the innermost frame
    // first, so frames[0] is where the fault happened and frames[n-1] is this
    // handler itself. Filling from the end instead (the previous frames[cap--])
    // put the data at indices 44..63 while the printer read 0..19, which is
    // why every address reported as 0x0.
    XRStackTrace st{frames, max, 0};
    _Unwind_Backtrace(xr_unwind_cb, &st);
    return st.n;
}

static void handler_base(const char* reason)
{
    // Report BEFORE calling Fail(). Fail() reaches ShowMessage, which returns
    // `abort`, which runs DEBUG_BREAK and kills the process with SIGTRAP -- so
    // anything written after that call was unreachable, which is why a segfault
    // on an NPC produced no report at all. Write the evidence first.

    // We are inside a signal handler for SIGSEGV/SIGABRT/SIGFPE/...: the
    // faulting instruction is still there, so simply returning re-runs it and
    // traps again, forever. Fail() no longer aborts on Android (see
    // ShowMessage), so the termination has to be explicit here.
    //
    // _Exit() skips every stdio buffer, and the reason we are dying is exactly
    // the one thing worth reading. Write it somewhere that survives the exit:
    // stderr, and an unbuffered file next to the log, then flush before we go.
    {
        const char* msg = reason ? reason : "unspecified";
        char line[8192];
        int n = xr_sprintf(line, sizeof(line), "*** OpenXRay FATAL SIGNAL: %s ***\n", msg);
        // Unwind on the faulting thread: this runs inside the signal handler, so
        // the frames below are the ones that actually faulted.
        {
            void* frames[64];
            const int count = xr_unwind_stack(frames, (int)(sizeof(frames) / sizeof(frames[0])));
            n += xr_sprintf(line + n, sizeof(line) - n, "  frames: %d\n", count);
            // frames[0] is the innermost frame: that is where it faulted.
            for (int i = 0; i < count && n > 0 && n < (int)sizeof(line) - 128; ++i)
            {
                Dl_info di;
                const char* sym = "??";
                const char* obj = "??";
                if (dladdr(frames[i], &di) != 0)
                {
                    if (di.dli_sname)
                        sym = di.dli_sname;
                    if (di.dli_fname)
                        obj = di.dli_fname;
                }
                // Print through unsigned long, not %p: xr_sprintf is this
                // project's own vsnprintf wrapper and has no %p conversion.
                n += xr_sprintf(line + n, sizeof(line) - n, "  #%02d 0x%lx %s (%s)\n",
                    i, (unsigned long)(uintptr_t)frames[i], sym, obj);
            }
        }
        if (n > 0 && n < (int)sizeof(line))
        {
            write(2, line, (size_t)n); // stderr, unbuffered
            FILE* f = fopen("/sdcard/OpenXRay/crash.log", "ae");
            if (f)
            {
                fwrite(line, 1, (size_t)n, f);
                fclose(f);
            }
        }
    }

    bool ignoreAlways = false;
    xrDebug::Fail(ignoreAlways, DEBUG_INFO, nullptr, reason, nullptr, nullptr);
    fflush(nullptr);
    std::_Exit(1);
}

// Launchers (PortMaster, etc.) stop the game with SIGTERM when the user quits.
// Routing that to handler_base would open a fatal-error dialog that can hang on
// KMSDRM/Wayland handhelds; exit quietly instead (_Exit is async-signal-safe).
#if !defined(XR_PLATFORM_WINDOWS) && !defined(XR_PLATFORM_ANDROID)
static void sigterm_handler(int)
{
    _Exit(0);
}
#endif

#if defined(XR_PLATFORM_WINDOWS)
static void invalid_parameter_handler(const wchar_t* expression, const wchar_t* function, const wchar_t* file,
                                      unsigned int line, uintptr_t reserved)
{
    bool ignoreAlways = false;
    string4096 mbExpression;
    string4096 mbFunction;
    string4096 mbFile;
    size_t convertedChars = 0;
    if (expression)
        wcstombs_s(&convertedChars, mbExpression, sizeof(mbExpression), expression, (wcslen(expression) + 1) * 2);
    else
        xr_strcpy(mbExpression, "");
    if (function)
        wcstombs_s(&convertedChars, mbFunction, sizeof(mbFunction), function, (wcslen(function) + 1) * 2);
    else
        xr_strcpy(mbFunction, __FUNCTION__);
    if (file)
        wcstombs_s(&convertedChars, mbFile, sizeof(mbFile), file, (wcslen(file) + 1) * 2);
    else
    {
        line = __LINE__;
        xr_strcpy(mbFile, __FILE__);
    }
    xrDebug::Fail(ignoreAlways, {mbFile, int(line), mbFunction}, mbExpression, "invalid parameter");
}
#endif

void xrDebug::OnThreadSpawn()
{
#ifndef __SANITIZE_ADDRESS__
    std::signal(SIGINT,  nullptr);
    std::signal(SIGILL,  +[](int signal) { handler_base("illegal instruction"); });
    std::signal(SIGFPE,  +[](int signal) { handler_base("floating point error"); });
#   ifdef DEBUG
    std::signal(SIGSEGV, +[](int signal) { handler_base("segmentation fault"); });
#   elif defined(XR_PLATFORM_ANDROID)
    // Release builds used to run with no SIGSEGV handler at all: SIGSEGV was
    // only trapped under DEBUG. Every crash in a shipped APK therefore died
    // with the default disposition -- no message, no crash.log, and a bare
    // "libsigchain: Setting SIGSEGV to SIG_DFL" in logcat, which is all that
    // was ever captured from a hit on an NPC. Install it for real, on an
    // alternate stack so a stack-overflow fault can still be reported (the
    // handler cannot run on the stack that just overflowed), and with
    // SA_ONSTACK for the same reason.
    {
        // Size it explicitly: SIGSTKSZ is only a few KB on Android, and the
        // handler below formats its report into a multi-KB buffer. Scaling off
        // SIGSTKSZ gave an altstack too small to hold the report, so writing it
        // ran off the end of the alternate stack and produced the all-zero,
        // garbage-prefixed crash.log seen in the field.
        static char altstack[64 * 1024] __attribute__((aligned(16)));
        stack_t ss;
        ss.ss_sp = altstack;
        ss.ss_size = sizeof(altstack);
        ss.ss_flags = 0;
        sigaltstack(&ss, nullptr);

        struct sigaction sa;
        std::memset(&sa, 0, sizeof(sa));
        sa.sa_handler = +[](int) { handler_base("segmentation fault"); };
        sigemptyset(&sa.sa_mask);
        sa.sa_flags = SA_ONSTACK | SA_RESETHAND;
        sigaction(SIGSEGV, &sa, nullptr);
        sigaction(SIGBUS, &sa, nullptr);
        sigaction(SIGILL, &sa, nullptr);
    }
#   endif
    std::signal(SIGABRT, +[](int signal) { handler_base("application is aborting"); });
#if defined(XR_PLATFORM_WINDOWS) || defined(XR_PLATFORM_ANDROID)
    std::signal(SIGTERM, +[](int signal) { handler_base("termination with exit code 3"); });
#else
    std::signal(SIGTERM, sigterm_handler);
#endif

#   if defined(XR_PLATFORM_WINDOWS)
    std::signal(SIGABRT_COMPAT, +[](int signal) { handler_base("application is aborting"); });
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    _set_invalid_parameter_handler(&invalid_parameter_handler);
    _set_new_mode(1);
    _set_new_handler(&out_of_memory_handler);
    _set_purecall_handler(+[] { handler_base("pure virtual function call"); });
#   endif

#   ifdef USE_BUG_TRAP
    BT_SetTerminate();
#   else
    std::set_terminate(xr_terminate);
#   endif
#endif
}

void xrDebug::OnThreadExit()
{
#ifndef __SANITIZE_ADDRESS__
    std::signal(SIGINT,  nullptr);
    std::signal(SIGILL,  nullptr);
    std::signal(SIGFPE,  nullptr);
    std::signal(SIGSEGV, nullptr);
    std::signal(SIGABRT, nullptr);
    std::signal(SIGTERM, nullptr);
    std::set_terminate(nullptr);

#   if defined(XR_PLATFORM_WINDOWS)
    std::signal(SIGABRT_COMPAT, nullptr);
    _set_abort_behavior(0, 0);
    _set_invalid_parameter_handler(nullptr);
    _set_new_mode(1);
    _set_new_handler(nullptr);
    _set_purecall_handler(nullptr);
#   endif
#endif
}

void xrDebug::Initialize(pcstr commandLine)
{
    ZoneScoped;
    *BugReportFile = 0;
    OnThreadSpawn();
    SetupExceptionHandler();
    SDL_SetAssertionHandler(SDLAssertionHandler, nullptr);
    // exception handler to all "unhandled" exceptions
#if defined(XR_PLATFORM_WINDOWS)
    PrevFilter = SetUnhandledExceptionFilter(UnhandledFilter);
#endif
#ifdef MASTER_GOLD
    ShowErrorMessage = commandLine ? !!strstr(commandLine, "-show_error_window") : false;
#endif
}

void xrDebug::Finalize()
{
    OnThreadExit();
    SDL_SetAssertionHandler(nullptr, nullptr);
#if defined(XR_PLATFORM_WINDOWS)
    SetUnhandledExceptionFilter(nullptr);
#endif
#ifdef MASTER_GOLD
    ShowErrorMessage = false;
#endif
}
