#pragma once

// Copyright 2015 Ole Erik Peistorpet
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)


#include "dynarray_detail.h"
#include "range_traits.h"


#ifdef _MSC_VER
	#if OEL_MEM_BOUND_DEBUG_LVL < 2
	#pragma detect_mismatch("OEL_MEM_BOUND_DEBUG_LVL", "low")
	#else
	#pragma detect_mismatch("OEL_MEM_BOUND_DEBUG_LVL", "high")
	#endif
#endif


namespace oel
{
inline namespace debug
{

//! Checked iterator for dynarray
/**
* Note: value-initialized iterators are valid to compare,
* and one compares different to any iterator from a dynarray with non-zero capacity. */
template< typename Ptr >
struct _dynarrayIterator
{
	using iterator_category = std::random_access_iterator_tag;
#if __cpp_lib_concepts
	using iterator_concept  = std::contiguous_iterator_tag;
#endif

	using difference_type = ptrdiff_t;
	using value_type      = iter_value_t<Ptr>;
	using pointer         = Ptr;
	using reference       = decltype( *Ptr{} );

	using const_type = _dynarrayIterator<const value_type *>;

	OEL_ALWAYS_INLINE
	operator const_type() const noexcept
		{
			return {_pElem, _header, _allocationId};
		}

	reference operator*() const
		{
			_validateDeref();
			return *_pElem;
		}

	pointer operator->() const
		{
			_validateDeref();
			return _pElem;
		}

	OEL_ALWAYS_INLINE
	_dynarrayIterator & operator++() & noexcept
		{
			++_pElem;
			return *this;
		}
	OEL_ALWAYS_INLINE
	_dynarrayIterator & operator--() & noexcept
		{
			--_pElem;
			return *this;
		}

	_dynarrayIterator operator++(int) & noexcept
		{	// post-increment
			auto tmp = *this;
			++_pElem;
			return tmp;
		}
	_dynarrayIterator operator--(int) & noexcept
		{	// post-decrement
			auto tmp = *this;
			--_pElem;
			return tmp;
		}

	_dynarrayIterator & operator+=(difference_type offset) & noexcept
		{
			_pElem += offset;
			return *this;
		}
	_dynarrayIterator & operator-=(difference_type offset) & noexcept
		{
			_pElem -= offset;
			return *this;
		}

	friend _dynarrayIterator operator +(difference_type offset, _dynarrayIterator it) noexcept  { return it += offset; }
	[[nodiscard]]
	friend _dynarrayIterator operator +(_dynarrayIterator it, difference_type offset) noexcept
		{
			it._pElem += offset;
			return it;
		}
	[[nodiscard]]
	friend _dynarrayIterator operator -(_dynarrayIterator it, difference_type offset) noexcept
		{
			it._pElem -= offset;
			return it;
		}

	friend difference_type operator -(const _dynarrayIterator & left, const _dynarrayIterator & right) noexcept
		{
			return left._pElem - right._pElem;
		}

	reference operator[](difference_type offset) const
		{	// not *(*this + offset) to save a call when built without inlining
			auto tmp = *this;
			tmp._pElem += offset;
			return *tmp;
		}

	friend bool operator==(const _dynarrayIterator & left, const _dynarrayIterator & right) noexcept
		{
			return left._pElem == right._pElem;
		}
	friend bool operator!=(const _dynarrayIterator & left, const _dynarrayIterator & right) noexcept
		{
			return left._pElem != right._pElem;
		}
	friend bool operator <(const _dynarrayIterator & left, const _dynarrayIterator & right) noexcept
		{
			return left._pElem < right._pElem;
		}
	friend bool operator >(const _dynarrayIterator & left, const _dynarrayIterator & right) noexcept
		{
			return left._pElem > right._pElem;
		}
	friend bool operator<=(const _dynarrayIterator & left, const _dynarrayIterator & right) noexcept
		{
			return left._pElem <= right._pElem;
		}
	friend bool operator>=(const _dynarrayIterator & left, const _dynarrayIterator & right) noexcept
		{
			return left._pElem >= right._pElem;
		}


	pointer _pElem; //!< Wrapped pointer. Treat the member variables as private!
	//! Pointer to struct storing allocation ID and container size
	const _detail::DebugAllocationHeader * _header;
	std::uintptr_t _allocationId;  //!< Used to check if this iterator has been invalidated by deallocation

	void _validateDeref() const
	{
		auto index =_pElem - reinterpret_cast<const value_type *>(_header + 1);
		OEL_ASSERT(_header->id == _allocationId and static_cast<size_t>(index) < _header->nObjects);
	}
};

} // debug

//! To raw pointer (unchecked)
template< typename Ptr >  inline
Ptr to_pointer_contiguous(const _dynarrayIterator<Ptr> & it) noexcept  { return it._pElem; }

} // namespace oel

template< typename Ptr >
struct std::pointer_traits< oel::_dynarrayIterator<Ptr> >
{
    using pointer         = oel::_dynarrayIterator<Ptr>;
    using difference_type = typename pointer::difference_type;
    using element_type    = typename std::pointer_traits<Ptr>::element_type;

    static element_type * to_address(const pointer & it) noexcept  { return it._pElem; }
};



////////////////////////////////////////////////////////////////////////////////



namespace oel::_detail
{
	template< typename Ptr, typename DynarrInternal >
	auto MakeDynarrIter(const DynarrInternal & parent, Ptr const pos) noexcept
	{
	#if OEL_MEM_BOUND_DEBUG_LVL >= 2
		if( parent.data )
		{
			auto const h = _detail::DebugHeaderOf(parent.data);
			return _dynarrayIterator<Ptr>{pos, h, h->id};
		}
		else
		{	auto id = reinterpret_cast<std::uintptr_t>(&parent);
			return _dynarrayIterator<Ptr>{pos, &_detail::headerNoAllocation, id};
		}
	#else
		(void) parent;
		return pos;
	#endif
	}
}