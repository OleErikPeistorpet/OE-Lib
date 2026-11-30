#pragma once

// Copyright 2017 Ole Erik Peistorpet
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)


#include "../util.h" // for from_range

#include <stdexcept>


namespace oel::_detail
{
	template< typename T >
	struct
	#if __has_cpp_attribute(gnu::may_alias)
		[[gnu::may_alias]]
	#endif
		RelocateWrap
	{
		alignas(T) unsigned char bytes[sizeof(T)];
	};



	struct LengthError
	{	// Exception throwing has been split out from templates to avoid bloat
		[[noreturn]] static void raise()
		{
			constexpr auto what = "Exceeded dynarray max_size";
			OEL_THROW(std::length_error(what), what);
		}
	};



	template< typename Alloc >
	struct ToDynarrPartial
	{
		Alloc _a;

		template< typename R >
		friend auto operator |(R && range, ToDynarrPartial t)
		{
			return dynarray(from_range, static_cast<R &&>(range), std::move(t)._a);
		}
	};
}