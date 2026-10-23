////////////////////////////////////////////////////////////////////////////
//	Module 		: xrGame.cpp
//	Created 	: 07.01.2001
//  Modified 	: 27.05.2004
//	Author		: Aleksandr Maksimchuk and Oles' Shyshkovtsov
//	Description : Defines the entry point for the DLL application.
////////////////////////////////////////////////////////////////////////////

#include "../xrCore/stdafx.h"
#include "../xrServerEntities/object_factory.h"
#include "ui/xrUIXmlParser.h"
#include "xr_level_controller.h"
#include "../xrCore/profiler.h"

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

// XR_MONOLITH_PORT: константы точки входа Windows DLL на других платформах
// не объявлены. Здесь они нужны, потому что DllMainXrGame() вызывается из
// xrEngine/EngineAPI.cpp. Дублируем значения windows.h.
#ifndef DLL_PROCESS_DETACH
#define DLL_PROCESS_DETACH 0
#endif
#ifndef DLL_PROCESS_ATTACH
#define DLL_PROCESS_ATTACH 1
#endif
#ifndef DLL_THREAD_DETACH
#define DLL_THREAD_DETACH 3
#endif
#ifndef DLL_THREAD_ATTACH
#define DLL_THREAD_ATTACH 2
#endif

//#pragma comment(lib,"ode.lib")
//#pragma comment(lib,"xrEngine.lib")

extern "C" {
DLL_API DLL_Pure* __cdecl xrFactory_Create(CLASS_ID clsid)
{
	DLL_Pure* object = object_factory().client_object(clsid);
	if (!object)
	{
		string16 clsid_name;
		CLSID2TEXT(clsid, clsid_name);
		Msg("! xrFactory_Create: no client object for clsid '%s'", clsid_name);
		return (0);
	}
	object->CLS_ID = clsid;
	return (object);
}

DLL_API void __cdecl xrFactory_Destroy(DLL_Pure* O)
{
	xr_delete(O);
}
};

void CCC_RegisterCommands();
void setup_luabind_allocator();

//BOOL APIENTRY DllMain(HANDLE hModule, u32 ul_reason_for_call, LPVOID lpReserved)
BOOL DllMainXrGame(HANDLE hModule, u32 ul_reason_for_call, LPVOID lpReserved)
{
	switch (ul_reason_for_call)
	{
	case DLL_PROCESS_ATTACH:
		{
			Msg("~ DllMainXrGame ATTACH");
			// register console commands
			CCC_RegisterCommands();
			Msg("~ DllMainXrGame ATTACH done");
			// keyboard binding
			CCC_RegisterInput();

			setup_luabind_allocator();
#ifdef DEBUG
			g_profiler			= xr_new<CProfiler>();
#endif
			break;
		}

	case DLL_PROCESS_DETACH:
		{
			break;
		}
	}
	return (TRUE);
}
