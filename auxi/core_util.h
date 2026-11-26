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
#include <version> // __cpp_lib_concepts, __cpp_lib_ranges


//! Users can define (to not pay for include <ranges>)
#ifndef OEL_STD_RANGES
	#if __cpp_lib_ranges < 201911
	#define OEL_STD_RANGES  0
	#else
	#define OEL_STD_RANGES  1
	#endif
#endif

//! @cond INTERNAL

#if OEL_STD_RANGES && __cpp_lib_ranges >= 202202
	#define OEL_HAS_STD_ADAPTOR_CLOSURE  1
#else
	#define OEL_HAS_STD_ADAPTOR_CLOSURE  0
#endif

#if OEL_STD_RANGES && __cpp_lib_ranges >= 202110
	#define OEL_RANGE_REQUIRES(...) requires __VA_ARGS__
#else
	#define OEL_RANGE_REQUIRES(...)
#endif

#if !__cpp_lib_concepts
	#define OEL_REQUIRES(...)
#else
	#define OEL_REQUIRES(...) requires __VA_ARGS__

	#if !defined _LIBCPP_VERSION || _LIBCPP_VERSION >= 15000
	#define OEL_HAS_STD_MOVE_SENTINEL  1
	#endif
#endif

#ifndef OEL_HAS_STD_MOVE_SENTINEL
#define OEL_HAS_STD_MOVE_SENTINEL  0
#endif


#if __cpp_static_call_operator
	#define OEL_STATIC_OP  static
	#define OEL_CONST_OP
#else
	#define OEL_STATIC_OP
	#define OEL_CONST_OP  const
#endif

#ifdef _MSC_VER
	#if !_HAS_CXX20
	#pragma warning(disable: 4848) // support for [[msvc::no_unique_address]] in C++17 and earlier is a vendor extension
	#endif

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



//! Same as std::enable_if_t<Condition, int>. Type int is intended as unused dummy
template< bool Condition >
using enable_if = typename std::enable_if<Condition, int>::type;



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
