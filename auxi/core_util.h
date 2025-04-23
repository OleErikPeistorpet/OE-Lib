#pragma once

// Copyright 2015 Ole Erik Peistorpet
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)


#include "../fwd.h"

#if defined _MSC_EXTENSIONS && _MSC_VER < 1930
#include <iso646.h> // and, or
#endif
#include <cstddef> // for ptrdiff_t
#include <type_traits>
#include <utility> // for declval
#include <version> // __cpp_static_call_operator?

//! @cond INTERNAL

#if __cpp_static_call_operator
	#define OEL_STATIC_OP  static
	#define OEL_CONST_OP
#else
	#define OEL_STATIC_OP
	#define OEL_CONST_OP  const
#endif

#ifdef _MSC_VER
	#define OEL_NO_UNIQUE_ADDRESS [[msvc::no_unique_address]]
#else
	#define OEL_NO_UNIQUE_ADDRESS [[no_unique_address]]
#endif

#ifdef _MSC_VER
	#define OEL_ALWAYS_INLINE __forceinline
#else
	#define OEL_ALWAYS_INLINE [[gnu::always_inline]]
#endif


#if defined _CPPUNWIND || defined __EXCEPTIONS
	#define OEL_HAS_EXCEPTIONS        1
	#define OEL_THROW(exception, msg) throw exception
	#define OEL_RETHROW               throw
	#define OEL_TRY_                  try
	#define OEL_CATCH_ALL             catch( ... )
#else
	#define OEL_HAS_EXCEPTIONS        0
	#define OEL_THROW(exc, message)   OEL_ABORT(message)
	#define OEL_RETHROW
	#define OEL_TRY_
	#define OEL_CATCH_ALL             if( false )
#endif

//! @endcond

namespace oel
{

using std::ptrdiff_t;
using std::size_t;


//! Declare an overload to declare a type trivially relocatable. See is_trivially_relocatable
template< typename T >
bool_constant< std::is_trivially_move_constructible_v<T> and std::is_trivially_destructible_v<T> >
	specify_trivial_relocate(T &&);



////////////////////////////////////////////////////////////////////////////////



namespace _detail
{
	template< typename T >
	constexpr T MoveIfNotCopyable(T & ob)
	{
		if constexpr( std::is_copy_constructible_v<T> )
			return ob;
		else
			return static_cast<T &&>(ob);
	}



	template< typename MemVar, typename T >
	MemVar & MemVarHelp(T &);

	template< typename MemVar, typename T >
	const MemVar & MemVarHelp(const T &);

	template< typename MemVar, typename T >
	std::remove_cv_t<MemVar> MemVarHelp(T &&);

	template< typename T, typename MemVar >
	using MemVarT = decltype( _detail::MemVarHelp<MemVar>(std::declval<T>()) );
}

} // oel


// declared in fwd.h
template< typename T >
struct oel::is_trivially_relocatable : decltype( specify_trivial_relocate(std::declval<T>()) ) {};
