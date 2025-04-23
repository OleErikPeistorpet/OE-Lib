#pragma once

// Copyright 2015 Ole Erik Peistorpet
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)


#include "core_util.h"

#include <iterator>
#include <ranges>

#if __cpp_lib_ranges < 202202
	#define OEL_HAS_STD_ADAPTOR_CLOSURE  0
#else
	#define OEL_HAS_STD_ADAPTOR_CLOSURE  1
#endif

#if __cpp_lib_ranges >= 202110
	#define OEL_RANGE_REQUIRES(...) requires __VA_ARGS__
#else
	#define OEL_RANGE_REQUIRES(...)
#endif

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

namespace ranges = std::ranges;

using ranges::iterator_t;
using ranges::sentinel_t;


//! May fail for std::output_iterator_tag
template< typename Iterator, typename Tag >
inline constexpr bool iter_is  =  std::is_base_of_v< Tag, decltype( _detail::CheckedIterTag<Iterator>() ) >;

template< typename Iterator >
inline constexpr bool iter_is_random_access = iter_is<Iterator, std::random_access_iterator_tag>;


template< typename Sentinel >
struct _sentinelHolder
{
	OEL_NO_UNIQUE_ADDRESS Sentinel se;

	Sentinel base() const { return se; }
};

} // oel
