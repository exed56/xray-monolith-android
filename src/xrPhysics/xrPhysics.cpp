// xrPhysics.cpp : Defines the entry point for the DLL application.
//

#include "stdafx.h"
#include "xrPhysics.h"

#include "../3rd party/ode/include/ode/memory.h"

	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
	// XR_MONOLITH_PORT: директива MSVC для COFF; на ELF попадает в
	// .drectve, и ld.lld ищет «*.lib» как файл. Библиотеки задаёт CMake.
//#pragma comment(lib,"xrEngine.lib")


#ifdef _MANAGED
#pragma managed(push, off)
#endif


#ifdef DEBUG_MEMORY_MANAGER
	static	void *	ode_alloc	(size_t size)								{ return Memory.mem_alloc(size,"ODE");			}
	static	void *	ode_realloc	(void *ptr, size_t oldsize, size_t newsize)	{ return Memory.mem_realloc(ptr,newsize,"ODE");	}
	static	void	ode_free	(void *ptr, size_t size)					{ return xr_free(ptr);							}
#else // DEBUG_MEMORY_MANAGER
static void* ode_alloc(size_t size) { return xr_malloc(size); }
static void* ode_realloc(void* ptr, size_t oldsize, size_t newsize) { return xr_realloc(ptr, newsize); }
static void ode_free(void* ptr, size_t size) { return xr_free(ptr); }
#endif // DEBUG_MEMORY_MANAGER


// XR_MONOLITH_PORT: оригинальная точка входа DLL. Тело на Windows делало две
// вещи: регистрировало аллокаторы ODE и висело на DLL_PROCESS_*. На Android
// точки входа DLL нет, а аллокаторы ODE надо ставить явно при старте —
// это делает xrPhysics::_initialize (см. ниже). Оставляем только typedef,
// чтобы код, звавший DllMainXrPhysics через GetProcAddress, собирался.
typedef void (*xrPhysics_DllMain_t)(HANDLE, DWORD, LPVOID);

#ifdef _MANAGED
#pragma managed(pop)
#endif
