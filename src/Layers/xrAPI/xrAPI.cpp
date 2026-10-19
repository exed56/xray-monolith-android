// xrAPI.cpp : Defines the entry point for the DLL application.
//

#include "stdafx.h"
#include "../../Include/xrAPI/xrAPI.h"

#include "../xrRender/dxRenderFactory.h"

extern dxRenderFactory RenderFactoryImpl;

// XR_MONOLITH_PORT: Render/DU/vid_mode_token/UIRender/PGMLib/DRender перенесены
// в xrCore (xrCore/xrAPI_globals.cpp) — иначе xrRender и xrCDB образуют
// циклическую зависимость, которую нельзя слинковать с --no-undefined.
// RenderFactory остаётся здесь: он указывает на RenderFactoryImpl из xrRender.
XRAPI_API dxRenderFactory* RenderFactory = &RenderFactoryImpl;

/*
// This is an example of an exported variable
XRAPI_API int nxrAPI=0;

// This is an example of an exported function.
XRAPI_API int fnxrAPI(void)
{
	return 42;
}

// This is the constructor of a class that has been exported.
// see xrAPI.h for the class definition
CxrAPI::CxrAPI()
{
	return;
}
*/
