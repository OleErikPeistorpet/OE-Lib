#pragma once

// Copyright 2020 Ole Erik Peistorpet
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)


#include "subrange.h"

/** @file
*/

namespace oel::view
{
//! Almost same as std::views::counted
inline constexpr auto counted =
	[](auto iterator, auto n) OEL_STATIC_OP
	{
		if constexpr( iter_is_random_access< decltype(iterator) > )
		{
			return std::views::counted(std::move(iterator), n);
		}
		else
		{	return subrange(
				std::counted_iterator(std::move(iterator), n),
				std::default_sentinel );
		}
	};
}
