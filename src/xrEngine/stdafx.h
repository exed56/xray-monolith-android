#ifndef STDAFX_3DA
#define STDAFX_3DA
#pragma once

#ifdef _EDITOR
#include ".."
#else

#ifndef NDEBUG
# ifndef INGAME_EDITOR
# define INGAME_EDITOR
# endif // #ifndef INGAME_EDITOR
#endif // #ifndef NDEBUG

#ifdef INGAME_EDITOR
# define _WIN32_WINNT 0x0550
#endif // #ifdef INGAME_EDITOR

#include "../xrCore/xrCore.h"
#include "../Include/xrAPI/xrAPI.h"

#ifdef _DEBUG
# define D3D_DEBUG_INFO
#endif

#pragma warning(push)
#pragma warning(disable:4995)
#include <d3d9.h>
//#include <dplay8.h>
#pragma warning(pop)

// you must define ENGINE_BUILD then building the engine itself
// and not define it if you are about to build DLL
// XR_MONOLITH_PORT: ENGINE_API/DLL_API объявляются здесь, но используются
// и в других заголовках xrEngine, подключаемых по отдельности.
#ifndef ENGINE_API
#define ENGINE_API
#endif
#ifndef DLL_API
#define DLL_API
#endif

#ifndef NO_ENGINE_API
#ifdef ENGINE_BUILD
#define DLL_API
//__declspec(dllimport)
#define ENGINE_API
//__declspec(dllexport)
#else
#undef DLL_API
#define DLL_API
//__declspec(dllexport)
#define ENGINE_API
//__declspec(dllimport)
#endif
#else
#define ENGINE_API
#define DLL_API
#endif // NO_ENGINE_API

#define ECORE_API

// Our headers
#include "Engine.h"
#include "defines.h"
#ifndef NO_XRLOG
#include "../xrCore/log.h"
#endif
#include "device.h"
#include "../xrCore/FS.h"

#include "../xrCDB/xrXRC.h"

#include "../xrSound/Sound.h"

// XR_MONOLITH_PORT: xrEngine/GameFont.h — CGameFont. На Windows эти заголовки
// приезжали через общий precompiled header редактора, который в Android-порту
// отсутствует (каталога src/editors в дереве нет).
#include "GameFont.h"

// XR_MONOLITH_PORT: xrEngine/xr_object.h — CObject. На Windows эти заголовки
// приезжали через общий precompiled header редактора, который в Android-порту
// отсутствует (каталога src/editors в дереве нет).
#include "xr_object.h"


extern ENGINE_API CInifile* pGameIni;

	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.

//AVO: lua re-org
#ifdef USE_LUAJIT_ONE //defined in project props
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
#else
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
#endif
//#include "lua/library_linkage.h"
//-AVO

	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.

	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.

	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.

#ifndef DEBUG
# define LUABIND_NO_ERROR_CHECKING
#endif

#if !defined(DEBUG) || defined(FORCE_NO_EXCEPTIONS)
# define LUABIND_NO_EXCEPTIONS
# define BOOST_NO_EXCEPTIONS
#endif

#define LUABIND_DONT_COPY_STRINGS

// XR_MONOLITH_PORT: макрос перенесён в src/xrCore/xr_ini.h — игровой код
// (xrGame) пользуется им, но не включает xrEngine/stdafx.h.
#ifndef READ_IF_EXISTS
#define READ_IF_EXISTS(ltx,method,section,name,default_value)\
 (((ltx)->line_exist(section, name)) ? ((ltx)->method(section, name)) : (default_value))
#endif

#endif // !M_BORLAND
#endif // !defined STDAFX_3DA
