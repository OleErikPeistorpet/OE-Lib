// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#include "test_classes.h"
#include "dynarray.h"
#include "auxi/detail_in_param.h"
#include "optimize_ext/std_tuple.h"
#include "optimize_ext/std_variant.h"

#include "gtest/gtest.h"
#include <list>
#include <set>
#include <array>
#if HAS_STD_PMR
#include <memory_resource>
#endif

namespace
{
	struct NonTrivialDestruct
	{
		~NonTrivialDestruct() { ; }
	};

	static_assert( oel::is_trivially_relocatable<
			std::pair< int *, std::unique_ptr<double> >
		>::value );
	static_assert( oel::is_trivially_relocatable<
			std::tuple< std::unique_ptr<double> >
		>::value );
	static_assert(oel::is_trivially_relocatable< std::tuple<> >::value);
	static_assert( !oel::is_trivially_relocatable
		<	std::tuple<int, NonTrivialDestruct, int>
		>::value );
	static_assert( oel::is_trivially_relocatable<
			std::variant< std::unique_ptr<double>, int >
		>::value );
	static_assert( !oel::is_trivially_relocatable< std::variant<NonTrivialDestruct> >::value );

#if (defined _CPPLIB_VER || defined _LIBCPP_VERSION)  \
	&& !defined(OEL_NO_STRING)
	static_assert(oel::is_trivially_relocatable<std::string>::value);
#endif
#if OEL_HAS_BOOST
	static_assert( oel::is_trivially_relocatable<
			boost::circular_buffer< int, oel::allocator<int> >
		>::value );
#endif

	struct alignas(32) Foo { int a[24]; };
	static_assert(alignof(oel::_detail::RelocateWrap<Foo>) == 32);
	static_assert(sizeof(oel::_detail::RelocateWrap<Foo>) == sizeof(Foo));

	using ListI = std::list<int>::iterator;
	static_assert(!oel::can_memmove_with< int *, float * >);
	static_assert(!oel::can_memmove_with< int *, std::set<int>::iterator >);
	static_assert(!oel::can_memmove_with< int *, std::move_iterator<ListI> >);
	static_assert(oel::can_memmove_with< std::array<int, 1>::iterator, std::move_iterator<const int *> >);

	static_assert(!oel::iter_is_random_access<ListI>);
}

TEST(utilTest, inParam)
{
	using oel::_detail::InParam;

	static_assert(std::is_same_v< InParam<double>, double >);

	static_assert(std::is_same_v< InParam<int const[1]>, const int(&&)[1] >);
	// non-trivial copy, sizeof(double)
	static_assert(std::is_same_v< InParam<TrivialRelocat>, TrivialRelocat && >);

	{	using A = std::array<std::size_t, 3>;
		static_assert(std::is_same_v< InParam<A>, A && >);
	}
	using A = std::array<std::size_t, 1>;
	static_assert(std::is_same_v< InParam<A>, A >);

#if HAS_STD_PMR
	using Alloc = std::pmr::polymorphic_allocator<int>;
	static_assert(std::is_same_v< InParam<Alloc>, Alloc >);
#endif
}

template<typename SizeT>
struct DummyRange
{
	SizeT n;

	SizeT size() const { return n; }
};

TEST(utilTest, ssize)
{
	static_assert(oel::range_is_sized< DummyRange<int> >);

	using test  = decltype( oel::ssize(DummyRange<unsigned short>{0}) );
	using test2 = decltype( oel::ssize(DummyRange<std::uintmax_t>{0}) );

	static_assert(std::is_same<test, std::ptrdiff_t>::value);
	static_assert(std::is_same<test2, std::intmax_t>::value);
}

TEST(utilTest, indexValid)
{
	using namespace oel;

	using BigInt  = long long;
	using BigUint = unsigned long long;

	DummyRange<int> r1{1};

	EXPECT_TRUE(index_valid(r1, 0));
	EXPECT_FALSE(index_valid(r1, BigUint{1}));
	EXPECT_FALSE(index_valid(r1, BigInt{-1}));
	{
		constexpr auto size = std::numeric_limits<unsigned>::max();
		DummyRange<unsigned> r2{size};

		EXPECT_FALSE(index_valid(r2, BigInt{size}));
		EXPECT_TRUE(index_valid(r2, BigUint{size - 1}));
	}
	{
		constexpr auto size = std::numeric_limits<BigInt>::max();
		DummyRange<BigUint> r2{as_unsigned(size)};

		EXPECT_FALSE(index_valid(r2, size));
		EXPECT_TRUE(index_valid(r2, size - 1));
	}
}

TEST(utilTest, memberFn)
{
	struct Moo
	{
		int noParam() const & { return -2; }

		const int & twoParam(int & y, const int && z) && { return y += z; }
	};

	auto f = OEL_MEMBER_FN(noParam);
	auto g = OEL_MEMBER_FN(twoParam);

	Moo const x{};
	EXPECT_EQ(-2, f(x));

	auto y = 1;
	EXPECT_EQ(3, g(Moo{}, y, 2));
	using T = decltype( g(Moo{}, y, 2) );
	static_assert(std::is_same_v<T, const int &>);
}

