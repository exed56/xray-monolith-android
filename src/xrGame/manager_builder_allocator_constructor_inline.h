////////////////////////////////////////////////////////////////////////////
//	Module 		: vertex_builder_allocator_constructor_inline.h
//	Created 	: 21.03.2002
//  Modified 	: 28.02.2004
//	Author		: Dmitriy Iassenev
//	Description : Manager builder allocator constructor inline functions
////////////////////////////////////////////////////////////////////////////

#pragma once
#include "./a_star.h"

// XR_MONOLITH_PORT: имена внутренних параметров шаблона переименованы
// (T_builder/T_allocator) — иначе они перекрывают одноимённые внешние
// параметры, что запрещено стандартом ([temp.local]/6).
#define TEMPLATE_SPECIALIZATION \
	template<\
		typename _manager,\
		typename _builder,\
		typename _allocator,\
		template <\
			typename T_builder,\
			typename T_allocator\
		>\
		class	 _builder_allocator_constructor\
	>\
	template <\
		template <typename T> class _vertex,\
		template <typename T1, typename T2> class _index_vertex\
	>

#define CConstructorManagerBuilderAllocator \
	CManagerBuilderAllocatorConstructor<\
		_manager,\
		_builder,\
		_allocator,\
		_builder_allocator_constructor\
	>::CDataStorage<_vertex,_index_vertex>

// XR_MONOLITH_PORT: вариант с ключевым словом template. Имя вложенного
// класса-шаблона зависит от параметров, и без «template» clang его не
// находит (MSVC прощал).
#define CConstructorManagerBuilderAllocatorT \
	CManagerBuilderAllocatorConstructor<\
		_manager,\
		_builder,\
		_allocator,\
		_builder_allocator_constructor\
	>::template CDataStorage<_vertex,_index_vertex>

TEMPLATE_SPECIALIZATION
IC CConstructorManagerBuilderAllocator::CDataStorage(const u32 vertex_count) :
	inherited(vertex_count)
{
}

// XR_MONOLITH_PORT: деструктор вложенного класса-шаблона. Имя CDataStorage
// зависит от параметров шаблона, поэтому после «::» нужно ключевое слово
// template (clang требует, MSVC прощал).
TEMPLATE_SPECIALIZATION
IC CConstructorManagerBuilderAllocatorT::~CDataStorage()
{
}

TEMPLATE_SPECIALIZATION
IC void CConstructorManagerBuilderAllocatorT::init()
{
	inherited::init();
}

TEMPLATE_SPECIALIZATION
IC typename CConstructorManagerBuilderAllocatorT::CGraphVertex&CConstructorManagerBuilderAllocatorT::create_vertex(
	const _index_type& vertex_id)
{
	return (inherited::create_vertex(inherited_allocator::create_vertex(), vertex_id));
}

#undef TEMPLATE_SPECIALIZATION
#undef CConstructorManagerBuilderAllocator
#undef CConstructorManagerBuilderAllocatorT
