// stdafx.h : include file for standard system include files,
//  or project specific include files that are used frequently, but
//      are changed infrequently
//
// Third generation by Oles.

#ifndef stdafxH
#define stdafxH

#pragma once

#include "../xrCore/xrCore.h"

#include "psystem.h"

// XR_MONOLITH_PORT: xrSound/Sound.h — ref_sound, ref_sound_data_ptr. На Windows эти заголовки
// приезжали через общий precompiled header редактора, который в Android-порту
// отсутствует (каталога src/editors в дереве нет).
#include "../xrSound/Sound.h"

// XR_MONOLITH_PORT: xrEngine/GameFont.h — CGameFont. На Windows эти заголовки
// приезжали через общий precompiled header редактора, который в Android-порту
// отсутствует (каталога src/editors в дереве нет).
#include "../xrEngine/GameFont.h"

// XR_MONOLITH_PORT: xrEngine/device.h — Device. На Windows эти заголовки
// приезжали через общий precompiled header редактора, который в Android-порту
// отсутствует (каталога src/editors в дереве нет).
#include "../xrEngine/device.h"

// XR_MONOLITH_PORT: xrEngine/xr_object.h — CObject. На Windows эти заголовки
// приезжали через общий precompiled header редактора, который в Android-порту
// отсутствует (каталога src/editors в дереве нет).
#include "../xrEngine/xr_object.h"


#ifdef __BORLANDC__
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в .drectve,
	// и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
#else
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в .drectve,
	// и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
#endif

#endif //stdafxH
