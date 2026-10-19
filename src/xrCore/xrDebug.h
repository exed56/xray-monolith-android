#ifndef xrDebugH
#define xrDebugH
#pragma once

// XR_MONOLITH_PORT: под API из openxray нужны pcstr/string_path/Lock — раньше
// этот заголовок их не тянул, потому что монолитовский интерфейс обходился
// LPCSTR и char*. string_path приходит из _types.h — отдельного string_path.h
// в monolith нет.
#include "xr_types.h"
#include "Lock.hpp"

#include <string>

typedef void crashhandler(void);
typedef void on_dialog(bool before);

// ---------------------------------------------------------------------------
// XR_MONOLITH_PORT: xrDebug.cpp в этой ветке переписан на API из openxray
// (AssertionResult / Fail / GatherInfo / окно-обработчик), а заголовок остался
// монолитовским. Поэтому дописываем недостающее, НЕ трогая монолитовский
// интерфейс: fail()/error()/soft_fail() разворачиваются макросами VERIFY/R_ASSERT
// в xrDebug_macros.h, которые зовутся тысячи раз по всему движку.
// ---------------------------------------------------------------------------

struct SDL_Window;

enum class AssertionResult : int
{
	undefined = -1,
	ignore,
	tryAgain,
	abort,
	ok
};

class ErrorLocation
{
public:
	const char* File = nullptr;
	int Line = -1;
	const char* Function = nullptr;

	ErrorLocation(const char* file, int line, const char* function)
	{
		File = file;
		Line = line;
		Function = function;
	}

	ErrorLocation(const ErrorLocation& rhs) : ErrorLocation(rhs.File, rhs.Line, rhs.Function) {}

	ErrorLocation& operator=(const ErrorLocation& rhs)
	{
		File = rhs.File;
		Line = rhs.Line;
		Function = rhs.Function;
		return *this;
	}
};

// Окно/конфиг движка: xrDebug.cpp дёргает их из SDL-слоя, чтобы показать диалог
// и взять путь к user.ltx. На Android реализации нет — nullptr, это обработано.
class IWindowHandler
{
public:
	virtual ~IWindowHandler() {}
	virtual void* GetApplicationWindowHandle() const { return nullptr; }
	virtual SDL_Window* GetApplicationWindow() { return nullptr; }
	virtual void OnErrorDialog(bool /*beforeDialog*/) {}
	virtual void OnFatalError() {}
};

class IUserConfigHandler
{
public:
	virtual ~IUserConfigHandler() {}
	virtual pcstr GetUserConfigFileName() { return nullptr; }
};

class XRCORE_API xrDebug
{
public:
	// XR_MONOLITH_PORT: хук из openxray (BugTrap-логика); на Android — no-op
	static void OnFilesystemInitialized();

	// Типы объявлены до private-секции: ниже на них ссылаются статические поля.
	using OutOfMemoryCallbackFunc = void(*)();
	// Сигнатура SEH-фильтра. На POSIX никогда не вызывается (нет SEH),
	// но xrDebug.cpp определяет её и в POSIX-ветке.
	using UnhandledExceptionFilter = long (*)(void*);

private:
	crashhandler* handler;
	on_dialog* m_on_dialog;

	// Статическое состояние из openxray-API
	static IWindowHandler* windowHandler;
	static IUserConfigHandler* userConfigHandler;
	static string_path BugReportFile;
	static bool ErrorAfterDialog;
	static bool ShowErrorMessage;
	static OutOfMemoryCallbackFunc OutOfMemoryCallback;
	static UnhandledExceptionFilter PrevFilter;
	static Lock failLock;

	// Приватные помощники из xrDebug.cpp
	static void FormatLastError(char* buffer, const size_t& bufferSize);
	static void SetupExceptionHandler();
	static long UnhandledFilter(void* exPtrs);
	static void PreErrorHandler(long code);

public:
	// ---- openxray-API, используемый переписанным xrDebug.cpp ----------------
	static void Initialize(pcstr commandLine);
	static void Finalize();
	static void OnThreadSpawn();
	static void OnThreadExit();

	static bool DebuggerIsPresent();
	// Используется Threading/TaskManager: «мы уже внутри обработчика ошибки»,
	// чтобы не заходить в него рекурсивно.
	static bool ProcessingFailure() { return failLock.IsLocked(); }
	static void LogStackTrace(pcstr header);
	static IWindowHandler* GetWindowHandler() { return windowHandler; }
	static void SetWindowHandler(IWindowHandler* handler) { windowHandler = handler; }
	static IUserConfigHandler* GetUserConfigHandler() { return userConfigHandler; }
	static void SetUserConfigHandler(IUserConfigHandler* handler) { userConfigHandler = handler; }
	static OutOfMemoryCallbackFunc GetOutOfMemoryCallback() { return OutOfMemoryCallback; }
	static void SetOutOfMemoryCallback(OutOfMemoryCallbackFunc cb) { OutOfMemoryCallback = cb; }
	static bool WouldShowErrorMessage() { return ShowErrorMessage; }
	static pcstr ErrorToString(long code);
	static void SetBugReportFile(const char* fileName);

	static void GatherInfo(char* assertionInfo, size_t bufferSize, const ErrorLocation& loc, const char* expr,
	                       const char* desc, const char* arg1 = nullptr, const char* arg2 = nullptr);
	static void Fatal(const ErrorLocation& loc, const char* format, ...);

