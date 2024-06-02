#pragma once

// Copyright 2015 Ole Erik Peistorpet
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)


#include "impl_algo.h" // for MemcpyCheck

#include <algorithm>


namespace oel::_detail
{
	template< typename Container >
	auto HasUnorderErase(Container & c) -> decltype( c.unordered_erase(c.begin()), true_type() );

	false_type HasUnorderErase(...);


	template< typename Container, typename Iterator >
	constexpr auto EraseEnd(Container & c, Iterator f)
	->	decltype( c.erase_to_end(f) )
	{	return    c.erase_to_end(f); }

	template< typename Container, typename Iterator, typename... None >
	constexpr void EraseEnd(Container & c, Iterator f, None...)
	{
		c.erase(f, c.end());
	}


	template< typename Container, typename UnaryPred >
	constexpr auto RemoveIf(Container & c, UnaryPred p)
	->	decltype( c.remove_if(std::move(p)) )
	{	return    c.remove_if(std::move(p)); }

	template< typename Container, typename UnaryPred, typename... None >
	constexpr void RemoveIf(Container & c, UnaryPred p, None...)
	{
		_detail::EraseEnd
		(	c,
			std::remove_if( c.begin(), c.end(), std::move(p) )
		);
	}

	template< typename Container >
	constexpr auto Unique(Container & c)
	->	decltype( c.unique() ) { return c.unique(); }

	template< typename Container, typename... None >
	constexpr void Unique(Container & c, None...)
	{
		_detail::EraseEnd( c, std::unique(c.begin(), c.end()) );
	}

////////////////////////////////////////////////////////////////////////////////

	template< typename InputIter, typename UnsignedInt, typename RandomAccessIter >
	InputIter Copy(InputIter src, UnsignedInt const size, RandomAccessIter const dest)
	{
		auto const n = as_signed(size);
		if constexpr( can_memmove_with<RandomAccessIter, InputIter> )
		{
		#if OEL_MEM_BOUND_DEBUG_LVL
			if( n != 0 )
			{	// Dereference to detect out of range errors if the iterator has internal check
				(void) *dest;
				(void) *(dest + (n - 1));
			}
		#endif
			_detail::MemcpyCheck(src, size, to_pointer_contiguous(dest));
			return src + n;
		}
		else
		{	for( std::make_signed_t<UnsignedInt> i{}; i != n; ++i )
			{
				dest[i] = *src;
				++src;
			}
			return src;
		}
	}
}