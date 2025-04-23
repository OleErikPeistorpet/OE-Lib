#pragma once

// Copyright 2020 Ole Erik Peistorpet
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)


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
			if constexpr( ranges::enable_view< std::remove_cvref_t<Range> > )
			{
				return static_cast<Range &&>(r);
			}
			else if constexpr(
				requires{ ranges::ref_view{static_cast<Range &&>(r)}; } )
			{	return    ranges::ref_view{static_cast<Range &&>(r)};
			}
			else
			{	return view::owning( static_cast<Range &&>(r) );
			}
		}
};
//! Nearly same as std::views::all
inline constexpr _allFn all;

}