	static AssertionResult Fail(bool& ignoreAlways, const ErrorLocation& loc, const char* expr, long hresult,
	                            const char* arg1 = nullptr, const char* arg2 = nullptr);
	static AssertionResult Fail(bool& ignoreAlways, const ErrorLocation& loc, const char* expr,
	                            const char* desc = "assertion failed", const char* arg1 = nullptr,
	                            const char* arg2 = nullptr);
	static AssertionResult Fail(bool& ignoreAlways, const ErrorLocation& loc, const char* expr,
	                            const std::string& desc, const char* arg1 = nullptr, const char* arg2 = nullptr);
	[[noreturn]] static void DoExit(const std::string& message);
	static AssertionResult ShowMessage(pcstr title, pcstr message, bool simpleMode = true);

	// ---- перегрузки под макрос DEBUG_INFO (__FILE__, __LINE__, __FUNCTION__) --
	// Монолитовские макросы в xrDebug_macros.h передают позицию ошибки тремя
	// отдельными аргументами, а openxray-API ждёт ErrorLocation. Эти мосты
	// позволяют живут оба API одновременно.
	static void GatherInfo(char* assertionInfo, size_t bufferSize, const char* file, int line, const char* function,
	                       const char* expr, const char* desc, const char* arg1 = nullptr,
	                       const char* arg2 = nullptr);
	[[noreturn]] static void Fatal(const char* file, int line, const char* function, const char* format, ...);
	static AssertionResult Fail(bool& ignoreAlways, const char* file, int line, const char* function,
	                            const char* expr, long hresult, const char* arg1 = nullptr,
	                            const char* arg2 = nullptr);
	static AssertionResult Fail(bool& ignoreAlways, const char* file, int line, const char* function,
	                            const char* expr, const char* desc = "assertion failed",
	                            const char* arg1 = nullptr, const char* arg2 = nullptr);
	static AssertionResult Fail(bool& ignoreAlways, const char* file, int line, const char* function,
	                            const char* expr, const std::string& desc, const char* arg1 = nullptr,
	                            const char* arg2 = nullptr);

	// ---- монолитовский интерфейс (VERIFY/R_ASSERT и т.д.) -------------------
public:
	void _initialize(const bool& dedicated);
	void _destroy();

public:
	crashhandler* get_crashhandler()
	{
		return handler;
	};

	void set_crashhandler(crashhandler* _handler)
	{
		handler = _handler;
	};

	on_dialog* get_on_dialog()
	{
		return m_on_dialog;
	}

	void set_on_dialog(on_dialog* on_dialog)
	{
		m_on_dialog = on_dialog;
	}

	LPCSTR error2string(long code);

	void gather_info(const char* expression, const char* description, const char* argument0, const char* argument1,
	                 const char* file, int line, const char* function, LPSTR assertion_info,
	                 unsigned int assertion_info_size);

	template <int count>
	inline void gather_info(const char* expression, const char* description, const char* argument0,
	                        const char* argument1, const char* file, int line, const char* function,
	                        char (&assertion_info)[count])
	{
		gather_info(expression, description, argument0, argument1, file, line, function, assertion_info, count);
	}

	void fail(const char* e1, const char* file, int line, const char* function, bool& ignore_always);
	void fail(const char* e1, const std::string& e2, const char* file, int line, const char* function,
	          bool& ignore_always);
	void fail(const char* e1, const char* e2, const char* file, int line, const char* function, bool& ignore_always);
	void fail(const char* e1, const char* e2, const char* e3, const char* file, int line, const char* function,
	          bool& ignore_always);
	void fail(const char* e1, const char* e2, const char* e3, const char* e4, const char* file, int line,
	          const char* function, bool& ignore_always);
	//AVO: print, dont crash
	void soft_fail(LPCSTR e1, LPCSTR file, int line, LPCSTR function);
	void soft_fail(LPCSTR e1, const std::string& e2, LPCSTR file, int line, LPCSTR function);
	void soft_fail(LPCSTR e1, LPCSTR e2, LPCSTR file, int line, LPCSTR function);
	void soft_fail(LPCSTR e1, LPCSTR e2, LPCSTR e3, LPCSTR file, int line, LPCSTR function);
	void soft_fail(LPCSTR e1, LPCSTR e2, LPCSTR e3, LPCSTR e4, LPCSTR file, int line, LPCSTR function);
	void soft_fail(LPCSTR e1, LPCSTR e2, LPCSTR e3, LPCSTR e4, LPCSTR e5, LPCSTR file, int line, LPCSTR function);
	//-AVO
	void error(long code, const char* e1, const char* file, int line, const char* function, bool& ignore_always);
	void error(long code, const char* e1, const char* e2, const char* file, int line, const char* function,
	           bool& ignore_always);
	void _cdecl fatal(const char* file, int line, const char* function, const char* F, ...);
	void backend(const char* reason, const char* expression, const char* argument0, const char* argument1,
	             const char* file, int line, const char* function, bool& ignore_always);
	void do_exit(const std::string& message);
};

// warning
// this function can be used for debug purposes only
IC std::string __cdecl make_string(LPCSTR format, ...)
{
	va_list args;
	va_start(args, format);

	char temp[4096];
	vsprintf(temp, format, args);

	return std::string(temp);
}

extern XRCORE_API xrDebug Debug;

XRCORE_API void LogStackTrace(LPCSTR header);

#include "xrDebug_macros.h"

#endif // xrDebugH
