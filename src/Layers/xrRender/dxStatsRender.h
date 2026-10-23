#ifndef	dxStatsRender_included
#define	dxStatsRender_included
#pragma once

#include "../../Include/xrRender/StatsRender.h"
#include "../../xrEngine/GameFont.h"

// XR_MONOLITH_PORT: реализация в общем слое рендера. Исходный вариант
// (R2) печатал данные RCache, которых в общем слое нет, поэтому здесь
// выводится только то, что доступно.
class dxStatsRender : public IStatsRender
{
public:
	virtual void Copy(IStatsRender& _in);

	virtual void OutData1(CGameFont& F);
	virtual void OutData2(CGameFont& F);
	virtual void OutData3(CGameFont& F);
	virtual void OutData4(CGameFont& F);
	virtual void GuardVerts(CGameFont& F);
	virtual void GuardDrawCalls(CGameFont& F);
	virtual void SetDrawParams(IRenderDeviceRender* pRender);
private:
};

#endif	//	dxStatsRender_included
