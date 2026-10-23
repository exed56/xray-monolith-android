//////////////////////////////////////////////////////////////////////////
//	Module 		: cpu_pipe_stub.cpp
//  Created 	: 21.10.2026
//  Modified 	: 21.10.2026
//  Author		: XR_MONOLITH_PORT
//	Description : Заглушки точек входа xrCPU_Pipe для Android
//////////////////////////////////////////////////////////////////////////

// XR_MONOLITH_PORT: оригинальная xrCPU_Pipe (Xbox-вариант движка: скиннинг
// через PSGP + вспомогательные потоки ttapi) собирается только под Windows
// и на Android в сборку не входит. Но xrEngine/Engine.cpp всё ещё вызывает
// две её точки входа:
//
//   * xrBind_PSGP() — заполняет таблицу диспетчеризации PSGP скиннерами;
//   * ttapi_Done()  — останавливает вспомогательные потоки движка.
//
// На Android таблица PSGP не используется вообще: единственный её
// потребитель — R1 (DirectX-рендерер, src/Layers/xrRenderPC_R1), который на
// Android не собирается. Потоки ttapi — тоже x86-специфичный код (SSE,
// _InterlockedExchange, WaitForMultipleObjects), на ARM он не имеет смысла.
// Поэтому обе функции — заглушки.
//
// Объявления (xrEngine/Engine.cpp) сделаны с C-связыванием:
//     extern "C" void __cdecl xrBind_PSGP(xrDispatchTable*, _processor_info*);
//     extern "C" void __cdecl ttapi_Done();
// C-связывание игнорирует пространство имён, поэтому символы на выходе
// остаются без манглинга: xrBind_PSGP и ttapi_Done.

#include "../../xrCore/stdafx.h"

#include "../../xrCPU_Pipe/xrCPU_Pipe.h"	// xrDispatchTable
#include "../../xrCore/cpuid.h"			// _processor_info

namespace xray::render::RENDER_NAMESPACE
{
// XR_MONOLITH_PORT: привязка процессор-специфичных функций скиннинга.
// Заглушка: таблица остаётся пустой (все указатели nullptr) — на Android
// её никто не читает.
extern "C" void __cdecl xrBind_PSGP(xrDispatchTable* T, _processor_info* ID)
{
	(void)T;
	(void)ID;
}

// XR_MONOLITH_PORT: остановка вспомогательных потоков ttapi. Заглушка:
// потоков на Android нет, останавливать нечего.
extern "C" void __cdecl ttapi_Done()
{
}
} // namespace xray::render::RENDER_NAMESPACE
