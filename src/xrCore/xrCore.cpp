// xrCore.cpp : Defines the entry point for the DLL application.
//
#include "stdafx.h"
#if defined(XR_PLATFORM_POSIX)
#include <unistd.h>
#endif
#pragma hdrstop

// XR_MONOLITH_PORT: mmsystem.h/objbase.h — только Windows (winmm, COM).
#if defined(XR_PLATFORM_WINDOWS)
#include <mmsystem.h>
#include <objbase.h>
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
#endif
#include "xrCore.h"

#ifdef DEBUG
# include <malloc.h>
#endif // DEBUG

#include<fstream>
#include <iostream>
#include <string>

XRCORE_API xrCore Core;
extern XRCORE_API u32 build_id;
extern XRCORE_API LPCSTR build_date;

namespace CPU
{
	extern void Detect();
};

static u32 init_counter = 0;

//extern char g_application_path[256];

//. extern xr_vector<shared_str>* LogFile;

// demonized: print modded exes version
extern int get_modded_exes_version();
extern xr_string get_modded_exes_version_string();
extern LPCSTR get_modded_exes_name();
extern std::string timeInDMYHMSMMM();

char* g_android_command_line = nullptr;

void xrCore::_initialize(LPCSTR _ApplicationName, LogCallback cb, BOOL init_fs, LPCSTR fs_fname)
{
	xr_strcpy(ApplicationName, _ApplicationName);
	// XR_MONOLITH_PORT: колбэк лога нужен уже во время инициализации файловой
	// системы — именно оттуда xrDebug::DoExit пишет фатальную ошибку. Раньше
	// SetLogCB(cb) вызывался в самом конце функции, и все сообщения (включая
	// текст фатальной ошибки) уходили в никуда: файл лога ещё не открыт,
	// консоли на Android нет.
	SetLogCB(cb);
	if (0 == init_counter)
	{
#ifdef XRCORE_STATIC
        _clear87();
        _control87(_PC_53, MCW_PC);
        _control87(_RC_CHOP, MCW_RC);
        _control87(_RC_NEAR, MCW_RC);
        _control87(_MCW_EM, MCW_EM);
#endif
		// Init COM so we can use CoCreateInstance
		// HRESULT co_res =
#if defined(XR_PLATFORM_WINDOWS)
		Params = xr_strdup(GetCommandLine());
#elif defined(XR_PLATFORM_ANDROID)
		Params = g_android_command_line ? xr_strdup(g_android_command_line) : xr_strdup("");
#else
		Params = xr_strdup("");
#endif
#if !defined(XR_PLATFORM_ANDROID)
		// XR_MONOLITH_PORT: командную строку на Android собирает лаунчер, все
		// ключи и так в нижнем регистре. Приводить к нижнему регистру весь
		// Params нельзя — вместе с ключами портится путь в -game_path, а
		// регистр на внешнем хранилище значим.
		xr_strlwr(Params);
#endif
#if defined(XR_PLATFORM_WINDOWS)
		if (!strstr(Params, "-editor"))
			CoInitializeEx(NULL, COINIT_MULTITHREADED);
#endif

		string_path fn, dr, di;

		// application path
#if defined(XR_PLATFORM_WINDOWS)
		GetModuleFileName(GetModuleHandle(MODULE_NAME), fn, sizeof(fn));
		_splitpath(fn, dr, di, 0, 0);
		strconcat(sizeof(ApplicationPath), ApplicationPath, dr, di);
#elif defined(XR_PLATFORM_POSIX)
		getcwd(ApplicationPath, sizeof(ApplicationPath));
#endif

#ifndef _EDITOR
		//        xr_strcpy(g_application_path, sizeof(g_application_path), ApplicationPath);
#endif

#ifdef _EDITOR
        // working path
        if (strstr(Params, "-wf"))
        {
            string_path c_name;
            sscanf(strstr(Core.Params, "-wf ") + 4, "%[^ ] ", c_name);
            SetCurrentDirectory(c_name);
        }
#endif

#if defined(XR_PLATFORM_WINDOWS)
		GetCurrentDirectory(sizeof(WorkingPath), WorkingPath);
#elif defined(XR_PLATFORM_POSIX)
		getcwd(WorkingPath, sizeof(WorkingPath));
#endif

		// User/Comp Name
#if defined(XR_PLATFORM_WINDOWS)
		DWORD sz_user = sizeof(UserName);
		GetUserName(UserName, &sz_user);

		DWORD sz_comp = sizeof(CompName);
		GetComputerName(CompName, &sz_comp);
#elif defined(XR_PLATFORM_POSIX)
		xr_strcpy(UserName, sizeof(UserName), "Player");
		xr_strcpy(CompName, sizeof(CompName), "Computer");
#endif

		// Mathematics & PSI detection
		CPU::Detect();

		Memory._initialize(strstr(Params, "-mem_debug") ? TRUE : FALSE);

		DUMP_PHASE;

		InitLog();
		_initialize_cpu();

		// Debug._initialize ();

		rtc_initialize();

		time_t _time = time(NULL);
		tm* time = localtime(&_time);
		april1 = time ? (time->tm_mday == 1 && time->tm_mon == 3) : false;

		// XR_MONOLITH_PORT: xr_FS — xr_unique_ptr (std::unique_ptr), неявного
		// преобразования из сырого указателя нет (в отличие от MSVC-расширений).
		xr_FS.reset(xr_new<CLocatorAPI>());

		xr_EFS = xr_new<EFS_Utils>();
		//. R_ASSERT (co_res==S_OK);

		//Load cmd line from file if it exists
		std::ifstream cmdlineTxt;
		char path_A[MAX_PATH];
		strcpy(path_A, Core.ApplicationPath);
		strcat(path_A, "\\..\\commandline.txt");
		cmdlineTxt.open(path_A);
		
		if (!cmdlineTxt)
		{
			cmdlineTxt.close();
			strcpy(path_A, Core.WorkingPath);
			strcat(path_A, "\\commandline.txt");
			cmdlineTxt.open(path_A);
		}

		if (cmdlineTxt)
		{
			Msg("Found commandline file!");
			std::string line;
			char temp[2048];
			// XR_MONOLITH_PORT: Params не строковый литерал, иначе -Werror=format-security
			sprintf(temp, "%s", Params);
			strcat(temp, " ");
			while (std::getline(cmdlineTxt, line))
			{
				strcat(temp, line.c_str());
				strcat(temp, " ");
			}
			Params = xr_strdup(temp);
		}
		cmdlineTxt.close();
	}
	if (init_fs)
	{
		u32 flags = 0;
		if (0 != strstr(Params, "-build")) flags |= CLocatorAPI::flBuildCopy;
		if (0 != strstr(Params, "-ebuild")) flags |= CLocatorAPI::flBuildCopy | CLocatorAPI::flEBuildCopy;
#ifdef DEBUG
        if (strstr(Params, "-cache")) flags |= CLocatorAPI::flCacheFiles;
        else flags &= ~CLocatorAPI::flCacheFiles;
#endif // DEBUG
#ifdef _EDITOR // for EDITORS - no cache
        flags &= ~CLocatorAPI::flCacheFiles;
#endif // _EDITOR
		flags |= CLocatorAPI::flScanAppRoot;

#ifndef _EDITOR
#ifndef ELocatorAPIH
		if (0 != strstr(Params, "-file_activity")) flags |= CLocatorAPI::flDumpFileActivity;
#endif
#endif
		FS._initialize(flags, 0, fs_fname);
		// XR_MONOLITH_PORT: build_date/build_id/get_modded_exes_* определены в
		// xrEngine/xrServerEntities и на POSIX объявлены weak — могут быть null,
		// если соответствующая библиотека ещё не в таблице символов.
		Msg("'%s' build %d, %s\n", "xrCore", build_id, build_date ? build_date : "?");
		{
			LPCSTR modded_name = get_modded_exes_name();
			xr_string modded_version = get_modded_exes_version_string();
			Msg("%s version %s\n", modded_name ? modded_name : "modded exes",
			    modded_version.empty() ? "?" : modded_version.c_str());
		}
		Msg("Game started: %s\n", timeInDMYHMSMMM().c_str());
		EFS._initialize();
#ifdef DEBUG
#ifndef _EDITOR
        Msg("Process heap 0x%08x", GetProcessHeap());
#endif
#endif // DEBUG
	}
	init_counter++;
}

