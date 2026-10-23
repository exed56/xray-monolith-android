// EngineAPI.h: interface for the CEngineAPI class.
//
//****************************************************************************
// Support for extension DLLs
//****************************************************************************

#if !defined(AFX_ENGINEAPI_H__CF21372B_C8B8_4891_82FC_D872C84E1DD4__INCLUDED_)
#define AFX_ENGINEAPI_H__CF21372B_C8B8_4891_82FC_D872C84E1DD4__INCLUDED_
#pragma once

#include <array>

// Abstract 'Pure' class for DLL interface
class ENGINE_API DLL_Pure
{
public:
	CLASS_ID CLS_ID;

	DLL_Pure(void* params) { CLS_ID = 0; };
	DLL_Pure() { CLS_ID = 0; };
	virtual DLL_Pure* _construct() { return this; }

	virtual ~DLL_Pure()
	{
	};
};

// Class creation/destroying interface
extern "C" {
typedef DLL_API DLL_Pure* __cdecl Factory_Create(CLASS_ID CLS_ID);
typedef DLL_API void __cdecl Factory_Destroy(DLL_Pure* O);
};

// Tuning interface
extern "C" {
typedef void __cdecl VTPause(void);
typedef void __cdecl VTResume(void);
};

// XR_MONOLITH_PORT: интерфейс модуля рендера (из openxray-android).
// Нужен, потому что слой рендера не может быть прямой зависимостью xrEngine:
// инициализация идёт через виртуальный модуль, который регистрирует
// GEnv.Render/GEnv.RenderFactory/GEnv.UIRender.
class XR_NOVTABLE RendererModule
{
public:
    virtual ~RendererModule() = default;
    virtual const xr_vector<std::pair<pcstr, int>>& ObtainSupportedModes() = 0;
    virtual bool CheckGameRequirements() = 0;
    virtual void SetupEnv(pcstr mode) = 0;
    virtual void ClearEnv() = 0;
};

class ENGINE_API CEngineAPI
{
private:
	//HMODULE hGame;
	//HMODULE hRender;
	HMODULE hTuner;
public:
	BENCH_SEC_SCRAMBLEMEMBER1
	Factory_Create* pCreate;
	Factory_Destroy* pDestroy;
	BOOL tune_enabled;
	VTPause* tune_pause;
	VTResume* tune_resume;
	void Initialize();

#ifndef DEDICATED_SERVER
	void InitializeNotDedicated();
#endif // DEDICATED_SERVER

	void Destroy();

	void CreateRendererList();
	// XR_MONOLITH_PORT: вариант со списком модулей рендера (openxray).
	void CreateRendererList(const std::array<RendererModule*, 2>& modules);

	// XR_MONOLITH_PORT: инициализация GL-рендера через модуль (Android).
	void InitializeRendererModule();

	// XR_MONOLITH_PORT: выбор режима рендера и поднятие GEnv.
	// Модуль рендера выставляет GEnv.Render / GEnv.RenderFactory / GEnv.DU /
	// GEnv.UIRender. Без этого все FactoryPtr движка и любой вызов
	// GEnv.Render->... падают на nullptr.
	// mode — желаемый режим ("renderer_r2"); если модуль его не поддерживает,
	// берётся первый доступный.
	void SelectRenderer(pcstr mode);

	// XR_MONOLITH_PORT: текущий режим по значению консольной команды
	// "renderer" (nullptr, если команда ещё не выполнялась).
	pcstr CurrentRendererMode() const;

	CEngineAPI();
	~CEngineAPI();
};

#define NEW_INSTANCE(a) Engine.External.pCreate(a)
#define DEL_INSTANCE(a) { Engine.External.pDestroy(a); a=NULL; }

#endif // !defined(AFX_ENGINEAPI_H__CF21372B_C8B8_4891_82FC_D872C84E1DD4__INCLUDED_)
