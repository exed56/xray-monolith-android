////////////////////////////////////////////////////////////////////////////
//	Module 		: object_item_script.cpp
//	Created 	: 27.05.2004
//  Modified 	: 30.06.2004
//	Author		: Dmitriy Iassenev
//	Description : Object item script class
////////////////////////////////////////////////////////////////////////////

#include "pch_script.h"
#include "object_item_script.h"
#include "object_factory.h"

#ifndef NO_XR_GAME
#	include "../xrGame/attachable_item.h"
#	include <luabind/detail/object_rep.hpp>

ObjectFactory::CLIENT_BASE_CLASS* CObjectItemScript::client_object() const
{
	ObjectFactory::CLIENT_SCRIPT_BASE_CLASS* object;
	try
	{
		::luabind::object created = m_client_creator();
		if (lua_State* L = created.lua_state())
		{
			created.pushvalue();
			int type = lua_type(L, -1);
			Msg("~ client_object('%s'): lua result type=%s", *script_clsid(), lua_typename(L, type));
			if (type == LUA_TUSERDATA)
			{
				::luabind::detail::object_rep* rep = ::luabind::detail::is_class_object(L, -1);
				if (rep)
					Msg("~ client_object('%s'): class='%s' ptr=%p flags=0x%x", *script_clsid(),
					    rep->crep()->name(), rep->ptr(), rep->flags());
				else
					Msg("~ client_object('%s'): userdata is not a luabind class (%p)", *script_clsid(),
					    lua_touserdata(L, -1));
			}
			lua_pop(L, 1);
		}
		object = ::luabind::object_cast<ObjectFactory::CLIENT_SCRIPT_BASE_CLASS*>(
			created, ::luabind::adopt<::luabind::result>());
		Msg("~ client_object('%s'): cast ptr=%p", *script_clsid(), object);
	}
	catch (const std::exception& e)
	{
		Msg("! client_object('%s'): exception: %s", *script_clsid(), e.what());
		return (0);
	}
	catch (...)
	{
		Msg("! client_object('%s'): unknown exception", *script_clsid());
		return (0);
	}
	R_ASSERT(object);
	ObjectFactory::CLIENT_BASE_CLASS* result = object->_construct();
	Msg("~ client_object('%s'): constructed ptr=%p", *script_clsid(), result);
	return (result);
}

#endif

ObjectFactory::SERVER_BASE_CLASS* CObjectItemScript::server_object(LPCSTR section) const
{
	typedef ObjectFactory::SERVER_SCRIPT_BASE_CLASS SERVER_SCRIPT_BASE_CLASS;
	typedef ObjectFactory::SERVER_BASE_CLASS SERVER_BASE_CLASS;
	SERVER_SCRIPT_BASE_CLASS* object;

	try
	{
		::luabind::object* instance = 0;
		try
		{
			instance = xr_new<::luabind::object>((::luabind::object)(m_server_creator(section)));
		}
		catch (const std::exception& e)
		{
			Msg("Exception [%s] raised while creating server object from section [%s]", e.what(), section);
			return (0);
		}
		catch (...)
		{
			Msg("Exception raised while creating server object from section [%s]", section);
			return (0);
		}
		object = ::luabind::object_cast<ObjectFactory::SERVER_SCRIPT_BASE_CLASS*>(
			*instance, ::luabind::adopt<::luabind::result>());
		xr_delete(instance);
	}
	catch (const std::exception& e)
	{
		Msg("Exception [%s] raised while casting and adopting script server object from section [%s]", e.what(),
		    section);
		return (0);
	}
	catch (...)
	{
		Msg("Exception raised while creating script server object from section [%s]", section);
		return (0);
	}

	R_ASSERT(object);
	SERVER_BASE_CLASS* o = object->init();
	R_ASSERT(o);
	return (o);
}

CObjectItemScript::CObjectItemScript(
#ifndef NO_XR_GAME
	::luabind::object client_creator,
#endif
	::luabind::object server_creator,
	const CLASS_ID& clsid,
	LPCSTR script_clsid
) :
	inherited(clsid, script_clsid)
{
#ifndef NO_XR_GAME
	m_client_creator = client_creator;
#endif
	m_server_creator = server_creator;
}

#ifndef NO_XR_GAME

CObjectItemScript::CObjectItemScript(
	::luabind::object unknown_creator,
	const CLASS_ID& clsid,
	LPCSTR script_clsid
) :
	inherited(clsid, script_clsid)
{
	m_client_creator = m_server_creator = unknown_creator;
}

#endif
