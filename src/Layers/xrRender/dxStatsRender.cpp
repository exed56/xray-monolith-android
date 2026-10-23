#include "../../xrCore/stdafx.h"
#include "dxStatsRender.h"
#include "../../xrEngine/GameFont.h"

void dxStatsRender::Copy(IStatsRender& _in)
{
	*this = *((dxStatsRender*)&_in);
}

// XR_MONOLITH_PORT: статистика рендера в общем слое недоступна (RCache —
// часть R2), поэтому выводится пусто. На Android статистика включается
// консольной командой, и пустой вывод не мешает.
void dxStatsRender::OutData1(CGameFont& /*F*/) {}
void dxStatsRender::OutData2(CGameFont& /*F*/) {}
void dxStatsRender::OutData3(CGameFont& /*F*/) {}
void dxStatsRender::OutData4(CGameFont& /*F*/) {}
void dxStatsRender::GuardVerts(CGameFont& /*F*/) {}
void dxStatsRender::GuardDrawCalls(CGameFont& /*F*/) {}
void dxStatsRender::SetDrawParams(IRenderDeviceRender* /*pRender*/) {}
