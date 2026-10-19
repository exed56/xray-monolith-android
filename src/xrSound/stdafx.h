// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//
#ifndef stdafxH
#define stdafxH
#pragma once

#include "../xrCore/xrCore.h"

// XR_MONOLITH_PORT: mmsystem.h/mmreg.h — Windows Multimedia. Звуковой слой
// monolith работает через OpenAL, а WAVEFORMATEX (единственное, что оттуда
// нужно) описан в нашем платформенном слое.
#if defined(XR_PLATFORM_WINDOWS)
#define MMNOSOUND
#define MMNOMIDI
#define MMNOAUX
#define MMNOMIXER
#define MMNOJOY
#include <mmsystem.h>

#define NOMMIDS
#define NONEWRIFF
#define NOJPEGDIB
#define NONEWIC
#define NOBITMAP
#include <mmreg.h>
#endif

#include <vorbis/codec.h>
#include <vorbis/vorbisfile.h>

#include "../xrCDB/xrCDB.h"
#include "Sound.h"

#define ENGINE_API

#include "../xrCore/xr_resource.h"
#include "../xrCore/profiler.h"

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


#ifdef _EDITOR
# 	include "ETools.h"
#endif

#endif
