#ifndef	xrApi_included
#define	xrApi_included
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
// Слой рендера перенесён из openxray-android, и он обращается к глобалам
// через GEnv (см. openxray-android/src/Include/xrAPI/xrAPI.h). В исходном
// monolith эти указатели были объявлены раздельно (Render, DRender, DU,
// UIRender, RenderFactory), причём Render вообще нигде не инициализировался:
// на Windows его ставил D3D-рендерер (xrRenderPC_R1/R2/R4), а на Android
// роль рендерера играет GL-бэкенд, который ставит GEnv.
//
// Поэтому здесь оставлен только GEnv, а старые имена — его алиасы.
class IRender;
class IRenderFactory;
class IDebugRender;
class CDUInterface;
struct xr_token;
class IUIRender;
class CGameMtlLibrary;

class XRAPI_API EngineGlobalEnvironment
{
public:
	IRender* Render = nullptr;
	IDebugRender* DRender = nullptr;
	CDUInterface* DU = nullptr;
	IUIRender* UIRender = nullptr;
	IRenderFactory* RenderFactory = nullptr;

	// Отдельного выделенного сервера в Android-порту нет.
	bool isDedicatedServer = false;
};

extern XRAPI_API EngineGlobalEnvironment GEnv;

// Алиасы для кода, который раньше пользовался отдельными глобалами.
// Определены как inline-функции, возвращающие поле GEnv: так обращение
// остаётся синтаксически прежним (GEnv.Render->...), но значение всегда
// актуально. Отдельных переменных-дублей нет — они рассинхронизировались бы.
// XR_MONOLITH_PORT: в монолите это глобальные указатели (объектный синтаксис
// Render->...), а не inline-функции. Здесь — ссылки на поля GEnv: значение
// всегда актуально, синтаксис совпадает с монолитным.
extern XRAPI_API IRender*& Render;
extern XRAPI_API IDebugRender*& DRender;
extern XRAPI_API CDUInterface*& DU;
extern XRAPI_API IUIRender*& UIRender;
extern XRAPI_API IRenderFactory*& RenderFactory;

#ifndef _EDITOR
extern XRAPI_API CGameMtlLibrary* PGMLib;
#endif


#endif	//	xrApi_included
