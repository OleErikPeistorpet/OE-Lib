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
	union AssignableBox
	{
		static_assert( std::is_trivially_copy_constructible_v<T> and std::is_trivially_destructible_v<T>,
			"The user-supplied function must be move assignable, or trivially copy constructible and trivially destructible" );

		struct {} _none;
		T _val;

		OEL_ALWAYS_INLINE constexpr AssignableBox() noexcept : _none{} {}

		constexpr AssignableBox(const T & src) noexcept : _val(src) {}

		AssignableBox(const AssignableBox &) = default;

		constexpr void operator =(const AssignableBox & other) & noexcept
		{
			std::construct_at(this, other);
		}

		OEL_ALWAYS_INLINE constexpr operator const T &() const { return _val; }
		OEL_ALWAYS_INLINE constexpr operator       T &()       { return _val; }
	};

	template< typename T >
	using MakeAssignable = std::conditional_t< std::is_move_assignable_v<T>, T, AssignableBox<T> >;
}