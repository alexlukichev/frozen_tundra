# Copyright (c) 2026 Alexander Lukichev
# 
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
# 
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
# 
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

cmake_minimum_required(VERSION 3.19)
project(frozen_tundra VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Options
option(FROZEN_TUNDRA_BUILD_TESTS "Build tests for frozen_tundra" OFF)

# frozen_tundra:coroutines library
add_library(frozen_tundra_coroutines INTERFACE)
add_library(frozen_tundra:coroutines ALIAS frozen_tundra_coroutines)
target_include_directories(frozen_tundra_coroutines INTERFACE 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)
target_sources(frozen_tundra_coroutines INTERFACE FILE_SET HEADERS FILES coroutines.h)

# frozen_tundra:scheduled_thread_pool library
add_library(frozen_tundra_scheduled_thread_pool INTERFACE)
add_library(frozen_tundra:scheduled_thread_pool ALIAS frozen_tundra_scheduled_thread_pool)
target_include_directories(frozen_tundra_scheduled_thread_pool INTERFACE 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)
target_sources(frozen_tundra_scheduled_thread_pool INTERFACE FILE_SET HEADERS FILES scheduled_thread_pool.h)

if(FROZEN_TUNDRA_BUILD_TESTS)
    # Add GoogleTest
    include(FetchContent)
    FetchContent_Declare(
      googletest
      GIT_REPOSITORY https://github.com/google/googletest.git
      GIT_TAG        v1.15.2
    )
    # For Windows: Do not override the generator's value of the compiler's runtime library
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    # Add tests if they exist
    enable_testing()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/coroutines_test.cc")
        add_executable(coroutines_test tests/coroutines_test.cc)
        target_link_libraries(coroutines_test PRIVATE frozen_tundra:coroutines GTest::gtest_main)
        add_test(NAME coroutines_test COMMAND coroutines_test)
    endif()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/scheduled_thread_pool_test.cc")
        add_executable(scheduled_thread_pool_test tests/scheduled_thread_pool_test.cc)
        target_link_libraries(scheduled_thread_pool_test PRIVATE frozen_tundra:scheduled_thread_pool GTest::gtest_main)
        add_test(NAME scheduled_thread_pool_test COMMAND scheduled_thread_pool_test)
    endif()
endif()
