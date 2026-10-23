#pragma once

#include "RenderFactory.h"
// XR_MONOLITH_PORT: макросы FACTORY_PTR_INSTANCIATE обращаются к GEnv.RenderFactory — глобальному окружению из xrAPI.
#include "../xrAPI/xrAPI.h"

// XXX: should be revisited.
#ifdef XR_COMPILER_GCC // At least GCC call destructor of members at call parent destructor
#define FACTORY_PTR_INSTANCIATE(Class)\
    template <>\
    inline void FactoryPtr<I##Class>::CreateObject(void)\
    { m_pObject = GEnv.RenderFactory->Create##Class(); }\
    template <>\
    inline void FactoryPtr<I##Class>::DestroyObject(void)\
    {\
        m_pObject = NULL;\
    }
#else
#define FACTORY_PTR_INSTANCIATE(Class)\
    template <>\
    inline void FactoryPtr<I##Class>::CreateObject(void)\
    { m_pObject = GEnv.RenderFactory->Create##Class(); }\
    template <>\
    inline void FactoryPtr<I##Class>::DestroyObject(void)\
    {\
        GEnv.RenderFactory->Destroy##Class(m_pObject);\
        m_pObject = NULL;\
    }
#endif

template <class T>
class FactoryPtr
{
public:
    FactoryPtr() { CreateObject(); }
    ~FactoryPtr() { DestroyObject(); }
    FactoryPtr(const FactoryPtr& _in)
    {
        CreateObject();
        m_pObject->Copy(*_in.m_pObject);
    }

    FactoryPtr& operator=(const FactoryPtr& _in)
    {
        if (this != &_in)
            m_pObject->Copy(*_in.m_pObject);
        return *this;
    }

    FactoryPtr(FactoryPtr&& other) noexcept
        : m_pObject(other.m_pObject)
    {
        other.m_pObject = nullptr;
    }

    FactoryPtr& operator=(FactoryPtr&& other) noexcept
    {
        if (this != &other)
        {
            DestroyObject();
            m_pObject = other.m_pObject;
            other.m_pObject = nullptr;
        }
        return *this;
    }

    T& operator*() const { return *m_pObject; }
    T* operator->() const { return m_pObject; }

    [[nodiscard]]
    explicit operator bool() const { return m_pObject; }

    [[nodiscard]]
    bool operator!() const { return m_pObject == nullptr; }

    [[nodiscard]]
    bool operator==(const FactoryPtr& other) const
    {
        return *m_pObject == *other.m_pObject;
    }

private:
    void CreateObject();
    void DestroyObject();
    T const* get() const { return m_pObject; }

private:
    T* m_pObject;
};

#ifndef _EDITOR
FACTORY_PTR_INSTANCIATE(UISequenceVideoItem)
FACTORY_PTR_INSTANCIATE(UIShader)
FACTORY_PTR_INSTANCIATE(StatGraphRender)
#ifdef DEBUG
FACTORY_PTR_INSTANCIATE(ObjectSpaceRender)
#endif // DEBUG
FACTORY_PTR_INSTANCIATE(WallMarkArray)
#endif // _EDITOR

#ifndef _EDITOR
FACTORY_PTR_INSTANCIATE(FlareRender)
FACTORY_PTR_INSTANCIATE(ThunderboltRender)
FACTORY_PTR_INSTANCIATE(ThunderboltDescRender)
FACTORY_PTR_INSTANCIATE(LensFlareRender)
FACTORY_PTR_INSTANCIATE(ImGuiRender)
FACTORY_PTR_INSTANCIATE(RainRender)
FACTORY_PTR_INSTANCIATE(EnvironmentRender)
FACTORY_PTR_INSTANCIATE(EnvDescriptorRender)
// XR_MONOLITH_PORT: рендер приложения и статистики (используются в UI и в
// строке статистики) — без этих инстанциаций FactoryPtr не линкуется.
FACTORY_PTR_INSTANCIATE(ApplicationRender)
FACTORY_PTR_INSTANCIATE(StatsRender)
#endif // _EDITOR
FACTORY_PTR_INSTANCIATE(FontRender)
/*
void FactoryPtr<IStatsRender>::CreateObject(void)
{
    m_pObject = GEnv.RenderFactory->CreateStatsRender();
}

void FactoryPtr<IStatsRender>::DestroyObject(void)
{
    GEnv.RenderFactory->DestroyStatsRender(m_pObject);
    m_pObject = NULL;
}
*/
