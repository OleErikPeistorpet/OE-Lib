#pragma once

// Copyright 2015 Ole Erik Peistorpet
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)


#include "auxi/core_util.h"
#include "auxi/range_traits.h"


/** @file
* @brief Contains as_signed/as_unsigned, ssize, index_valid and more
*/


//! Take the name of a member function and wrap it in a stateless lambda
/**
* Calling `wrapped(object, args)` becomes the same as `object.func(args)`.
* This macro works for function templates and overload sets, unlike std::mem_fn.
*
* Note that passing around a function object (which this is) often
* optimizes better than a function (as pointer) or pointer to member.
*/
#define OEL_MEMBER_FN(func)  \
	[](auto && ob, auto &&... args) OEL_STATIC_OP  \
	->	decltype( decltype(ob)(ob).func( decltype(args)(args)... ) )  \
		{  return decltype(ob)(ob).func( decltype(args)(args)... ); }

//! Take the name of a member variable and wrap it in a stateless lambda
/**
* If called with an lvalue, the return type is a reference, else the type of `var`.
* This is almost the same as how std::views::elements reduces the risk of dangling references.
*/
#define OEL_MEMBER_VAR(var)  \
	[](auto && ob) OEL_STATIC_OP  \
		noexcept( oel::_memberVarNoexcept< decltype(ob), decltype(ob.var), decltype(( decltype(ob)(ob).var )) >() )  \
	->	oel::_detail::MemVarT< decltype(ob), decltype(ob.var) >  \
	{  \
		return decltype(ob)(ob).var; \
	}

namespace oel
{

template< typename T, typename MemVar, typename VarRef >
constexpr bool _memberVarNoexcept()
{
	using Ret = _detail::MemVarT<T, MemVar>;
	if constexpr( std::is_reference_v<Ret> )
		return true;
	else
		return std::is_nothrow_constructible_v<Ret, VarRef>;
}


//! Passed val of integral or enumeration type, returns val cast to the corresponding signed integer type
inline constexpr auto as_signed =
	[](auto val) OEL_STATIC_OP noexcept
	{
		return std::make_signed_t< decltype(val) >(val);
	};
//! Passed val of integral or enumeration type, returns val cast to the corresponding unsigned integer type
inline constexpr auto as_unsigned =
	[](auto val) OEL_STATIC_OP noexcept
	{
		return std::make_unsigned_t< decltype(val) >(val);
	};

//! More generic than std::ssize, close to std::ranges::ssize
/**
* Ill-formed if `r.size()` is ill-formed and `begin(r)` cannot be subtracted from `end(r)` (SFINAE-friendly) */
template< typename T >
constexpr auto ssize(T && ob)
	noexcept(noexcept( _detail::Size(ob) ))
->	std::common_type_t< ptrdiff_t, decltype( as_signed(_detail::Size(ob)) ) >
	{
		return std::common_type_t< ptrdiff_t, decltype( as_signed(_detail::Size(ob)) ) >(_detail::Size(ob));
	}

//! Returns true if index is within bounds (for `r[index]`)
/**
* Requires that `r.size()` or `end(r) - begin(r)` is valid. */
template< typename Integer, typename SizedRangeLike >
[[nodiscard]] constexpr bool index_valid(SizedRangeLike && r, Integer index)
	{
		static_assert( sizeof(Integer) >= sizeof _detail::Size(r) or std::is_unsigned_v<Integer>,
			"Mismatched index type, please use a wider integer (or unsigned)" );
		return as_unsigned(index) < as_unsigned(_detail::Size(r));
	}


namespace view
{
using oel::ssize;
using oel::index_valid;
}



//! `key(pair)` returns `pair.first`
/**
* `view::transform(oel::key)` can be used to mimic std::views::keys. */
inline constexpr auto key   = OEL_MEMBER_VAR(first);
//! `value(pair)` returns `pair.second` (see oel::key)
inline constexpr auto value = OEL_MEMBER_VAR(second);



//! Tag to select a constructor that allocates storage without filling it with objects
struct reserve_tag
{
	explicit reserve_tag() = default;
};
inline constexpr reserve_tag reserve; //!< An instance of reserve_tag for convenience

//! Tag to specify default initialization
struct for_overwrite_t
{
	explicit for_overwrite_t() = default;
};
inline constexpr for_overwrite_t for_overwrite; //!< An instance of for_overwrite_t for convenience

#if OEL_STD_RANGES && __cpp_lib_containers_ranges >= 202202
	using std::from_range_t;
	using std::from_range;
#else
	struct from_range_t
	{
		explicit from_range_t() = default;
	};
	inline constexpr from_range_t from_range;
#endif



////////////////////////////////////////////////////////////////////////////////
//
// The rest of the file is not for users (implementation)


//! Overloads unwrap std::counted_iterator
template< typename Iterator >
Iterator iter_uncounted(Iterator it)  { return it; }

#if __cpp_lib_concepts
	template< typename Iterator >
	Iterator iter_uncounted(std::counted_iterator<Iterator> it)  { return std::move(it).base(); }

	template< typename Iterator >
	auto     iter_uncounted(std::move_iterator< std::counted_iterator<Iterator> > it)
		{
			return std::move_iterator{std::move(it).base().base()};
		}
#endif



//! Tells whether we can call member `reallocate(pointer, size_type)` on an instance of Alloc
template< typename Alloc >
constexpr auto allocator_can_realloc()
->	decltype( Alloc::can_reallocate() )
	{  return Alloc::can_reallocate(); }

template< typename, typename... None >
constexpr bool allocator_can_realloc(None...)  { return false; }

} // namespace oel
