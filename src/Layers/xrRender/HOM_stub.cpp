////////////////////////////////////////////////////////////////////////////
//	Module 		: HOM_stub.cpp
//  Created 	: 21.10.2026
//  Modified 	: 21.10.2026
//  Author		: XR_MONOLITH_PORT
//	Description : Заглушка CHOM (отсечение окклюзирующих треугольников)
////////////////////////////////////////////////////////////////////////////

// XR_MONOLITH_PORT: настоящая реализация CHOM (xrRender/HOM.cpp) опирается
// на API CDB/TaskRange/xrXRC, которого нет в монолитном xrCDB, поэтому файл
// исключён из сборки. Но CHOM — член CRender (xrRender_R2/r2.h), и R2 без
// него не линкуется.
//
// Отсечение — это оптимизация (дешёвая альтернатива — всегда «видно»),
// поэтому здесь реализация-заглушка: видимость всегда TRUE, отсечение
// выключено. На производительность влияет заметно меньше, чем на
// корректность картинки.

#include "../xrCore/stdafx.h"

#include "HOM.h"

#include "../../xrCore/Threading/TaskManager.hpp"

namespace xray::render::RENDER_NAMESPACE
{
    // Пустая задача: DispatchMTRender() должен вернуть ссылку на Task.
    namespace
    {
        Task& hom_noop_task()
        {
            static Task& task = TaskScheduler->CreateTask([]() {});
            return task;
        }
    }

    CHOM::CHOM() : m_pModel(nullptr), m_pTris(nullptr), bEnabled(FALSE)
    {
    }

    CHOM::~CHOM() {}

    void CHOM::Load()
    {
        // заглушка: модели окклюзии нет
    }

    void CHOM::Unload()
    {
        // заглушка: модели окклюзии нет
    }

    void CHOM::Disable()
    {
        bEnabled = FALSE;
    }

    void CHOM::Enable()
    {
        bEnabled = TRUE;
    }

    Task& CHOM::DispatchMTRender()
    {
        return hom_noop_task();
    }

    BOOL CHOM::visible(vis_data& /*vis*/) const
    {
        return TRUE;
    }

    BOOL CHOM::visible(const Fbox3& /*B*/) const
    {
        return TRUE;
    }

    BOOL CHOM::visible(const sPoly& /*P*/) const
    {
        return TRUE;
    }

    BOOL CHOM::visible(const Fbox2& /*B*/, float /*depth*/) const
    {
        return TRUE;
    }

    void CHOM::DumpStatistics(class IGameFont& /*font*/, class IPerformanceAlert* /*alert*/)
    {
        // заглушка: статистики нет
    }

#ifdef DEBUG
    void CHOM::OnRender() {}
#endif
} // namespace xray::render::RENDER_NAMESPACE
