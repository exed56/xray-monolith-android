////////////////////////////////////////////////////////////////////////////
//	Module 		: library_linkage.h
//	Created 	: 14.04.2007
//  Modified 	: 23.04.2008
//	Author		: Dmitriy Iassenev
//	Description : library linkage file
////////////////////////////////////////////////////////////////////////////

#ifndef CS_LUA_STUDIO_BACKEND_LIBRARY_LINKAGE_H_INCLUDED
#define CS_LUA_STUDIO_BACKEND_LIBRARY_LINKAGE_H_INCLUDED

#include <cs/config.h>

// XR_MONOLITH_PORT: директива MSVC для COFF. На ELF она попадает в .drectve,
// и ld.lld начинает искать «*.lib» как файл. Библиотека на Android
// статическая (CS_STATIC_LIBRARIES), так что импортировать нечего.
#if defined(_MSC_VER)
#pragma comment(lib, CS_LIBRARY_NAME( lua_studio_backend, lib ) )
#endif

#endif // #ifndef CS_LUA_STUDIO_BACKEND_LIBRARY_LINKAGE_H_INCLUDED
