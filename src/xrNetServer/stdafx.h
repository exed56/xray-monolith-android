// stdafx.h : include file for standard system include files,
//  or project specific include files that are used frequently, but
//      are changed infrequently
//
// Third generation by Oles.

#ifndef stdafxH
#define stdafxH

#pragma once

#include "../xrCore/xrCore.h"

#pragma warning(push)
#pragma warning(disable:4995)
#include <DPlay/dplay8.h>
#pragma warning(pop)

#include "NET_Shared.h"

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


#define _RELEASE(x)			{ if(x) { (x)->Release();       (x)=NULL; } }
#define _SHOW_REF(msg, x)   { if(x) { x->AddRef(); Log(msg,u32(x->Release()));}}

#endif //stdafxH
