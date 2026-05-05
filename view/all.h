#pragma once

// Copyright 2020 Ole Erik Peistorpet
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)


#if !OEL_STD_RANGES
#include "counted.h"
#include "subrange.h"
#endif
#include "owning.h"

/** @file
*/

namespace oel::view
{

struct _allFn
{
	template< typename Range >
	OEL_STATIC_OP constexpr auto operator()(Range && r) OEL_CONST_OP
		{
			using UnCVR = std::remove_cv_t< std::remove_reference_t<Range> >;
			if constexpr( enable_view<UnCVR> )
			{
				return static_cast<Range &&>(r);
			}
		#if OEL_STD_RANGES
			else if constexpr(
				requires{ std::ranges::ref_view{static_cast<Range &&>(r)}; } )
			{	return    std::ranges::ref_view{static_cast<Range &&>(r)};
			}
		#else
			else if constexpr( std::is_lvalue_reference_v<Range> )
			{
				if constexpr( range_is_sized<Range> )
					return view::counted( oel::begin_(r), oel::ssize(r) );
				else
					return view::subrange( oel::begin_(r), oel::end_(r) );
			}
		#endif
			else
			{	return view::owning( static_cast<Range &&>(r) );
			}
		}
};
//! Very similar to std::views::all
inline constexpr _allFn all;

//! Very similar to std::views::all_t
template< typename Range >
using all_t = decltype( all(std::declval<Range>()) );

}