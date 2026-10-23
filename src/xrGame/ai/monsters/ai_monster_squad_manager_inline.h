#pragma once
#include "ai_monster_squad.h"

IC CMonsterSquadManager& monster_squad()
{
	if (!g_monster_squad)
		g_monster_squad = xr_new<CMonsterSquadManager>();
	return (*g_monster_squad);
}
