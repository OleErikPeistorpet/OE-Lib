#pragma once

// Copyright 2015 Ole Erik Peistorpet
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)


#include "impl_algo.h" // for MemcpyCheck

#include <algorithm>


namespace oel::_detail
{
	template< typename Container, typename Iter >
	constexpr void EraseEnd(Container & c, Iter f)
	{
		if constexpr( requires{ c.erase_to_end(f); } )
			c.erase_to_end(f);
		else
			c.erase(f, c.end());
	}

	template< typename Container, typename Comp >
	constexpr auto Unique(Container & c, Comp cmp)
	{
		if constexpr(
			requires{ c.unique(std::move(cmp)); } )
		{	return    c.unique(std::move(cmp));
		}
		else
		{	_detail::EraseEnd
			(	c,
				std::unique( c.begin(), c.end(), std::move(cmp) )
			);
		}
	}



	template< typename InputIter, typename RandomAccessIter >
	InputIter Copy(InputIter src, size_t const n, RandomAccessIter const dest)
	{
		if constexpr( can_memmove_with<RandomAccessIter, InputIter> )
		{
		#if OEL_MEM_BOUND_DEBUG_LVL
			if( n != 0 )
			{	// Dereference to detect out of range errors if the iterator has internal check
				(void) *dest;
				(void) *(dest + (n - 1));
			}
		#endif
			_detail::MemcpyCheck(src, n, to_pointer_contiguous(dest));
			return src + n;
		}
		else
		{	for( size_t i{}; i != n; ++i )
			{
				dest[i] = *src;
				++src;
			}
			return src;
		}
	}
}