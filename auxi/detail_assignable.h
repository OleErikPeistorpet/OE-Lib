#pragma once

// Copyright 2020 Ole Erik Peistorpet
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)


#include "core_util.h"

#include <memory> // std::construct_at


namespace oel::_detail
{
	template< typename T >
	union AssignBoxImpl
	{
		static_assert( std::is_trivially_copy_constructible_v<T> and std::is_trivially_destructible_v<T>,
			"The user-supplied function must be move assignable, or trivially copy constructible and trivially destructible" );

		struct {} _none;
		T val;

		OEL_ALWAYS_INLINE constexpr AssignBoxImpl() noexcept : _none{} {}

		constexpr AssignBoxImpl(const T & src) noexcept : val(src) {}

		AssignBoxImpl(const AssignBoxImpl &) = default;

		constexpr void operator =(const AssignBoxImpl & other) & noexcept
		{
			std::construct_at(this, other);
		}
	};

	template< typename T >
	struct SimpleBox
	{
		OEL_NO_UNIQUE_ADDRESS T val;
	};

	template< typename T >
	using AssignableBox =
		std::conditional_t
		<	std::is_move_assignable_v<T>,
			SimpleBox<T>,
			AssignBoxImpl<T>
		>;
}