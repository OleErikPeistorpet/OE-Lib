#pragma once

// Copyright 2023 Ole Erik Peistorpet
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)


#include "generate.h"

/** @file
*/

namespace oel
{
namespace _detail
{
	template< typename T >
	struct ValueInit
	{
		OEL_STATIC_OP constexpr T operator()() OEL_CONST_OP { return T{}; }
	};
}


namespace view
{

template< typename T >
struct _valueInitFn
{
	OEL_STATIC_OP constexpr auto operator()() OEL_CONST_OP
		{
			return generate(_detail::ValueInit<T>{});
		}

	OEL_STATIC_OP constexpr auto operator()(ptrdiff_t count) OEL_CONST_OP
		{
			return generate(_detail::ValueInit<T>{}, count);
		}
};
//! `value_init<T>(count)` is like `std::views::repeat(T{}, count)`, but more limited
/**
* `value_init<T>()` is unbounded like `std::views::repeat(T{})`.
* TODO: Suitable types get optimized by `memset` to zero when used with OE-Lib containers. */
template< typename T >
inline constexpr _valueInitFn<T> value_init;

} // view

}