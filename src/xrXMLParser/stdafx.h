// stdafx.h : include file for standard system include files,
//  or project specific include files that are used frequently, but
//      are changed infrequently
//
// Third generation by Oles.

#ifndef stdafxH
#define stdafxH

#pragma once

#include "../xrCore/xrCore.h"

#include "xrXMLParser.h"

#ifdef __BORLANDC__
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в .drectve,
	// и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
#else
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в .drectve,
	// и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
#endif

#endif //stdafxH
