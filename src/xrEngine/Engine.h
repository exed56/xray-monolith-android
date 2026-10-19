// Engine.h: interface for the CEngine class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_ENGINE_H__22802DD7_D7EB_4234_9781_E237657471AC__INCLUDED_)
#define AFX_ENGINE_H__22802DD7_D7EB_4234_9781_E237657471AC__INCLUDED_
#pragma once

#include "EngineAPI.h"
#include "EventAPI.h"
#include "../xrCPU_Pipe/xrCPU_Pipe.h"
#include "xrSheduler.h"

// XR_MONOLITH_PORT: количество контекстов рендера. В openxray эти макросы
// живут в xrEngine/Engine.h, слой рендера на них ссылается.
#define R__NUM_SUN_CASCADES         (3u) // csm/s.ligts
#define R__NUM_AUX_CONTEXTS         (1u) // rain/s.lights
#define R__NUM_PARALLEL_CONTEXTS    (R__NUM_SUN_CASCADES + R__NUM_AUX_CONTEXTS)
#define R__NUM_CONTEXTS             (R__NUM_PARALLEL_CONTEXTS + 1/* imm */)


class ENGINE_API CEngine
{
	HMODULE hPSGP;
public:
	BENCH_SEC_SCRAMBLEMEMBER1
	// DLL api stuff
	CEngineAPI External;
	CEventAPI Event;
	CSheduler Sheduler;

	void Initialize();
	void Destroy();

	CEngine();
	~CEngine();
};

ENGINE_API extern xrDispatchTable PSGP;
ENGINE_API extern CEngine Engine;

#endif // !defined(AFX_ENGINE_H__22802DD7_D7EB_4234_9781_E237657471AC__INCLUDED_)
