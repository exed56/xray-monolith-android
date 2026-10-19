// stdafx.cpp : source file that includes just the standard includes
//	xrCDB.pch will contain the pre-compiled header
//
// XR_MONOLITH_PORT: оригинал перечислял тут библиотеки через
//   #pragma comment(lib, "xrCore.lib") и т.д.
// Это директива MSVC для COFF-формата: clang на ELF-целях переносит её в
// секцию .drectve, и ld.lld потом пытается найти «xrCore.lib» как реальный
// файл. На Android библиотеки и так задаются в CMake (target_link_libraries),
// поэтому директивы просто не нужны.

#include "StdAfx.h"
#pragma hdrstop

// TODO: reference any additional headers you need in STDAFX.H
// and not in this file