TEST(utilTest, memberVar)
{
	using std::pair;
	auto f = OEL_MEMBER_VAR(first);
	{
		using Inner = std::string;
		using P = pair<Inner, Inner>;
		P x{"hello", {}};

		EXPECT_EQ("hello", f(x));

		static_assert(noexcept( f(std::move(x)) ));
		using T =     decltype( f(std::move(x)) );
		static_assert(std::is_same_v<T, Inner>);

		static_assert(!noexcept( f(static_cast<const P &&>(x)) ));
		using U =      decltype( f(static_cast<const P &&>(x)) );
		static_assert(std::is_same_v<U, Inner>);
	}
	{	using Inner = std::string const;
		using P = pair<Inner, Inner>;
		P x{};

		static_assert(noexcept( f(x) ));
		using T =     decltype( f(x) );
		static_assert(std::is_same_v<T, Inner &>);

		static_assert(!noexcept( f(std::move(x)) ));
		using U =      decltype( f(std::move(x)) );
		static_assert(std::is_same_v<U, std::string>);
	}
	{	using Inner = std::string &&;
		using P = pair<Inner, Inner>;
		std::string s;
		P x{std::move(s), std::move(s)};

		static_assert(noexcept( f(x) ));
		using T1 =    decltype( f(x) );
		using T2 = decltype( std::get<0>(x) );
		static_assert(std::is_same_v<T1, T2>);

		static_assert(noexcept( f(std::move(x)) ));
		using U =     decltype( f(std::move(x)) );
		static_assert(std::is_same_v<U, Inner>);
	}
	{	using Inner = int[2];
		using P = pair<Inner, Inner>;
		P const x{};

		static_assert(noexcept( f(x) ));
		using T1 =    decltype( f(x) );
		using T2 = decltype( std::get<0>(x) );
		static_assert(std::is_same_v<T1, T2>);
	}
	{	using Inner = int(&)[2];
		using P = pair<Inner, Inner>;
		int a[] {7, 8};
		P const x{a, a};

		EXPECT_EQ( 8, f(x)[1] );

		using T = decltype( f(x) );
		static_assert(std::is_same_v<T, Inner>);

		static_assert(noexcept( f(std::move(x)) ));
		using U1 =    decltype( f(std::move(x)) );
		using U2 = decltype( std::get<0>(std::move(x)) );
		static_assert(std::is_same_v<U1, U2>);
	}
}

TEST(utilTest, toPointerContiguous)
{
	using namespace oel;
	{
		std::basic_string<wchar_t> s;
		using P  = decltype( to_pointer_contiguous(s.begin()) );
		using CP = decltype( to_pointer_contiguous(s.cbegin()) );
		static_assert(std::is_same<P, wchar_t *>::value);
		static_assert(std::is_same<CP, const wchar_t *>::value);

		std::string_view v;
		using Q = decltype( to_pointer_contiguous(v.begin()) );
		static_assert(std::is_same<Q, const char *>::value);
	}
	std::array<int, 3> a;

	using P  = decltype(to_pointer_contiguous( std::make_move_iterator(a.begin()) ));
	using CP = decltype( to_pointer_contiguous(a.cbegin()) );
	static_assert(std::is_same<P, int *>::value);
	static_assert(std::is_same<CP, const int *>::value);

#if __cpp_lib_concepts
	auto addr = &a[1];
	dynarray_iterator<const int *> it{addr, nullptr, 0};
	auto result = std::to_address(it);
	static_assert(std::is_same_v< const int *, decltype(result) >);
	EXPECT_EQ(addr, result);
#endif
}

TEST(utilTest, end_constArray)
{
	int const arr[3]{};
	auto it = oel::end_(arr);
	EXPECT_EQ(arr + 3, it);
	static_assert(std::is_same_v< decltype(it), const int * >);
}

struct EmptyRandomAccessRange {};

int * begin(EmptyRandomAccessRange) { return {}; }
int * end(EmptyRandomAccessRange)   { return {}; }

TEST(utilTest, detailSize_rangeNoMember)
{
	EmptyRandomAccessRange r;
	static_assert(oel::range_is_sized< decltype(r) >);
	EXPECT_EQ(0, oel::_detail::Size(r));
}

template< typename I >
struct TooSimpleIter
{
	using value_type = double;
	using reference = double &;
	using pointer = void;
	using difference_type = std::ptrdiff_t;
	using iterator_category = std::random_access_iterator_tag;

	I it;

	void operator++()
	{
		++it;
	}

	bool operator==(I right) const
	{
		return it == right;
	}
	bool operator!=(I right) const
	{
		return it != right;
	}

	friend std::ptrdiff_t operator -(I, TooSimpleIter)
	{
		static_assert(sizeof(I) == -1, "Not supposed to be here");
		return {};
	}
};

template< typename I >
constexpr bool oel::disable_sized_sentinel_for< I, TooSimpleIter<I> > = true;

TEST(utilTest, detailCountOrEnd_disabledSize)
{
	using A = std::array<double, 1>;
	A src{1};
	auto v = oel::view::subrange(TooSimpleIter<A::iterator>{src.begin()}, src.end());

	static_assert(!oel::range_is_sized< decltype(v) >);
	static_assert(oel::_detail::rangeIsForwardOrSized< decltype(v) >);

	auto n = oel::_detail::UDist(v);
	EXPECT_EQ(1u, n);
}
