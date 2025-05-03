cmake_minimum_required(VERSION 3.11)

project(oel-test CXX)

set(CMAKE_CXX_STANDARD 17 CACHE STRING "C++ standard to use, minimum 17")

option(MEM_BOUND_DEBUG "Set OEL_MEM_BOUND_DEBUG_LVL=2" off)


option(BUILD_GMOCK   "" off)
option(INSTALL_GTEST "" off)
option(gtest_force_shared_crt "" on)

include(FetchContent)
FetchContent_Declare(
	googletest
	URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)
FetchContent_MakeAvailable(googletest)


add_executable(oel-test
	dynarray_construct_assignop_swap_gtest.cpp
	dynarray_mutate_gtest.cpp
	dynarray_other_gtest.cpp
	forward_decl_test.cpp
	gtest_mem_main.cpp
	range_algo_gtest.cpp
	util_gtest.cpp
	view_gtest.cpp
	incl_allocator.cpp
	incl_dynarray.cpp
	incl_pmr.cpp
	incl_range_algo.cpp
	incl_util.cpp
	incl_view_counted.cpp
	incl_view_generate.cpp
	incl_view_move.cpp
	incl_view_owning.cpp
	incl_view_repeat.cpp
	incl_view_subrange.cpp
	incl_view_transform.cpp
	incl_view_value_init.cpp
	incl_view_zip_transform.cpp
)

target_include_directories(oel-test PRIVATE
	${CMAKE_SOURCE_DIR}/..
)

if(MEM_BOUND_DEBUG)
	add_definitions(-D OEL_MEM_BOUND_DEBUG_LVL=2)
endif()
if(MSVC)
	target_compile_options(oel-test PRIVATE /W4)
else()
	if(MEM_BOUND_DEBUG)
		target_compile_options(oel-test PRIVATE -fno-strict-aliasing)
	endif()
	target_compile_options(oel-test PRIVATE -Wall -Wextra -Wold-style-cast -Wshadow -Wconversion -Wno-sign-conversion)
	if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
		target_compile_options(oel-test PRIVATE -Wno-c++23-extensions)
	endif()
endif()


target_link_libraries(oel-test GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(oel-test)
