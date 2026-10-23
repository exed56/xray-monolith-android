#ifndef dxApplicationRender_included
#define dxApplicationRender_included
#pragma once

#include "../../Include/xrRender/ApplicationRender.h"
#include "../../xrEngine/x_ray.h"

// XR_MONOLITH_PORT: реализация в общем слое рендера. Исходный вариант
// (R2) рисовал логотип уровня и прогресс загрузки своими шейдерами; в
// общем слое таких шейдеров нет, поэтому здесь — заглушки.
class dxApplicationRender : public IApplicationRender
{
public:
	virtual void Copy(IApplicationRender& _in);

	virtual void LoadBegin();
	virtual void destroy_loading_shaders();
	virtual void setLevelLogo(LPCSTR pszLogoName);
	virtual void load_draw_internal(CApplication& owner);
	virtual void KillHW();
private:
};

#endif	//	ApplicationRender_included
