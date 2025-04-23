#pragma once

// Copyright 2020 Ole Erik Peistorpet
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)


#include "all.h"

/** @file
*/

namespace oel
{

template< typename View >
class _moveView
{
	View _base;

public:
	using difference_type = ranges::range_difference_t<View>;

	constexpr explicit _moveView(View && v)   : _base(std::move(v)) {}

	constexpr auto begin()   { return std::move_iterator{_base.begin()}; }

	constexpr auto end()
		{
			if constexpr( std::is_same_v< iterator_t<View>, sentinel_t<View> > )
				return std::move_iterator{_base.end()};
			else
				return std::move_sentinel{_base.end()};
		}

	OEL_ALWAYS_INLINE
	constexpr auto size()
		requires requires{ _base.size(); }  { return _base.size(); }

	constexpr bool empty()   { return _base.empty(); }

	constexpr decltype(auto) operator[](difference_type index)
		requires iter_is_random_access< iterator_t<View> >
		{
			return std::move_iterator{_base.begin()}[index];
		}

	constexpr View         base() &&                { return std::move(_base); }
	constexpr const View & base() const & noexcept  { return _base; }
};

namespace view
{

struct _moveFn
	#if OEL_HAS_STD_ADAPTOR_CLOSURE
	:	public ranges::range_adaptor_closure<_moveFn>
	#endif
{
#if !OEL_HAS_STD_ADAPTOR_CLOSURE
	template< typename ViewableRange >
	friend constexpr auto operator |(ViewableRange && r, _moveFn f)   { return f(static_cast<ViewableRange &&>(r)); }
#endif

	template< typename R >
		OEL_RANGE_REQUIRES(ranges::viewable_range<R>)
	OEL_STATIC_OP constexpr auto operator()(R && range) OEL_CONST_OP
		{
			return _moveView{all( static_cast<R &&>(range) )};
		}
};
/** @brief Very similar to views::move in the Range-v3 library and std::views::as_rvalue
@code
std::string moveFrom[]{ "abc", "def" };
auto movedStrings = moveFrom | view::move | oel::to_dynarray();
@endcode  */
inline constexpr _moveFn move;

}

} // oel


namespace std::ranges
{

template< typename V >
inline constexpr bool enable_view< oel::_moveView<V> > = true;

template< typename V >
inline constexpr bool enable_borrowed_range< oel::_moveView<V> >
	= enable_borrowed_range< std::remove_cv_t<V> >;

}