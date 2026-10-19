#ifndef	xrApi_included
#define xrApi_included
#pragma once

#ifdef XRAPI_EXPORTS
#define XRAPI_API
//__declspec(dllexport)
#else
#define XRAPI_API
//__declspec(dllimport)
#endif

// XR_MONOLITH_PORT: глобальное окружение в стиле openxray.
//
// Файлы слоя устройства (xrEngine/device.cpp, Device_create.cpp, Device_mode.cpp
// и др.) перенесены в Android-порту из openxray-порта — это реализация на
// SDL2/GLES, а не D3D. Они обращаются к GEnv.Render и GEnv.isDedicatedServer.
// В monolith глобальные указатели объявлены раздельно (Render, DRender, DU,
// UIRender, RenderFactory), поэтому добавляем совместимый агрегат.
class IRender_device_render;

class XRAPI_API EngineGlobalEnvironment
{
public:
	// Устройство рендера (не высокоуровневый IRender_interface): именно у него
	// есть SetupStates/Create/GetDeviceState/SetCacheXform, которые вызывает
	// перенесённый слой устройства.
	IRender_device_render* Render = nullptr;
	IDebugRender* DRender = nullptr;
	CDUInterface* DU = nullptr;
	IUIRender* UIRender = nullptr;
	dxRenderFactory* RenderFactory = nullptr;

	// Отдельного выделенного сервера в Android-порту нет.
	bool isDedicatedServer = false;
};

extern XRAPI_API EngineGlobalEnvironment GEnv;


#ifndef _EDITOR
class IRender_interface;
extern XRAPI_API IRender_interface* Render;

class dxRenderFactory;
extern XRAPI_API dxRenderFactory* RenderFactory;

class CDUInterface;
extern XRAPI_API CDUInterface* DU;

struct xr_token;
extern XRAPI_API xr_token* vid_mode_token;

class IUIRender;
extern XRAPI_API IUIRender* UIRender;


#ifndef	_EDITOR
class CGameMtlLibrary;
extern XRAPI_API CGameMtlLibrary* PGMLib;
#endif

class IDebugRender;
extern XRAPI_API IDebugRender*	DRender;

#else
	class	CRender;
    extern ENGINE_API CRender*	Render;

   class IRenderFactory;
    extern ENGINE_API IRenderFactory*	RenderFactory;
#endif
/*
// This class is exported from the xrAPI.dll
class XRAPI_API CxrAPI {
public:
	CxrAPI(void);
	// TODO: add your methods here.
};

extern XRAPI_API int nxrAPI;

XRAPI_API int fnxrAPI(void);
*/

#endif	//	xrApi_included
