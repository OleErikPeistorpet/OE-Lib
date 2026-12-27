#pragma once

// Copyright 2015 Ole Erik Peistorpet
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)


#include "core_util.h"

#if OEL_STD_RANGES
#include <ranges>
#endif
#include <iterator>

/** @file
*/

namespace oel
{
namespace _detail
{
	template< typename Iter >
	auto IterCat(int) -> typename std::iterator_traits<Iter>::iterator_category;

	template< typename > std::input_iterator_tag IterCat(long);


	template< typename Iter >
	auto IterConcept(int) -> typename Iter::iterator_concept;

	template< typename > void IterConcept(long);


	template< typename Iter >
	constexpr auto CheckedIterTag()
	{
		if constexpr( std::is_copy_constructible_v<Iter> )
		{
			using Cat     = decltype( _detail::IterCat<Iter>(0) );
			using Concept = decltype( _detail::IterConcept<Iter>(0) );
			if constexpr( std::is_base_of_v<Cat, Concept> )
				return Concept{};
			else
				return Cat{};
		}
		else
		{	return std::input_iterator_tag{};
		}
	}
}

////////////////////////////////////////////////////////////////////////////////

//! Like std::ranges::begin, but for C++17
template< typename Range >
constexpr auto begin_(Range && r) -> decltype( r.begin() )  { return r.begin(); }

template< typename Range >
constexpr auto end_(Range && r)   -> decltype( r.end() )  { return r.end(); }

template< typename Range, typename... None >
constexpr auto begin_(Range && r, None...) -> decltype( begin(r) )  { return begin(r); }

template< typename Range, typename... None >
constexpr auto end_(Range && r, None...)   -> decltype( end(r) )  { return end(r); }

template< typename T, size_t N >
constexpr T * begin_(T(& arr)[N]) noexcept  { return arr; }

template< typename T, size_t N >
constexpr T * end_(T(& arr)[N]) noexcept  { return arr + N; }


//! Almost same as std::ranges::iterator_t
template< typename Range >
using iterator_t = decltype( oel::begin_(std::declval<Range &>()) );

template< typename Range >
using sentinel_t = decltype( oel::end_(std::declval<Range &>()) );

#if __cpp_lib_concepts
	using std::iter_difference_t;
	using std::iter_value_t;
#else
	template< typename Iterator >
	using iter_difference_t = typename std::iterator_traits<Iterator>::difference_type;

	template< typename Iterator >
	using iter_value_t = typename std::iterator_traits<Iterator>::value_type;
#endif

template< typename Iterator, typename Tag >
inline constexpr bool iter_is  =  std::is_base_of_v< Tag, decltype( _detail::CheckedIterTag<Iterator>() ) >;

template< typename Iterator >
inline constexpr bool iter_is_random_access = iter_is<Iterator, std::random_access_iterator_tag>;

//! Partial emulation of std::sized_sentinel_for
/**
* Let i be an Iterator and s a Sentinel. If `s - i` is well-formed, then this value specifies whether
* that subtraction is invalid or not O(1). Must be specialized for some iterator, sentinel pairs. */
#if !__cpp_lib_concepts
	template< typename Sentinel, typename Iterator >
	inline constexpr bool disable_sized_sentinel_for = !iter_is_random_access<Iterator>;
#else
	using std::disable_sized_sentinel_for;
#endif

#if OEL_STD_RANGES
	using std::ranges::enable_view;
#else
	template< typename >
	inline constexpr bool enable_view = false;
#endif

////////////////////////////////////////////////////////////////////////////////

namespace _detail
{
	template< typename T, typename Iterator = T >
	constexpr T MoveIfNotForward(T & ob)
	{
		if constexpr( iter_is<Iterator, std::forward_iterator_tag> )
			return ob;
		else
			return static_cast<T &&>(ob);
	}



	template< typename T, size_t N >
	constexpr size_t Size(T(&)[N]) noexcept { return N; }

	template< typename T >
	constexpr auto Size(T && ob) noexcept(noexcept( ob.size() ))
	->	decltype( ob.size() ) { return ob.size(); }

	template
	<	typename R, typename... None,
		enable_if<
			!disable_sized_sentinel_for< sentinel_t<R>, iterator_t<R> >
		> = 0
	>
	constexpr auto Size(R && r, None...)
	->	decltype( oel::end_(r) - oel::begin_(r) )
	{	return    oel::end_(r) - oel::begin_(r);

		static_assert(iter_is< iterator_t<R>, std::forward_iterator_tag >);
	}
}


template< typename Range, typename = void >
inline constexpr bool range_is_sized = false;

template< typename Range >
inline constexpr bool range_is_sized
	<	Range,
		std::void_t< decltype( _detail::Size(std::declval<Range &>()) ) >
	>	= true;



template< typename Sentinel >
struct sentinel_wrapper
{
	OEL_NO_UNIQUE_ADDRESS Sentinel se;

	Sentinel base() const { return se; }
};

} // oel


#if !OEL_HAS_STD_MOVE_SENTINEL

// Small hack to let std::move_iterator< sentinel_wrapper<S> > compile
template< typename S >
struct std::iterator_traits< oel::sentinel_wrapper<S> >
 :	std::iterator_traits<S> {};

#endif
