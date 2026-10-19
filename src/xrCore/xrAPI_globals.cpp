// XR_MONOLITH_PORT: глобалы межслойного интерфейса.
//
// Раньше эти переменные определялись в Layers/xrAPI/xrAPI.cpp. На Windows это
// работало: xrAPI.dll экспортировал их, а остальные DLL импортировали.
//
// В ELF с -Wl,--no-undefined возникает цикл: xrRender опредеяет
// RenderFactoryImpl, на который ставит RenderFactory из xrAPI, а xrCDB и
// xrPhysics обращаются к Render. Если Render живёт в xrAPI (а он теперь часть
// xrRender), получаем xrRender -> xrCDB -> xrRender, и CMake отказывается
// строить цикл.
//
// Решение: определяем глобалы в xrCore — это базовый модуль, от которого
// зависят все остальные, цикла не возникает. RenderFactory остаётся в
// xrRender (он указывает на RenderFactoryImpl оттуда же).

#include "stdafx.h"
#pragma hdrstop

#include "../Include/xrAPI/xrAPI.h"

XRCORE_API IRender_interface* Render = nullptr;
XRCORE_API CDUInterface* DU = nullptr;
XRCORE_API xr_token* vid_mode_token = nullptr;
XRCORE_API IUIRender* UIRender = nullptr;
XRCORE_API IDebugRender* DRender = nullptr;
#ifndef _EDITOR
XRCORE_API CGameMtlLibrary* PGMLib = nullptr;
#endif
