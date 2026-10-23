#include "../StdAfx.h"
#include "UIStatsIcon.h"
#include "UITextureMaster.h"
#include "UIInventoryUtilities.h"

#include "../../Include/xrRender/UIShader.h"
// XR_MONOLITH_PORT: GEnv.RenderFactory — фабрика рендера (проверяется перед
// созданием FactoryPtr<IUIShader>).
#include "../../Include/xrAPI/xrAPI.h"
#include "../../xrCore/xr_ini.h"

CUIStatsIcon::CUIStatsIcon()
{
	SetStretchTexture(true);
	InitTexInfo();
}

void CUIStatsIcon::InitTexInfo()
{
	// XR_MONOLITH_PORT: массив создаётся лениво (см. UIStatsIcon.h) —
	// в статической памяти FactoryPtr нельзя: GEnv.RenderFactory на тот
	// момент ещё не установлен.
	if (m_tex_info)
		return;

	// Конструктор FactoryPtr<IUIShader> обращается к фабрике рендера.
	// Если рендер ещё не поднят — не создаём массив: следующий вызов
	// InitTexInfo() повторит попытку.
	if (!GEnv.RenderFactory)
	{
		Msg("* CUIStatsIcon: renderer is not ready, textures will be initialized later");
		return;
	}

	m_tex_info = xr_new<tex_info_data>();

	// ranks
	string128 rank_tex;
	for (int i = RANK_0; i <= RANK_4; i++)
	{
		xr_sprintf(rank_tex, "ui_hud_status_green_0%d", i + 1);
		CUITextureMaster::GetTextureShader(rank_tex, (*m_tex_info)[i][0].sh);
		(*m_tex_info)[i][0].rect = CUITextureMaster::GetTextureRect(rank_tex);

		xr_sprintf(rank_tex, "ui_hud_status_blue_0%d", i + 1);
		CUITextureMaster::GetTextureShader(rank_tex, (*m_tex_info)[i][1].sh);
		(*m_tex_info)[i][1].rect = CUITextureMaster::GetTextureRect(rank_tex);
	}

	// artefact
	LPCSTR artefact_name = pSettings->r_string("artefacthunt_gamedata", "artefact");
	float fGridWidth = pSettings->r_float(artefact_name, "inv_grid_width");
	float fGridHeight = pSettings->r_float(artefact_name, "inv_grid_height");
	float fXPos = pSettings->r_float(artefact_name, "inv_grid_x");
	float fYPos = pSettings->r_float(artefact_name, "inv_grid_y");

	if (pSettings->line_exist(artefact_name, "icons_texture"))
	{
		LPCSTR icons_texture = pSettings->r_string(artefact_name, "icons_texture");
		(*m_tex_info)[ARTEFACT][0].sh = InventoryUtilities::GetCustomIconTextureShader(icons_texture);
	}
	else
		(*m_tex_info)[ARTEFACT][0].sh = InventoryUtilities::GetEquipmentIconsShader();

	(*m_tex_info)[ARTEFACT][0].rect.set(
		fXPos * INV_GRID_WIDTH,
		fYPos * INV_GRID_HEIGHT,
		fXPos * INV_GRID_WIDTH + fGridWidth * INV_GRID_WIDTH,
		fYPos * INV_GRID_HEIGHT + fGridHeight * INV_GRID_HEIGHT);

	(*m_tex_info)[ARTEFACT][1] = (*m_tex_info)[ARTEFACT][0];

	// death
	(*m_tex_info)[DEATH][0].sh->create("hud\\default", "ui\\ui_mp_icon_kill");
	(*m_tex_info)[DEATH][1] = (*m_tex_info)[DEATH][0];
	(*m_tex_info)[DEATH][0].rect.x1 = 32;
	(*m_tex_info)[DEATH][0].rect.y1 = 202;
	(*m_tex_info)[DEATH][0].rect.x2 = (*m_tex_info)[DEATH][0].rect.x1 + 30;
	(*m_tex_info)[DEATH][0].rect.y2 = (*m_tex_info)[DEATH][0].rect.y1 + 30;
}

void CUIStatsIcon::FreeTexInfo()
{
	// XR_MONOLITH_PORT: массив теперь выделяется динамически (см. UIStatsIcon.h),
	// поэтому его надо освободить. Само освобождение шейдеров оставлено
	// закомментированным, как и было в оригинале монолита.
	if (m_tex_info)
	{
		xr_delete(m_tex_info);
		m_tex_info = nullptr;
	}
}

void CUIStatsIcon::SetValue(LPCSTR str)
{
	if (0 == str[0])
	{
		SetVisible(false);
		return;
	}
	else
		SetVisible(true);

	// XR_MONOLITH_PORT: если массив не создан (например, рендер был не готов
	// в момент конструирования), пробуем создать его сейчас.
	if (!m_tex_info)
	{
		InitTexInfo();
		if (!m_tex_info)
			return;
	}

	if (strstr(str, "status"))
	{
		int team = 1;
		if (strstr(str, "green"))
			team = 0;

		int rank = atoi(strstr(str, "0")) - 1;

		SetShader((*m_tex_info)[rank][team].sh);
		SetTextureRect((*m_tex_info)[rank][team].rect);
	}
	else if (0 == xr_strcmp(str, "death"))
	{
		SetShader((*m_tex_info)[DEATH][0].sh);
		SetTextureRect((*m_tex_info)[DEATH][0].rect);
	}
	else if (0 == xr_strcmp(str, "artefact"))
	{
		SetShader((*m_tex_info)[ARTEFACT][0].sh);
		SetTextureRect((*m_tex_info)[ARTEFACT][0].rect);
	}
	else
	{
		InitTexture(str);
	}
}
