#pragma once

// Copyright 2015 Ole Erik Peistorpet
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)


#include "contiguous_iterator_to_ptr.h"
#include "../util.h"  // for as_unsigned

#include <cstring>
#include <memory> // for allocator_traits


namespace oel::_detail
{
	false_type AllocHasConstruct(...);

	template< typename Alloc, typename T, typename... Args >
	auto AllocHasConstruct(Alloc & a, T * p, Args &&... args)
	->	decltype( a.construct( p, static_cast<Args &&>(args)... ), true_type() );


	template< typename Alloc >
	struct Construct
	{
		template< typename T, typename... Args >
		static void call(Alloc &__restrict a, T *__restrict p, Args &&... args)
		{
			if constexpr( decltype( _detail::AllocHasConstruct(a, p, static_cast<Args &&>(args)...) )::value )
				a.construct( p, static_cast<Args &&>(args)... );
			else
				::new( static_cast<void *>(p) ) T(static_cast<Args &&>(args)...);
		}
	};


	template< typename T >
	void Destroy([[maybe_unused]] T * first, [[maybe_unused]] const T * last) noexcept
	{
		if constexpr( !std::is_trivially_destructible_v<T> ) // for speed with non-optimized builds
		{
			for( ; first != last; ++first )
				first-> ~T();
		}
	}


#if !defined _MSC_VER || _MSC_VER >= 2000
	#define OEL_CHECK_NULL_MEMCPY  1
#endif
	template< typename ContiguousIter >
	void MemcpyCheck(ContiguousIter const src, size_t const nElems, void *const dest)
	{	// memcpy(nullptr, nullptr, 0) is UB. Unfortunately, checking can have significant performance hit,
		// probably due to functions no longer being inlined. GCC known to need the check in some cases
	#if OEL_CHECK_NULL_MEMCPY || OEL_MEM_BOUND_DEBUG_LVL
		if( nElems != 0 )
	#endif
		{	// Dereference to detect out of range errors if the iterator has internal check
		#if OEL_MEM_BOUND_DEBUG_LVL
			(void) *src;
			(void) *(src + (nElems - 1));
		#endif
			std::memcpy(dest, to_pointer_contiguous(src), sizeof(*src) * nElems);
		}
	}


	template< typename T >
	T * Relocate(T *__restrict src, size_t const n, T *__restrict dest) noexcept
	{
		if constexpr( is_trivially_relocatable<T>::value )
		{
			T *const dLast = dest + n;
		#if OEL_CHECK_NULL_MEMCPY
			if( src )
		#endif
			{	std::memcpy(
					static_cast<void *>(dest),
					static_cast<const void *>(src),
					sizeof(T) * n );
			}
			return dLast;
		}
		else
		{
		#if OEL_HAS_EXCEPTIONS
			static_assert( std::is_nothrow_move_constructible_v<T>,
				"dynarray requires that T is noexcept move constructible or trivially relocatable" );
		#endif
			for( size_t i{}; i != n; ++i )
			{
				::new( static_cast<void *>(dest + i) ) T( std::move(src[i]) );
				src[i].~T();
			}
			return dest + n;
		}
	}
	#undef OEL_CHECK_NULL_MEMCPY


	struct ValueInit
	{
		template< typename Alloc, typename T >
		static void call(T *__restrict first, T *const last, [[maybe_unused]] Alloc a)
		{
			if constexpr( std::is_trivially_default_constructible_v<T> )
			{
				void * p{first};  // silence -Wclass-memaccess
				std::memset(p, 0, sizeof(T) * (last - first));
			}
			else
			{	T *const init = first;
				OEL_TRY_
				{
					for( ; first != last; ++first )
						Construct<Alloc>::call(a, first);
				}
				OEL_CATCH_ALL
				{
					_detail::Destroy(init, first);
					OEL_RETHROW;
				}
			}
		}
	};

	struct DefaultInit
	{
		template< typename Alloc, typename T >
		static void call(T *__restrict first, T *const last, Alloc a)
		{
			if constexpr( !std::is_trivially_default_constructible_v<T> )
			{
				ValueInit::call(first, last, std::move(a));
			}
			else
			{	(void) first; (void) last; (void) a;
			}
		}
	};



	template< typename Range >
	inline constexpr auto rangeIsForwardOrSized =
		iter_is< iterator_t<Range>, std::forward_iterator_tag >
		or range_is_sized<Range>;

	// Used only if rangeIsForwardOrSized
	template< typename Range >
	auto UDist(Range & r)
	{
		if constexpr( range_is_sized<Range> )
		{
			return as_unsigned(_detail::Size(r));
		}
		else
		{	auto    it = oel::begin_(r);
			auto const l = oel::end_(r);
			using D = iter_difference_t< decltype(it) >;
			std::make_unsigned_t<D> n{};
			while( it != l )
			{	++it; ++n;
			}
			return n;
		}
	}
}