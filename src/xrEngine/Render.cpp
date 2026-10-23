#include "stdafx.h"
#include "Render.h"

IRender::~IRender()
{
};

//ENGINE_API IRender* Render = NULL;

// resources
IRender_Light::~IRender_Light()
{
	// XR_MONOLITH_PORT: рендер уже может быть уничтожен (ClearEnv() обнуляет
	// GEnv.Render, а статические объекты вроде RImplementation уничтожаются
	// позже, при exit()). Без проверки это давало SIGSEGV в деструкторе при
	// завершении процесса и маскировало исходную фатальную ошибку.
	if (::GEnv.Render)
		::GEnv.Render->light_destroy(this);
}

IRender_Glow::~IRender_Glow()
{
	if (::GEnv.Render)
		::GEnv.Render->glow_destroy(this);
}
