// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#include "test_classes.h"
#include "range_algo.h"
#include "views.h"
#include "dynarray.h"

#include "gtest/gtest.h"
#include <list>
#include <deque>
#include <array>
#include <valarray>
#include <string_view>

namespace view = oel::view;

TEST(rangeTest, unorderedErase)
{
	std::deque<std::string> d{"aa", "bb", "cc"};

	oel::unordered_erase(d, 1u);
	EXPECT_EQ(2U, d.size());
	EXPECT_EQ("cc", d.back());
	oel::unordered_erase(d, 1u);
	EXPECT_EQ(1U, d.size());
	EXPECT_EQ("aa", d.front());
}

template<typename Container>
void testUnorderedErase()
{
	Container c;
	c.emplace_back(-1);
	c.emplace_back(2);

	unordered_erase(c, 1);
	EXPECT_EQ(-1, *c.back());
	unordered_erase(c, 0);
	EXPECT_TRUE(c.empty());
}

TEST(rangeTest, unorderedEraseDynarray)
{
	testUnorderedErase< oel::dynarray<MoveOnly> >();
	testUnorderedErase< oel::dynarray<TrivialRelocat> >();
}

TEST(rangeTest, eraseIf)
{
	std::list<int> li{1, 2, 3, 4, 5, 6};
	std::list<int> const expect{1, 3, 5};
	oel::dynarray<int> test1;
	test1.append_range(li);

	auto isEven = [](int i) { return i % 2 == 0; };
	oel::erase_if(li, isEven);
	EXPECT_TRUE(expect == li);
	erase_if(test1, isEven);
	EXPECT_EQ(li.size(), test1.size());
	EXPECT_TRUE(std::equal( begin(li), end(li), test1.begin() ));
}

TEST(rangeTest, eraseAdjacentDup)
{
	using namespace oel;

	std::list<int> li{1, 1, 2, 2, 2, 1, 3};
	dynarray<int> const expect{1, 2, 1, 3};
	dynarray<int> uniqueTest;
	uniqueTest.assign_range(li);

	erase_adjacent_dup(li);
	EXPECT_EQ(4U, li.size());
	erase_adjacent_dup(uniqueTest);
	EXPECT_FALSE(uniqueTest != expect);
}

TEST(rangeTest, concatToDynarray)
{
	using namespace std::string_view_literals;

	auto body = [] { return "Test"sv; };
	char const header[]{'v', '1', '\n'};
	{
		auto result = oel::concat_to_dynarray(header, body());

		std::string_view v{result.data(), result.size()};
		EXPECT_EQ("v1\nTest"sv, v);
	}

	StatefulAllocator<char> a{7};
	auto result = oel::concat_to_dynarray_with_alloc(a, header, body());

	std::string_view v{result.data(), result.size()};
	EXPECT_EQ("v1\nTest"sv, v);
	EXPECT_EQ(7, result.get_allocator().id);
}

TEST(rangeTest, uncheckedCopy)
{
	using L = std::list<std::string>;
	L li{"aa", "bb"};
	std::array<std::string, 2> strDest;
	auto sLast = oel::unchecked_copy(view::move(li), strDest.begin()).in;
	EXPECT_EQ("aa", strDest[0]);
	EXPECT_EQ("bb", strDest[1]);
	EXPECT_TRUE(li.begin()->empty());
	EXPECT_TRUE(std::next(li.begin())->empty());
	EXPECT_TRUE(end(li) == sLast.base());

#if OEL_STD_RANGES
	auto dangling = oel::unchecked_copy(L{}, strDest.begin()).in;
	static_assert(std::is_same_v< decltype(dangling), std::ranges::dangling >);
#endif
}

TEST(rangeTest, copyFit)
{
	{
		std::valarray<int> src(2);
		src[0] = 1;
		src[1] = 2;
		std::valarray<int> dest(2);
		oel::copy_fit(src, dest);
		EXPECT_EQ(1, dest[0]);
		EXPECT_EQ(2, dest[1]);
	}
	oel::dynarray<int> test = { 0, 1, 2, 3, 4 };
	int test2[5];
	constexpr int N = 4;
	test2[N] = -7;
	{
		auto l = oel::copy_fit(test, view::counted(std::begin(test2), N)).in;
		EXPECT_TRUE(std::equal(test.begin(), test.begin() + N, test2));
		EXPECT_EQ(-7, test2[N]);
		EXPECT_EQ(test.begin() + N, l);
	}
	{
		ASSERT_EQ(4, test[N]);
		auto l = oel::copy_fit(test2, test).in;
		EXPECT_EQ(-7, test[N]);
		EXPECT_TRUE(std::end(test2) == l);
	}
	{
		std::list<std::string> li{"aa", "bb"};
		std::array<std::string, 4> strDest;
		auto sLast = oel::copy_fit(view::move(li), strDest).in;
		EXPECT_EQ("aa", strDest[0]);
		EXPECT_EQ("bb", strDest[1]);
		EXPECT_TRUE(li.begin()->empty());
		EXPECT_TRUE(std::next(li.begin())->empty());
		EXPECT_TRUE(end(li) == sLast.base());
	}
	{
		int src[] {1, 2, 3};
		std::array<int, 3> dest;
		auto f = [](int i) { return i + i; };
		auto it = oel::copy_fit(src | view::transform(f) | view::move, dest).in;
		EXPECT_EQ(2, dest[0]);
		EXPECT_EQ(4, dest[1]);
		EXPECT_EQ(6, dest[2]);
		using TI = oel::transform_iterator< decltype(f), int * >;
		static_assert(std::is_same_v< decltype(it), std::move_iterator<TI> >);
		using I = decltype( oel::copy_fit(src | view::transform(f), dest).in );
		static_assert(std::is_same_v<I, TI>);
	}
	std::array<int, 3> dest;
	auto f = [] { return 42; };
	auto it = oel::copy_fit(view::generate(f, 3) | view::move, dest).in;
	EXPECT_EQ(42, dest[0]);
	EXPECT_EQ(42, dest[1]);
	EXPECT_EQ(42, dest[2]);
	static_assert(std::is_same_v< decltype(it), std::move_iterator< oel::generate_iterator< decltype(f) > > >);
}

TEST(rangeTest, copyRangeMutableBeginSize)
{
	int src[1] {1};
	int dest[1];
	auto v = ToMutableBeginSizeView(src);

	oel::unchecked_copy(v, std::begin(dest));
	EXPECT_EQ(1, dest[0]);
	dest[0] = 0;

	oel::copy_fit(v, dest);
	EXPECT_EQ(1, dest[0]);
}
