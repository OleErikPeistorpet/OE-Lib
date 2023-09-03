// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#include "test_classes.h"
#include "dynarray.h"
#include "optimize_ext/std_tuple.h"
#include "optimize_ext/std_variant.h"
#include "view/subrange.h"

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

template<typename SizeT>
struct DummyRange
{
	SizeT n;

	SizeT size() const { return n; }
};

TEST(utilTest, ssize)
{
	static_assert(oel::range_is_sized< DummyRange<int> >);

	auto s = oel::ssize(DummyRange<unsigned short>{7});
	EXPECT_EQ(7, s);

	using T = decltype(s);
	static_assert(std::is_same<T, std::ptrdiff_t>::value);
}

template< typename T >
auto ssizeTHelper(int) -> decltype( oel::ssize(std::declval<T>()) );

template< typename > void ssizeTHelper(long);

template< typename T >
using ssizeT = decltype( ssizeTHelper<T>(0) );

static_assert(std::is_same_v< ssizeT< DummyRange<std::uintmax_t> >, std::intmax_t >);

void testSsizeNoSizeMember()
{
	struct NoSize
	{
		int size() const = delete;
	};
	static_assert(std::is_same_v< ssizeT<NoSize>, void >);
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

TEST(utilTest, key)
{
	using std::pair;
	using oel::key;
	{
		using Inner = std::string;
		using P = pair<Inner, Inner>;
		P x{"hello", {}};

		EXPECT_EQ("hello", key(x));

		static_assert(noexcept( key(std::move(x)) ));
		using T =     decltype( key(std::move(x)) );
		static_assert(std::is_same_v<T, Inner>);

		static_assert(!noexcept( key(static_cast<const P &&>(x)) ));
		using U =      decltype( key(static_cast<const P &&>(x)) );
		static_assert(std::is_same_v<U, Inner>);
	}
	{	using Inner = std::string const;
		using P = pair<Inner, Inner>;
		P x{};

		static_assert(noexcept( key(x) ));
		using T =     decltype( key(x) );
		static_assert(std::is_same_v<T, Inner &>);

		static_assert(!noexcept( key(std::move(x)) ));
		using U =      decltype( key(std::move(x)) );
		static_assert(std::is_same_v<U, std::string>);
	}
	{	using Inner = std::string &&;
		using P = pair<Inner, Inner>;
		std::string s;
		P x{std::move(s), std::move(s)};

		static_assert(noexcept( key(x) ));
		using T1 =    decltype( key(x) );
		using T2 = decltype( std::get<0>(x) );
		static_assert(std::is_same_v<T1, T2>);

		static_assert(noexcept( key(std::move(x)) ));
		using U =     decltype( key(std::move(x)) );
		static_assert(std::is_same_v<U, Inner>);
	}
	{	using Inner = int[2];
		using P = pair<Inner, Inner>;
		P const x{};

		static_assert(noexcept( key(x) ));
		using T1 =    decltype( key(x) );
		using T2 = decltype( std::get<0>(x) );
		static_assert(std::is_same_v<T1, T2>);
	}
	{	using Inner = int(&)[2];
		using P = pair<Inner, Inner>;
		int a[] {7, 8};
		P const x{a, a};

		EXPECT_EQ( 8, key(x)[1] );

		using T = decltype( key(x) );
		static_assert(std::is_same_v<T, Inner>);

		static_assert(noexcept( key(std::move(x)) ));
		using U1 =    decltype( key(std::move(x)) );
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
	_dynarrayIterator<const int *> it{addr, nullptr, 0};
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
