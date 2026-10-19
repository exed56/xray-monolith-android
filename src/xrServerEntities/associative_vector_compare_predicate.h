////////////////////////////////////////////////////////////////////////////
//	Module 		: associative_vector_compare_predicate.h
//	Created 	: 14.10.2005
//  Modified 	: 14.10.2005
//	Author		: Dmitriy Iassenev
//	Description : associative vector compare predicate template class
////////////////////////////////////////////////////////////////////////////

#pragma once

// XR_MONOLITH_PORT: параметры шаблона переименованы в _TKey/_TData/_TCompare.
// Члены класса хотели экспортировать наружу под именами _key_type/_data_type/
// _compare_predicate_type, но одноимённые с параметрами шаблона typedef'ы
// MSVC пропускал, а clang трактует как затенение параметра. Имена параметров
// шаблона — внутренняя деталь, публичный API (члены _key_type и т.д.) сохранён.
template <
	typename _TKey,
	typename _TData,
	typename _TCompare
>
class associative_vector_compare_predicate : public _TCompare
{
private:
	typedef _TCompare inherited;

public:
	typedef _TKey _key_type;
	typedef _TData _data_type;
	typedef _TCompare _compare_predicate_type;

public:
	typedef std::pair<_TKey, _TData> value_type;

public:
	IC associative_vector_compare_predicate();
	IC associative_vector_compare_predicate(const _compare_predicate_type& compare_predicate);
	IC bool operator()(const _key_type& lhs, const _key_type& rhs) const;
	IC bool operator()(const value_type& lhs, const value_type& rhs) const;
	IC bool operator()(const value_type& lhs, const _key_type& rhs) const;
	IC bool operator()(const _key_type& lhs, const value_type& rhs) const;
};

#include "associative_vector_compare_predicate_inline.h"
