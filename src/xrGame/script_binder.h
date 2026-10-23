////////////////////////////////////////////////////////////////////////////
//	Module 		: script_binder.h
//	Created 	: 26.03.2004
//  Modified 	: 26.03.2004
//	Author		: Dmitriy Iassenev
//	Description : Script objects binder
////////////////////////////////////////////////////////////////////////////

#pragma once

// XR_MONOLITH_PORT: CObject используется в теле класса — заголовок с
// определением нужно подключить до объявления (в монолите его давал PCH).
#include "../xrEngine/xr_object.h"

class CSE_Abstract;
class CScriptBinderObject;
class NET_Packet;

class CScriptBinder
{
protected:
	CScriptBinderObject* m_object;

public:
	CScriptBinder();
	virtual ~CScriptBinder();
	void init();
	void clear();
	virtual void reinit();
	virtual void Load(LPCSTR section);
	virtual void reload(LPCSTR section);
	virtual BOOL net_Spawn(CSE_Abstract* DC);
	virtual void net_Destroy();
	virtual void shedule_Update(u32 time_delta);
	virtual void save(NET_Packet& output_packet);
	virtual void load(IReader& input_packet);
	virtual BOOL net_SaveRelevant();
	virtual void net_Relcase(CObject* object);
	void set_object(CScriptBinderObject* object);
	IC CScriptBinderObject* object();
};

#include "script_binder_inline.h"
#include "../xrEngine/xr_object.h"
#include "../xrCDB/ISpatial.h"