#ifndef _EDITOR
#include "compression_ppmd_stream.h"
extern compression::ppmd::stream* trained_model;
#endif
void xrCore::_destroy()
{
	--init_counter;
	if (0 == init_counter)
	{
		FS._destroy();
		EFS._destroy();
		// XR_MONOLITH_PORT: xr_FS — xr_unique_ptr, освобождение делает деструктор;
		// xr_EFS — обычный указатель, его освобождает xr_delete.
		xr_FS.reset();
		xr_delete(xr_EFS);

#ifndef _EDITOR
		if (trained_model)
		{
			void* buffer = trained_model->buffer();
			xr_free(buffer);
			xr_delete(trained_model);
		}
#endif
		xr_free(Params);
		Memory._destroy();
	}
}

#ifndef XRCORE_STATIC

//. why ???
// XR_MONOLITH_PORT: точка входа DLL (_clear87/_control87/COM/timeBeginPeriod) —
// сущность Windows. На Android её нет: процесс запускает SDLActivity, а
// состояние CPU настраивается в CPU::Detect().
#if !defined(_EDITOR) && defined(XR_PLATFORM_WINDOWS)
//BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD ul_reason_for_call, LPVOID lpvReserved)
BOOL DllMainXrCore(HANDLE hinstDLL, DWORD ul_reason_for_call, LPVOID lpvReserved)
{
	switch (ul_reason_for_call)
	{
	case DLL_PROCESS_ATTACH:
		{
			_clear87();
			_control87(_PC_53, MCW_PC);
			_control87(_RC_CHOP, MCW_RC);
			_control87(_RC_NEAR, MCW_RC);
			_control87(_MCW_EM, MCW_EM);
		}
		//. LogFile.reserve (256);
		break;
	case DLL_THREAD_ATTACH:
		if (!strstr(GetCommandLine(), "-editor"))
			CoInitializeEx(NULL, COINIT_MULTITHREADED);
		timeBeginPeriod(1);
		break;
	case DLL_THREAD_DETACH:
		break;
	case DLL_PROCESS_DETACH:
#ifdef USE_MEMORY_MONITOR
        memory_monitor::flush_each_time(true);
#endif // USE_MEMORY_MONITOR
		break;
	}
	return TRUE;
}
#endif // !_EDITOR && XR_PLATFORM_WINDOWS
#endif // XRCORE_STATIC

// XR_MONOLITH_PORT: из openxray/xrCore.cpp
XRCORE_API bool xr_has_cmdline_flag(pcstr flag)
{
    if (!flag || !flag[0])
        return false;

    pcstr params = Core.Params;
    if (!params)
        return false;

    const size_t len = xr_strlen(flag);
    pcstr p = params;
    while (true)
    {
        while (*p == ' ' || *p == '\t')
            ++p;
        if (*p == 0)
            return false;

        if (strncmp(p, flag, len) == 0 && (p[len] == ' ' || p[len] == '\t' || p[len] == 0))
            return true;

        while (*p != 0 && *p != ' ' && *p != '\t')
            ++p;
    }
}
