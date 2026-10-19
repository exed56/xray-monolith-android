#ifndef	FactoryPtr_included
#define FactoryPtr_included
#pragma once

// XR_MONOLITH_PORT: цикл включений FactoryPtr.h -> dxRenderFactory.h ->
// xr_object.h -> IRenderable.h -> Render.h -> FactoryPtr.h разрывается тем, что
// класс FactoryPtr объявлен ДО подключения dxRenderFactory.h: Render.h делает
// typedef FactoryPtr<IUIShader>, и ему достаточно объявления, а не определения.
template <class T> class FactoryPtr;

#include "RenderFactory.h"
#include "../xrAPI/xrAPI.h"

// XR_MONOLITH_PORT: нужен явный template<> — определение метода класса-шаблона
// вне его определения. MSVC это требовал лишь в режиме /permissive-, clang
// требует всегда.
#define FACTORY_PTR_INSTANCIATE(Class) \
	template<> inline void FactoryPtr<I##Class>::CreateObject(void) \
{ \
	if (!RenderFactory) RenderFactory = &RenderFactoryImpl; \
	m_pObject = RenderFactory->Create##Class(); \
} \
	template<> inline void FactoryPtr<I##Class>::DestroyObject(void) \
{ \
	RenderFactory->Destroy##Class(m_pObject); \
	m_pObject = NULL; \
}


template <class T>
class FactoryPtr
{
public:
	FactoryPtr() { CreateObject(); }
	~FactoryPtr() { DestroyObject(); }

	FactoryPtr(const FactoryPtr<T>& _in)
	{
		CreateObject();
		m_pObject->Copy(*_in.m_pObject);
	}

	FactoryPtr& operator=(const FactoryPtr& _in)
	{
		m_pObject->Copy(*_in.m_pObject);
		return *this;
	}

	T& operator*() const { return *m_pObject; }
	T* operator->() const { return m_pObject; }

	// unspecified bool type
	typedef T const* (FactoryPtr::*unspecified_bool_type)() const;
	operator unspecified_bool_type() const { return (!m_pObject ? 0 : &FactoryPtr::get); }
	bool operator!() const { return m_pObject == 0; }

private:
	void CreateObject();
	void DestroyObject();
	T const* get() const { return m_pObject; }
private:
	T* m_pObject;
};

#endif	//	FactoryPtr_included
