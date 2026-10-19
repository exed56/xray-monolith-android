#pragma once

#ifdef XRPHYSICS_EXPORTS
#define XRPHYSICS_API
//__declspec(dllexport)
#else
#define XRPHYSICS_API
//__declspec(dllimport)
#ifndef	_EDITOR
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в .drectve,
	// и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
#else
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в .drectve,
	// и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
#endif
#endif
