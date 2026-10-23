// EngineAPI.cpp: implementation of the CEngineAPI class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "EngineAPI.h"
// XR_MONOLITH_PORT: CConsole (глобальный Console->Execute) — для выбора
// режима рендера в SelectRenderer().
#include "XR_IOConsole.h"
#include "../xrCDB/xrXRC.h"
#include "./device.h"

// XR_MONOLITH_PORT: объявление функции модуля рендера продублировано здесь,
// чтобы не включать xrRender.h — он сам включает EngineAPI.h (цикл).
namespace xray { namespace render { namespace render_gl {
	RendererModule* GetRendererModule();
} } }


//#include "securom_api.h"

//#define STATIC_RENDERER_R1
//#define STATIC_RENDERER_R2
//#define STATIC_RENDERER_R3
//#define STATIC_RENDERER_R4

extern xr_token* vid_quality_token;

// XR_MONOLITH_PORT: какие пары «режим -> модуль» доступны.
// Заполняется в CreateRendererList(modules) — так же, как в openxray-android
// (там это xr_map renderModes в CEngineAPI).
namespace
{
struct s_render_mode_entry
{
	std::string mode;
	RendererModule* module;
};

xr_vector<s_render_mode_entry> g_render_modes;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

void __cdecl dummy(void)
{
};

// xrSound
// libogg_static.lib;libvorbis_static.lib;libvorbisfile_static.lib;OpenAL32.lib
// xrPhysics
// libvorbisfile_static.lib;libogg_static.lib;OpenAL32.lib
// xrNetServer
// Ws2_32.lib;dxerr.lib
// xrEngine
// vfw32.lib;libogg_static.lib;libtheora_static.lib
// xrRenderR4
// dxguid.lib;d3dx11.lib;D3DCompiler.lib;d3d11.lib;dxgi.lib;nvapi.lib;dxerr.lib;d3d10.lib
// xrRenderR3
// dxguid.lib;d3dcompiler.lib;d3d10.lib;d3dx10.lib;dxgi.lib;nvapi.lib
// xrRenderR2
// nvapi.lib
// xrRenderR1
// d3dx9.lib;nvapi.lib
// OpenAL32
// version.lib;winmm.lib

	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.

// XR_MONOLITH_PORT: на Android рендер подключается модулем (RendererModule),
// см. CEngineAPI::InitializeRendererModule(). Выбор R1..R4 — только для Windows.
#if !defined(XR_PLATFORM_ANDROID) && !defined(STATIC_RENDERER_R1) && !defined(STATIC_RENDERER_R2) && !defined(STATIC_RENDERER_R3) && !defined(STATIC_RENDERER_R4)
	#error Select one of the renderers R1, R2, R3, or R4
#endif

#ifdef STATIC_RENDERER_R1
#if defined(STATIC_RENDERER_R2) || defined(STATIC_RENDERER_R3) || defined(STATIC_RENDERER_R4)
		#error Only one of the renderers R1, R2, R3, and R4 can be selected at once
#endif
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
#endif
#ifdef STATIC_RENDERER_R2
#if defined(STATIC_RENDERER_R1) || defined(STATIC_RENDERER_R3) || defined(STATIC_RENDERER_R4)
		#error Only one of the renderers R1, R2, R3, and R4 can be selected at once
#endif
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
#endif
#ifdef STATIC_RENDERER_R3
#if defined(STATIC_RENDERER_R1) || defined(STATIC_RENDERER_R2) || defined(STATIC_RENDERER_R4)
		#error Only one of the renderers R1, R2, R3, and R4 can be selected at once
#endif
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
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
#endif
#ifdef STATIC_RENDERER_R4
#if  defined(STATIC_RENDERER_R1) || defined(STATIC_RENDERER_R2) || defined(STATIC_RENDERER_R3)
		#error Only one of the renderers R1, R2, R3, and R4 can be selected at once
#endif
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
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
#endif

CEngineAPI::CEngineAPI()
{
	//hGame = 0;
	//hRender = 0;
	hTuner = 0;
	pCreate = 0;
	pDestroy = 0;
	tune_pause = dummy;
	tune_resume = dummy;
}

CEngineAPI::~CEngineAPI()
{
	// destroy quality token here
	if (vid_quality_token)
	{
		xr_free(vid_quality_token);
		vid_quality_token = NULL;
	}
}

extern u32 renderer_value; //con cmd
ENGINE_API int g_current_renderer = 0;

ENGINE_API bool is_enough_address_space_available()
{
	return true; // we are on 64 bit, so it's always true
	//SYSTEM_INFO system_info;
	//    GetSystemInfo(&system_info);
	//    return (*(u32*)&system_info.lpMaximumApplicationAddress) > 0x90000000;
}

#ifndef DEDICATED_SERVER

extern BOOL DllMainXrRenderR1(HANDLE hModule, DWORD ul_reason_for_call, LPVOID lpReserved);
extern BOOL DllMainXrRenderR2(HANDLE hModule, DWORD ul_reason_for_call, LPVOID lpReserved);
extern BOOL DllMainXrRenderR3(HANDLE hModule, DWORD ul_reason_for_call, LPVOID lpReserved);
extern BOOL DllMainXrRenderR4(HANDLE hModule, DWORD ul_reason_for_call, LPVOID lpReserved);

#ifdef STATIC_RENDERER_R1
	#define DLL_MAIN_RENDERER DllMainXrRenderR1
#endif
#ifdef STATIC_RENDERER_R2
	#define DLL_MAIN_RENDERER DllMainXrRenderR2
#endif
#ifdef STATIC_RENDERER_R3
#define DLL_MAIN_RENDERER DllMainXrRenderR3
#endif
#ifdef STATIC_RENDERER_R4
	#define DLL_MAIN_RENDERER DllMainXrRenderR4
#endif

void CEngineAPI::InitializeNotDedicated()
{
	LPCSTR r2_name = "xrRender_R2.dll";
	LPCSTR r3_name = "xrRender_R3.dll";
	LPCSTR r4_name = "xrRender_R4.dll";
#ifdef STATIC_RENDERER_R4
	//if (psDeviceFlags.test(rsR4))
    {
        // try to initialize R4
		psDeviceFlags.set(rsR2, FALSE);
		psDeviceFlags.set(rsR3, FALSE);
		Log("Loading DLL:", r4_name);
		DllMainXrRenderR4(NULL, DLL_PROCESS_ATTACH, NULL);
        //hRender = LoadLibrary(r4_name);
	//if (0 == hRender)
	//{
	//    // try to load R1
	//    Msg("! ...Failed - incompatible hardware/pre-Vista OS.");
	//    psDeviceFlags.set(rsR2, TRUE);
        //}
		g_current_renderer = 0;
    }
#endif

#ifdef STATIC_RENDERER_R3
	//if (psDeviceFlags.test(rsR3))
	{
		// try to initialize R3
		psDeviceFlags.set(rsR2, FALSE);
		psDeviceFlags.set(rsR4, FALSE);
		Log("Loading DLL:", r3_name);
		DllMainXrRenderR3(NULL, DLL_PROCESS_ATTACH, NULL);
		//hRender = LoadLibrary(r3_name);
		//if (0 == hRender)
		//{
		//    // try to load R1
		//    Msg("! ...Failed - incompatible hardware/pre-Vista OS.");
		//    psDeviceFlags.set(rsR2, TRUE);
		//}
		//else
		g_current_renderer = 3;
	}
#endif

#ifdef STATIC_RENDERER_R2
	//if (psDeviceFlags.test(rsR2))
    {
        // try to initialize R2
        psDeviceFlags.set(rsR3, FALSE);
		psDeviceFlags.set(rsR4, FALSE);
		Log("Loading DLL:", r2_name);
		DllMainXrRenderR2(NULL, DLL_PROCESS_ATTACH, NULL);
		//hRender = LoadLibrary(r2_name);
	//if (0 == hRender)
	//{
	//    // try to load R1
	//    Msg("! ...Failed - incompatible hardware.");
	//}
        //else
            g_current_renderer = 2;
    }
#endif
}
#endif // DEDICATED_SERVER

extern BOOL DllMainXrGame(HANDLE hModule, u32 ul_reason_for_call, LPVOID lpReserved);

extern "C"
DLL_Pure* __cdecl xrFactory_Create(CLASS_ID clsid);
extern "C"
void __cdecl xrFactory_Destroy(DLL_Pure* O);


void CEngineAPI::Initialize(void)
{
#ifdef XR_PLATFORM_ANDROID
	// XR_MONOLITH_PORT: на Android рендера подключаем модулем (RendererModule):
	// слой рендера не может быть прямой зависимостью xrEngine, поэтому
	// инициализация идёт через объявленную в xrRender.h функцию.
	InitializeRendererModule();

	// игровой модуль собран в ту же библиотеку, но его DllMain всё равно должен
	// выполниться: там регистрируются консольные команды (в т.ч. main_menu) и
	// привязки клавиш. Без этого Console->Execute("main_menu on") ничего не делает.
	DllMainXrGame(NULL, 1 /* DLL_PROCESS_ATTACH */, NULL);
	Msg("~ CEngineAPI::Initialize after DllMainXrGame console=%p", Console);
	if (Console)
		Msg("~ CEngineAPI: console commands=%u main_menu=%d", (u32)Console->Commands.size(),
			(int)(Console->Commands.find("main_menu") != Console->Commands.end()));

	pCreate = xrFactory_Create;
	pDestroy = xrFactory_Destroy;
	R_ASSERT(pCreate);
	R_ASSERT(pDestroy);
	return;
#else
	//////////////////////////////////////////////////////////////////////////
	// render
	LPCSTR r1_name = "xrRender_R1.dll";

#ifndef DEDICATED_SERVER
	InitializeNotDedicated();
#endif // DEDICATED_SERVER

#ifdef STATIC_RENDERER_R1
	//if (0 == hRender)
    {
        // try to load R1
        psDeviceFlags.set(rsR4, FALSE);
        psDeviceFlags.set(rsR3, FALSE);
        psDeviceFlags.set(rsR2, FALSE);
        renderer_value = 0; //con cmd

        Log("Loading DLL:", r1_name);
		DllMainXrRenderR1(NULL, DLL_PROCESS_ATTACH, NULL);
		//hRender = LoadLibrary(r1_name);
	//if (0 == hRender) R_CHK(GetLastError());
        //R_ASSERT(hRender);
        g_current_renderer = 1;
    }
#endif

	Device.ConnectToRender();

	// game
	{
		LPCSTR g_name = "xrGame.dll";
		Log("Loading DLL:", g_name);
		//hGame = LoadLibrary(g_name);
		DllMainXrGame(NULL, DLL_PROCESS_ATTACH, NULL);
		//if (0 == hGame) R_CHK(GetLastError());
		//R_ASSERT2(hGame, "Game DLL raised exception during loading or there is no game DLL at all");
		//pCreate = (Factory_Create*)GetProcAddress(hGame, "xrFactory_Create");
		pCreate = xrFactory_Create;
		R_ASSERT(pCreate);
		//pDestroy = (Factory_Destroy*)GetProcAddress(hGame, "xrFactory_Destroy");
		pDestroy = xrFactory_Destroy;
		R_ASSERT(pDestroy);
	}

	//////////////////////////////////////////////////////////////////////////
	// vTune
	tune_enabled = FALSE;
	if (strstr(Core.Params, "-tune"))
	{
		LPCSTR g_name = "vTuneAPI.dll";
		Log("Loading DLL:", g_name);
		hTuner = LoadLibrary(g_name);
		if (0 == hTuner)
			R_CHK(GetLastError());
		R_ASSERT2(hTuner, "Intel vTune is not installed");
		tune_enabled = TRUE;
		tune_pause = (VTPause*)GetProcAddress(hTuner, "VTPause");
		R_ASSERT(tune_pause);
		tune_resume = (VTResume*)GetProcAddress(hTuner, "VTResume");
		R_ASSERT(tune_resume);
	}
#endif // #else (Windows-путь Initialize)
}

void CEngineAPI::Destroy(void)
{
#ifdef XR_PLATFORM_ANDROID
	// XR_MONOLITH_PORT: на Android модуль рендера очищается вместе с движком.
	DllMainXrGame(NULL, 0 /* DLL_PROCESS_DETACH */, NULL);
	pCreate = 0;
	pDestroy = 0;
	Engine.Event._destroy();
	XRC.r_clear_compact();
#else
	//if (hGame) { FreeLibrary(hGame); hGame = 0; }
	DllMainXrGame(NULL, DLL_PROCESS_DETACH, NULL);
	//if (hRender) { FreeLibrary(hRender); hRender = 0; }
	DLL_MAIN_RENDERER(NULL, DLL_PROCESS_DETACH, NULL);
	pCreate = 0;
	pDestroy = 0;
	Engine.Event._destroy();
	XRC.r_clear_compact();
#endif
}

extern "C" {
typedef bool __cdecl SupportsAdvancedRenderingREF(void);
typedef bool /*_declspec(dllexport)*/ SupportsDX10RenderingREF();
typedef bool /*_declspec(dllexport)*/ SupportsDX11RenderingREF();
};

extern "C" {
#ifdef STATIC_RENDERER_R2
	bool /*_declspec(dllexport)*/ SupportsAdvancedRendering();
#endif
#ifdef STATIC_RENDERER_R3
bool /*_declspec(dllexport)*/ SupportsDX10Rendering();

#endif
#ifdef STATIC_RENDERER_R4
	bool /*_declspec(dllexport)*/ SupportsDX11Rendering();
#endif
};

void CEngineAPI::CreateRendererList()
{
#ifdef DEDICATED_SERVER

    vid_quality_token = xr_alloc<xr_token>(2);

    vid_quality_token[0].id = 0;
    vid_quality_token[0].name = xr_strdup("renderer_r1");

    vid_quality_token[1].id = -1;
    vid_quality_token[1].name = NULL;

#else
	// TODO: ask renderers if they are supported!
	if (vid_quality_token != NULL) return;
	bool bSupports_r2 = false;
	bool bSupports_r2_5 = false;
	bool bSupports_r3 = false;
	bool bSupports_r4 = false;

	LPCSTR r2_name = "xrRender_R2.dll";
	LPCSTR r3_name = "xrRender_R3.dll";
	LPCSTR r4_name = "xrRender_R4.dll";

	if (strstr(Core.Params, "-perfhud_hack"))
	{
		bSupports_r2 = true;
		bSupports_r2_5 = true;
		bSupports_r3 = true;
		bSupports_r4 = true;
	}
	else
	{
#ifdef STATIC_RENDERER_R2
		// try to initialize R2
        Log("Loading DLL:", r2_name);
        //hRender = LoadLibrary(r2_name);
		DllMainXrRenderR2(NULL, DLL_PROCESS_ATTACH, NULL);
        //if (hRender)
        {
            bSupports_r2 = true;
            //SupportsAdvancedRenderingREF* test_rendering = (SupportsAdvancedRenderingREF*)GetProcAddress(hRender, "SupportsAdvancedRendering");
            SupportsAdvancedRenderingREF* test_rendering = SupportsAdvancedRendering;
            R_ASSERT(test_rendering);
            bSupports_r2_5 = test_rendering();
            //FreeLibrary(hRender);
        }
#endif

#ifdef STATIC_RENDERER_R3
		// try to initialize R3
		Log("Loading DLL:", r3_name);
		// Hide "d3d10.dll not found" message box for XP
		SetErrorMode(SEM_FAILCRITICALERRORS);
		//hRender = LoadLibrary(r3_name);
		DllMainXrRenderR3(NULL, DLL_PROCESS_ATTACH, NULL);
		// Restore error handling
		SetErrorMode(0);
		//if (hRender)
		{
			//SupportsDX10RenderingREF* test_dx10_rendering = (SupportsDX10RenderingREF*)GetProcAddress(hRender, "SupportsDX10Rendering");
			SupportsDX10RenderingREF* test_dx10_rendering = SupportsDX10Rendering;
			R_ASSERT(test_dx10_rendering);
			bSupports_r3 = test_dx10_rendering();
			//FreeLibrary(hRender);
		}
#endif

#ifdef STATIC_RENDERER_R4
		// try to initialize R4
        Log("Loading DLL:", r4_name);
        // Hide "d3d10.dll not found" message box for XP
        SetErrorMode(SEM_FAILCRITICALERRORS);
        //hRender = LoadLibrary(r4_name);
		DllMainXrRenderR4(NULL, DLL_PROCESS_ATTACH, NULL);
        // Restore error handling
        SetErrorMode(0);
        //if (hRender)
        {
            //SupportsDX11RenderingREF* test_dx11_rendering = (SupportsDX11RenderingREF*)GetProcAddress(hRender, "SupportsDX11Rendering");
            SupportsDX11RenderingREF* test_dx11_rendering = SupportsDX11Rendering;
            R_ASSERT(test_dx11_rendering);
            bSupports_r4 = test_dx11_rendering();
            //FreeLibrary(hRender);
        }
#endif
	}

	//hRender = 0;
	bool proceed = true;
	xr_vector<LPCSTR> _tmp;
#ifdef STATIC_RENDERER_R1
	_tmp.push_back("renderer_r1");
#endif
#ifdef STATIC_RENDERER_R2
	if (proceed &= bSupports_r2, proceed)
    {
        _tmp.push_back("renderer_r2a");
        _tmp.push_back("renderer_r2");
    }
    if (proceed &= bSupports_r2_5, proceed)
        _tmp.push_back("renderer_r2.5");
#endif
#ifdef STATIC_RENDERER_R3
	if (proceed &= bSupports_r3, proceed)
		_tmp.push_back("renderer_r3");
#endif
#ifdef STATIC_RENDERER_R4
	if (proceed &= bSupports_r4, proceed)
        _tmp.push_back("renderer_r4");
#endif

	R_ASSERT2(_tmp.size() != 0, "No valid renderer found, please use a render system that's supported by your PC");

	u32 _cnt = _tmp.size() + 1;
	vid_quality_token = xr_alloc<xr_token>(_cnt);

	vid_quality_token[_cnt - 1].id = -1;
	vid_quality_token[_cnt - 1].name = NULL;

	//#ifdef DEBUG
	Msg("Available render modes[%d]:", _tmp.size());
	//#endif // DEBUG
	for (u32 i = 0; i < _tmp.size(); ++i)
	{
		vid_quality_token[i].id = i;
		vid_quality_token[i].name = _tmp[i];
		//#ifdef DEBUG
		Msg("[%s]", _tmp[i]);
		//#endif // DEBUG
	}
#endif //#ifndef DEDICATED_SERVER
}

// XR_MONOLITH_PORT: список режимов рендера через модули (openxray-android).
// На Windows монолит перечисляет R1..R4 статически, на Android единственный
// бэкенд — GL, и он сообщает свои режимы сам.
// XR_MONOLITH_PORT: инициализация рендера на Android. Слой рендера не может
// быть прямой зависимостью xrEngine (иначе получается цикл), поэтому он
// отдаёт модуль через функцию GetRendererModule(), объявленную в xrRender.h.
void CEngineAPI::InitializeRendererModule()
{
	RendererModule* gl_module = nullptr;
	{
		// Внешний модуль рендера (libxrEngine.so собирает их в одну
		// библиотеку, поэтому символ доступен напрямую).
		gl_module = xray::render::render_gl::GetRendererModule();
	}

	if (!gl_module)
	{
		Msg("! renderer module (GL) is not available — using default mode");
		std::array<RendererModule*, 2> modules = {nullptr, nullptr};
		CreateRendererList(modules);
		return;
	}

	std::array<RendererModule*, 2> modules = {gl_module, nullptr};
	CreateRendererList(modules);
}

void CEngineAPI::CreateRendererList(const std::array<RendererModule*, 2>& modules)
{
	if (vid_quality_token != NULL)
		return;

	xr_vector<LPCSTR> modes;
	for (const auto& module : modules)
	{
		if (!module)
			continue;
		const auto& supported = module->ObtainSupportedModes();
		for (const auto& mode : supported)
		{
			if (!mode.first)
				continue;
			modes.push_back(xr_strdup(mode.first));
			// XR_MONOLITH_PORT: запоминаем, какой модуль обслуживает режим —
			// этим же воспользуется SelectRenderer().
			s_render_mode_entry entry;
			entry.mode = mode.first;
			entry.module = module;
			g_render_modes.push_back(entry);
		}
	}

	if (modes.empty())
	{
		// Ни один модуль не ответил — добавляем штатный режим GL, чтобы
		// движок мог продолжить работу.
		modes.push_back(xr_strdup("renderer_rgl"));
	}

	u32 _cnt = modes.size() + 1;
	vid_quality_token = xr_alloc<xr_token>(_cnt);

	vid_quality_token[_cnt - 1].id = -1;
	vid_quality_token[_cnt - 1].name = NULL;

	Msg("Available render modes[%d]:", modes.size());
	for (u32 i = 0; i < modes.size(); ++i)
	{
		vid_quality_token[i].id = i;
		vid_quality_token[i].name = modes[i];
		Msg("[%s]", modes[i]);
	}
}

// XR_MONOLITH_PORT: текущий режим по значению консольной команды "renderer".
pcstr CEngineAPI::CurrentRendererMode() const
{
	if (!vid_quality_token)
		return nullptr;

	extern u32 renderer_value; // con cmd (xr_ioc_cmd.cpp)
	for (int i = 0; vid_quality_token[i].name; i++)
		if ((u32)i == renderer_value)
			return vid_quality_token[i].name;

	return nullptr;
}

// XR_MONOLITH_PORT: выбор режима рендера и поднятие GEnv.
//
// В монолите (Windows) это делал DllMainXrRenderR2 при загрузке DLL рендера:
// он выставлял GEnv.Render / GEnv.RenderFactory / GEnv.DU / GEnv.UIRender.
// В Android весь движок слит в один .so, DLL рендера нет, а модуль
// RendererModule так и не вызывался — из-за этого GEnv оставался пустым,
// а любой FactoryPtr падал на nullptr.
//
// Здесь повторяем логику openxray-android (CEngineAPI::SelectRenderer):
// выбираем режим, ставим его консольной командой (она обновит renderer_value
// и флаги psDeviceFlags — по ним игровой код понимает, какой рендер активен)
// и просим модуль поднять GEnv.
void CEngineAPI::SelectRenderer(pcstr mode)
{
	RendererModule* gl_module = xray::render::render_gl::GetRendererModule();
	if (!gl_module)
	{
		Msg("! renderer module (GL) is not available — GEnv.Render stays empty");
		return;
	}

	// Ищем модуль, который поддерживает желаемый режим.
	RendererModule* selected = nullptr;
	std::string selected_mode;

	for (const auto& entry : g_render_modes)
	{
		if (mode && entry.mode == mode)
		{
			selected = entry.module;
			selected_mode = entry.mode;
			break;
		}
		if (!selected)
		{
			// Запоминаем первый доступный режим как запасной вариант.
			selected = entry.module;
			selected_mode = entry.mode;
		}
	}

	if (!selected)
	{
		// Список режимов пуст (модуль не ответил) — берём его собственный
		// первый режим, иначе — штатный renderer_r2 (монолит/Anomaly — R2).
		const auto& supported = gl_module->ObtainSupportedModes();
		if (!supported.empty() && supported[0].first)
			selected_mode = supported[0].first;
		else
			selected_mode = "renderer_r2";
		selected = gl_module;
	}

	// Консольная команда "renderer" обновит renderer_value и psDeviceFlags
	// (rsR2/rsR3/rsR4) — по ним игровой код понимает, какой рендер активен.
	std::string cmd = "renderer ";
	cmd += selected_mode;
	Console->Execute(cmd.c_str());

	// Модуль выставляет GEnv.Render / GEnv.RenderFactory / GEnv.DU / GEnv.UIRender.
	selected->SetupEnv(selected_mode.c_str());

	Msg("* [x-ray]: renderer: %s", selected_mode.c_str());
}
