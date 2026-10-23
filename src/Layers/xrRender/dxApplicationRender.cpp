#include "../../xrCore/stdafx.h"
#include "dxApplicationRender.h"

void dxApplicationRender::Copy(IApplicationRender& _in)
{
	*this = *((dxApplicationRender*)&_in);
}

// XR_MONOLITH_PORT: общий слой рендера не имеет шейдеров экрана загрузки.
void dxApplicationRender::LoadBegin() {}
void dxApplicationRender::destroy_loading_shaders() {}
void dxApplicationRender::setLevelLogo(LPCSTR /*pszLogoName*/) {}
void dxApplicationRender::load_draw_internal(CApplication& /*owner*/) {}
void dxApplicationRender::KillHW() {}
