#pragma once

#define	MTL_EXPORT_API
#define ENGINE_API
#define DLL_API		
#define ECORE_API
//#include "../xrEngine/stdafx.h"

#include "../xrCore/xrCore.h"

#include "../xrServerEntities/smart_cast.h"
//#include "../xrEngine/pure.h"
//#include "../xrEngine/EngineAPI.h"
//#include "../xrEngine/EventAPI.h"


#include "../xrCDB/xrCDB.h"
#include "../xrSound/Sound.h"
//#include "../xrEngine/IGame_Level.h"

	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в .drectve,
	// и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.

#include "xrPhysics.h"

#include "../Include/xrAPI/xrAPI.h"
#ifdef	DEBUG
#include "../Common/compat/d3d9types.h"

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

#endif
//IC IGame_Level &GLevel()
//{
//	VERIFY( g_pGameLevel );
//	return *g_pGameLevel;
//}
class CGameMtlLibrary;
IC CGameMtlLibrary& GMLibrary()
{
	VERIFY(PGMLib);
	return *PGMLib;
}
