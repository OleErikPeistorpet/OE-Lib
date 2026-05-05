#pragma once

// Copyright 2020 Ole Erik Peistorpet
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)


#include "all.h"
#include "transform_iterator.h"

/** @file
*/

namespace oel
{
//! View types and view creation functions. The API tries to mimic views in standard `<ranges>`
namespace view
{

struct _transformFn
{
	//! Right-hand side of operator |
	template< typename Func >
	OEL_STATIC_OP constexpr auto operator()(Func f) OEL_CONST_OP;

	template< typename ViewableRange, typename Func >
	OEL_STATIC_OP constexpr auto operator()(ViewableRange && r, Func f) OEL_CONST_OP
		{
			return _transformFn{}(std::move(f))( static_cast<ViewableRange &&>(r) );
		}
};
//! Similar to std::views::transform, same call signature
/**
* Unlike std::views::transform: Copies or moves the function into the iterator rather than
* storing it just in the view, thus saving one indirection when dereferencing the iterator.
* Moreover, the function does not need to model std::regular_invocable if the call operator is not const
* (mutable lambda is fine). Which means it's all right to return different results for the same input.
* Then the iterator satisfies merely std::input_iterator.
*
* https://en.cppreference.com/w/cpp/ranges/transform_view  */
inline constexpr _transformFn transform;

} // view

template< typename View, typename Func >
struct _transformView
{
	View _v;
	OEL_NO_UNIQUE_ADDRESS _detail::MakeAssignable<Func> _f;

	using _iter = transform_iterator< Func, iterator_t<View> >;


	using difference_type = iter_difference_t<_iter>;

	constexpr _iter begin()
		{
			return {_detail::MoveIfNotCopyable(_f), _v.begin()};
		}
	//! Return type either same as `begin()` or oel::sentinel_wrapper
	template< typename V = View,
	          typename /*EnableIfHasEnd*/ = sentinel_t<V>
	>
	constexpr auto end()
		{
			if constexpr( std::is_empty_v<Func> and std::is_same_v< iterator_t<V>, sentinel_t<V> > )
				return _iter(_f, _v.end());
			else
				return sentinel_wrapper< sentinel_t<V> >{_v.end()};
		}

	template< typename V = View >  OEL_ALWAYS_INLINE
	constexpr auto size()
	->	decltype( std::declval<V>().size() )  { return _v.size(); }

	constexpr bool empty()   { return _v.empty(); }

	constexpr decltype(auto) operator[](difference_type index)
		OEL_REQUIRES(requires{ _v[index]; })
		{
			const Func & f = _f;
			return f(_v[index]);
		}

	constexpr View         base() &&                { return std::move(_v); }
	constexpr const View & base() const & noexcept  { return _v; }
};



////////////////////////////////////////////////////////////////////////////////



namespace _detail
{
	template< typename F >
	struct TransformPartial
	#if OEL_HAS_STD_ADAPTOR_CLOSURE
	 :	public std::ranges::range_adaptor_closure< TransformPartial<F> >
	#endif
	{
		F _f;

		template< typename R >
			OEL_RANGE_REQUIRES(std::ranges::viewable_range<R>)
		constexpr auto operator()(R && range) &&
		{
			using V = _transformView< view::all_t<R>, F >;
			return V{view::all( static_cast<R &&>(range) ), std::move(_f)};
		}

		template< typename R >
			OEL_RANGE_REQUIRES(std::ranges::viewable_range<R>)
		constexpr auto operator()(R && range) const &
		{
			using V = _transformView< view::all_t<R>, F >;
			return V{view::all( static_cast<R &&>(range) ), _f};
		}
	#if !OEL_HAS_STD_ADAPTOR_CLOSURE
		template< typename R >
		friend constexpr auto operator |(R && range, TransformPartial t)
		{
			return std::move(t)( static_cast<R &&>(range) );
		}
	#endif
	};
}

template< typename Func >
constexpr auto view::_transformFn::operator()(Func f) OEL_CONST_OP
{
	return _detail::TransformPartial<Func>{
		#if OEL_HAS_STD_ADAPTOR_CLOSURE
			{},
		#endif
			std::move(f) };
}

} // oel

template< typename V, typename F >
inline constexpr bool oel::enable_view< oel::_transformView<V, F> > = true;

#if OEL_STD_RANGES

template< typename V, typename F >
inline constexpr bool std::ranges::enable_borrowed_range< oel::_transformView<V, F> >
	= enable_borrowed_range< std::remove_cv_t<V> >;
#endif
