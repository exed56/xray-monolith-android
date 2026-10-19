#ifndef dxRenderFactory_included
#define dxRenderFactory_included
#pragma once

#include "../../Include/xrRender/RenderFactory.h"

// XR_MONOLITH_PORT: xrRender на Windows собирался с precompiled header
// редактора, откуда приезжали игровые типы (ref_sound, CGameFont, Device,
// CObject). В Android-порту редактора нет, поэтому подключаем явно.
#include "../../xrSound/Sound.h"
#include "../../xrEngine/GameFont.h"
#include "../../xrEngine/device.h"
#include "../../xrEngine/xr_object.h"


#define RENDER_FACTORY_DECLARE(Class) \
	/*virtual*/ I##Class* Create##Class(); \
	/*virtual*/ void Destroy##Class(I##Class *pObject);

class dxRenderFactory /* : public IRenderFactory */
{
public:
#ifndef _EDITOR
	RENDER_FACTORY_DECLARE(UISequenceVideoItem)
	RENDER_FACTORY_DECLARE(UIShader)
	RENDER_FACTORY_DECLARE(StatGraphRender)
	RENDER_FACTORY_DECLARE(ConsoleRender)
	RENDER_FACTORY_DECLARE(RenderDeviceRender)
#	ifdef DEBUG
		RENDER_FACTORY_DECLARE(ObjectSpaceRender)
#	endif // DEBUG
	RENDER_FACTORY_DECLARE(ApplicationRender)
	RENDER_FACTORY_DECLARE(WallMarkArray)
	RENDER_FACTORY_DECLARE(StatsRender)
#endif // _EDITOR

#ifndef _EDITOR
	RENDER_FACTORY_DECLARE(FlareRender)
	RENDER_FACTORY_DECLARE(ThunderboltRender)
	RENDER_FACTORY_DECLARE(ThunderboltDescRender)
	RENDER_FACTORY_DECLARE(RainRender)
	RENDER_FACTORY_DECLARE(LensFlareRender)
	RENDER_FACTORY_DECLARE(ImGuiRender)
	RENDER_FACTORY_DECLARE(EnvironmentRender)
	RENDER_FACTORY_DECLARE(EnvDescriptorMixerRender)
	RENDER_FACTORY_DECLARE(EnvDescriptorRender)
#endif
	RENDER_FACTORY_DECLARE(FontRender)
};

extern dxRenderFactory RenderFactoryImpl;

#endif	//	RenderFactory_included

// XR_MONOLITH_PORT: инстанциации FactoryPtr перенесены сюда из
// Include/xrRender/FactoryPtr.h. Там макрос раскрывался до того, как
// определён класс dxRenderFactory (из-за цикла включений
// FactoryPtr.h -> dxRenderFactory.h -> xr_object.h -> Render.h ->
// FactoryPtr.h), и обращение к RenderFactoryImpl было к неполному типу.
#ifndef _EDITOR
// XR_MONOLITH_PORT: инстанциации перенесены в dxRenderFactory.h. Здесь они
// раскрывались слишком рано: dxRenderFactory.h включает xr_object.h ->
// IRenderable.h -> Render.h -> FactoryPtr.h, и на тот момент класс
// dxRenderFactory ещё не был определён, а макросу нужен RenderFactoryImpl.
FACTORY_PTR_INSTANCIATE(UISequenceVideoItem)
FACTORY_PTR_INSTANCIATE(UIShader)
FACTORY_PTR_INSTANCIATE(StatGraphRender)
FACTORY_PTR_INSTANCIATE(ConsoleRender)
FACTORY_PTR_INSTANCIATE(RenderDeviceRender)
#	ifdef DEBUG
		FACTORY_PTR_INSTANCIATE(ObjectSpaceRender)
#	endif // DEBUG
FACTORY_PTR_INSTANCIATE(ApplicationRender)
FACTORY_PTR_INSTANCIATE(WallMarkArray)
FACTORY_PTR_INSTANCIATE(StatsRender);
#endif // _EDITOR

#ifndef _EDITOR
FACTORY_PTR_INSTANCIATE(FlareRender)
FACTORY_PTR_INSTANCIATE(ThunderboltRender)
FACTORY_PTR_INSTANCIATE(ThunderboltDescRender)
FACTORY_PTR_INSTANCIATE(LensFlareRender)
FACTORY_PTR_INSTANCIATE(ImGuiRender)
FACTORY_PTR_INSTANCIATE(RainRender)
FACTORY_PTR_INSTANCIATE(EnvironmentRender)
FACTORY_PTR_INSTANCIATE(EnvDescriptorRender)
FACTORY_PTR_INSTANCIATE(EnvDescriptorMixerRender)
#endif // _EDITOR
FACTORY_PTR_INSTANCIATE(FontRender)
/*
void FactoryPtr<IStatsRender>::CreateObject(void)
{
	m_pObject = RenderFactory->CreateStatsRender();
}

void FactoryPtr<IStatsRender>::DestroyObject(void)
{
	RenderFactory->DestroyStatsRender(m_pObject);
	m_pObject = NULL;
}
*/


