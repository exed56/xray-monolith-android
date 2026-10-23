#pragma once

#include "UIStatic.h"

class CUIStatsIcon : public CUIStatic
{
	friend class CUIStatsPlayerList;
	friend class UITeamPanels;

public:
	CUIStatsIcon();
	void SetValue(LPCSTR str);


protected:
	enum DEF_TEX
	{
		RANK_0 = 0,
		RANK_1,
		RANK_2,
		RANK_3,
		RANK_4,
		RANK_5,
		ARTEFACT,
		DEATH,

		MAX_DEF_TEX
	};

	typedef struct
	{
		ui_shader sh;
		Frect rect;
	} TEX_INFO;


	static void InitTexInfo();
	static void FreeTexInfo();

	// XR_MONOLITH_PORT: массив нельзя держать в статической памяти.
	// ui_shader — это FactoryPtr<IUIShader>, а его конструктор вызывает
	// GEnv.RenderFactory->CreateUIShader(). GEnv.RenderFactory выставляет
	// модуль рендера в SetupEnv(), который запускается уже во время старта
	// движка, — то есть ПОЗЖЕ статической инициализации .so.
	// На Windows порядок загрузки DLL это скрывал (xrRender_R2.dll грузился
	// раньше xrEngine.dll), но в Android весь движок слит в один
	// libxrEngine.so, и конструктор 16 FactoryPtr падал в nullptr
	// (SIGSEGV прямо в System.loadLibrary("xrEngine")).
	// Поэтому выделяем массив по требованию — как в openxray-android.
	using tex_info_data = std::array<TEX_INFO[2], MAX_DEF_TEX>;

	inline static tex_info_data* m_tex_info{};
};
