// XR_MONOLITH_PORT: глобалы межслойного интерфейса.
//
// Раньше эти переменные определялись в Layers/xrAPI/xrAPI.cpp. На Windows это
// работало: xrAPI.dll экспортировал их, а остальные DLL импортировали.
//
// В ELF с -Wl,--no-undefined возникал цикл: xrRender определяет
// RenderFactoryImpl, на который ставит RenderFactory из xrAPI, а xrCDB и
// xrPhysics обращаются к Render. Если Render живёт в xrAPI (а он теперь часть
// xrRender), получаем xrRender -> xrCDB -> xrRender, и CMake отказывается
// строить цикл.
//
// Решение: глобальное окружение GEnv определяется здесь, в xrCore — базовом
// модуле, от которого зависят все остальные, цикла не возникает. Сами
// указатели ставит GL-рендерер (src/Layers/xrRenderPC_GL/xrRender_GL.cpp):
// GEnv.Render = &RImplementation; GEnv.RenderFactory = &RenderFactoryImpl; ...

#include "stdafx.h"
#pragma hdrstop

#include "../Include/xrAPI/xrAPI.h"

XRCORE_API EngineGlobalEnvironment GEnv;

XRCORE_API xr_map<u32, xr_vector<xr_token>> vid_mode_token;
#ifndef _EDITOR
XRCORE_API CGameMtlLibrary* PGMLib = nullptr;
#endif

// XR_MONOLITH_PORT: глобальные указатели-алиасы (монолитный синтаксис
// Render->...). Ссылка привязывается к постоянному адресу поля GEnv.
XRAPI_API IRender*& Render = GEnv.Render;
XRAPI_API IDebugRender*& DRender = GEnv.DRender;
XRAPI_API CDUInterface*& DU = GEnv.DU;
XRAPI_API IUIRender*& UIRender = GEnv.UIRender;
XRAPI_API IRenderFactory*& RenderFactory = GEnv.RenderFactory;
