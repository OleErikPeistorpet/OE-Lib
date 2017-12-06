#pragma once

// Copyright 2017 Ole Erik Peistorpet
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)


#include "../util.h" // for from_range

#include <algorithm> // for max
#include <cstdint>  // for uintptr_t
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

	struct OutOfRange
	{
		[[noreturn]] static void raise()
		{
			constexpr auto what = "Bad index dynarray::at";
			OEL_THROW(std::out_of_range(what), what);
		}
	};

////////////////////////////////////////////////////////////////////////////////

	template< typename Alloc >
	constexpr auto AllocAlignVal(int)
	->	decltype( Alloc::align_value() )
	{	return    Alloc::align_value(); }

	template< typename >
	constexpr size_t AllocAlignVal(long) { return 0; }


	struct DebugAllocationHeader
	{
		std::uintptr_t id;
		size_t   nObjects;
	};

	inline constexpr DebugAllocationHeader headerNoAllocation{};

	inline DebugAllocationHeader * DebugHeaderOf(void * data) noexcept
	{
		return static_cast<DebugAllocationHeader *>(data) - 1;
	}

	template< typename Alloc, typename Ptr >
	struct DebugAllocateWrapper
	{
	#if OEL_MEM_BOUND_DEBUG_LVL == 0
		static constexpr size_t sizeForHeader{};
	#else
		static constexpr auto _headerBytes  = std::max( sizeof(DebugAllocationHeader), AllocAlignVal<Alloc>(0) );
		static constexpr auto sizeForHeader = (_headerBytes - 1) / sizeof(typename Alloc::value_type) + 1;

		static Ptr _addHeader(const Alloc & a, Ptr p)
		{
			p += sizeForHeader;

			auto const h = _detail::DebugHeaderOf(p);
			// Take address, set highest and lowest bits for a hopefully unique bit pattern to compare later
			constexpr auto maxMinBits = ~(~std::uintptr_t{} >> 1) | 1u;
			::new(h) DebugAllocationHeader{reinterpret_cast<std::uintptr_t>(&a) | maxMinBits, 0};

			return p;
		}
	#endif

		static Ptr allocate(Alloc & a, size_t n)
		{
		#if OEL_MEM_BOUND_DEBUG_LVL
			n += sizeForHeader;
			Ptr p = a.allocate(n);
			return _addHeader(a, p);
		#else
			return a.allocate(n);
		#endif
		}

		static Ptr realloc(Alloc & a, Ptr p, size_t n)
		{
		#if OEL_MEM_BOUND_DEBUG_LVL
			if( p )
			{	// volatile to make sure the write isn't optimized away
				static_cast<volatile std::uintptr_t &>(_detail::DebugHeaderOf(p)->id) = 0;
				p -= sizeForHeader;
			}
			n += sizeForHeader;
			p = a.reallocate(p, n);
			return _addHeader(a, p);
		#else
			return a.reallocate(p, n);
		#endif
		}

		static void dealloc(Alloc & a, Ptr p, size_t n) noexcept(noexcept( a.deallocate(p, n) ))
		{
		#if OEL_MEM_BOUND_DEBUG_LVL
			static_cast<volatile std::uintptr_t &>(_detail::DebugHeaderOf(p)->id) = 0;
			p -= sizeForHeader;
			n += sizeForHeader;
		#endif
			a.deallocate(p, n);
		}
	};

	template< typename ContainerBase >
	struct DebugSizeInHeaderUpdater
	{
	#if OEL_MEM_BOUND_DEBUG_LVL == 0
		OEL_ALWAYS_INLINE DebugSizeInHeaderUpdater(ContainerBase &) noexcept {}
	#else
		ContainerBase & container;

		~DebugSizeInHeaderUpdater()
		{
			if( container.data )
			{
				auto n = static_cast<size_t>(container.end - container.data);
				_detail::DebugHeaderOf(container.data)->nObjects = n;
			}
		}
	#endif
	};

////////////////////////////////////////////////////////////////////////////////

	template< typename Ptr >
	struct DynarrBase
	{
		Ptr data;
		Ptr end;
		Ptr reservEnd;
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