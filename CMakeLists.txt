cmake_minimum_required(VERSION 3.15)
# C only: the core and tests are C99. include/msdk/msdk.hpp is a header-only
# C++11 wrapper, intentionally not compiled here so this build doesn't
# require a C++ toolchain - consumers compile it as part of their own app.
project(msdk C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

option(MSDK_BUILD_TESTS "Build the host unit test suite" ON)
option(MSDK_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)

add_library(msdk STATIC src/msdk.c)
target_include_directories(msdk
    PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if (MSVC)
    target_compile_options(msdk PRIVATE /W4 $<$<BOOL:${MSDK_WARNINGS_AS_ERRORS}>:/WX>)
else()
    target_compile_options(msdk PRIVATE -Wall -Wextra -Wpedantic
        $<$<BOOL:${MSDK_WARNINGS_AS_ERRORS}>:-Werror>)
endif()

if (MSDK_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
