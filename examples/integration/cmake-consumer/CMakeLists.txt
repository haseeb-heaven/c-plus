cmake_minimum_required(VERSION 3.20)
project(cplus_consumer LANGUAGES NONE)

# An ordinary CMake project that consumes the C+ SDK.  The SDK ships
# lib/cmake/cplus/cplus-config.cmake, so the toolchain is located through
# CMAKE_PREFIX_PATH (or -DCPLUS_ROOT=<prefix>) instead of a hardcoded path.
# See docs/INTEGRATING.md for the full sequence.
if(DEFINED CPLUS_ROOT AND NOT "${CPLUS_ROOT}" STREQUAL "")
  list(APPEND CMAKE_PREFIX_PATH "${CPLUS_ROOT}")
endif()
find_package(cplus CONFIG REQUIRED)

message(STATUS "C+ ${CPLUS_VERSION} driver: ${CPLUS_DRIVER}")

# Compiles src/hello.cp through the packaged driver into build/hello.
cplus_add_executable(hello src/hello.cp)
