////////////////////////////////////////////////////////////////////////////
//	Module 		: danger_location.cpp
//	Created 	: 24.05.2004
//  Modified 	: 14.01.2005
//	Author		: Dmitriy Iassenev
//	Description : Danger location
////////////////////////////////////////////////////////////////////////////

#include "../xrCore/stdafx.h"
#include "danger_location.h"
#include "../xrEngine/device.h"

bool CDangerLocation::useful() const
{
	return (!(Device.dwTimeGlobal > m_level_time + m_interval));
}
