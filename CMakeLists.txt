cmake_minimum_required(VERSION 3.20)
project(wood_opensees LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(WOOD_OPENSEES_LAPACK_FALLBACK
       "Use the small built-in LU routines instead of a system LAPACK" OFF)
option(WOOD_OPENSEES_BUILD_TUTORIALS "Build the tutorials" ON)
option(WOOD_OPENSEES_BUILD_TESTS "Build the tests" ON)

# -----------------------------------------------------------------------------
# 1. Get the OpenSees source code.
#
# We download one fixed commit, so everybody builds against the same code.
# To use a checkout you already have instead (no download):
#   cmake -B build -DFETCHCONTENT_SOURCE_DIR_OPENSEES=/path/to/OpenSees
#
# SOURCE_SUBDIR points to a folder that does not exist on purpose: we only want
# the source files, not OpenSees' own (large) CMake build with Tcl, HDF5, ...
# -----------------------------------------------------------------------------
set(OPENSEES_COMMIT 72bb3211fbb8acbae2dd7725c2bfcfbc9bf7bb42)  # master, 2026-12-02
include(FetchContent)
FetchContent_Declare(opensees
  URL https://github.com/OpenSees/OpenSees/archive/${OPENSEES_COMMIT}.tar.gz
  SOURCE_SUBDIR do-not-add-opensees-cmake
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(opensees)
set(OPENSEES_DIR ${opensees_SOURCE_DIR})
message(STATUS "OpenSees sources: ${OPENSEES_DIR}")

# -----------------------------------------------------------------------------
# 2. opensees_core: the part of OpenSees we use, compiled as a static library.
# -----------------------------------------------------------------------------
include(cmake/opensees_sources.cmake)
list(TRANSFORM OPENSEES_CORE_SOURCES PREPEND ${OPENSEES_DIR}/)
list(TRANSFORM OPENSEES_CORE_INCLUDE_DIRS PREPEND ${OPENSEES_DIR}/)

add_library(opensees_core STATIC
  ${OPENSEES_CORE_SOURCES}
  src/opensees_glue/opensees_glue.cpp)
target_include_directories(opensees_core SYSTEM PUBLIC ${OPENSEES_CORE_INCLUDE_DIRS})

if(WIN32)
  target_compile_definitions(opensees_core PUBLIC _CRT_SECURE_NO_WARNINGS NOMINMAX)
else()
  target_compile_definitions(opensees_core PUBLIC _LINUX _UNIX)
endif()

# OpenSees is old code with many warnings; they are not ours to fix.
if(MSVC)
  target_compile_options(opensees_core PRIVATE /w /bigobj)
else()
  target_compile_options(opensees_core PRIVATE -w)
endif()

# LAPACK (used by OpenSees' Matrix::Solve / Matrix::Invert)
if(NOT WOOD_OPENSEES_LAPACK_FALLBACK)
  find_package(LAPACK QUIET)
  if(NOT LAPACK_FOUND)
    message(STATUS "No LAPACK found: using the built-in fallback LU routines")
    set(WOOD_OPENSEES_LAPACK_FALLBACK ON)
  endif()
endif()
if(WOOD_OPENSEES_LAPACK_FALLBACK)
  target_sources(opensees_core PRIVATE src/opensees_glue/lapack_fallback.cpp)
else()
  message(STATUS "Using LAPACK: ${LAPACK_LIBRARIES}")
  target_link_libraries(opensees_core PUBLIC ${LAPACK_LIBRARIES})
endif()

# -----------------------------------------------------------------------------
# 3. wood: our own helpers (timber grades, sections, a small Model class).
# -----------------------------------------------------------------------------
add_library(wood STATIC src/wood/model.cpp)
target_include_directories(wood PUBLIC src)
target_link_libraries(wood PUBLIC opensees_core)
if(MSVC)
  target_compile_options(wood PRIVATE /W4)
else()
  target_compile_options(wood PRIVATE -Wall -Wextra)
endif()

# -----------------------------------------------------------------------------
# 4. Tutorials and tests. Each tutorial is also a test: it compares OpenSees
#    with the hand calculation and exits with an error if they disagree.
# -----------------------------------------------------------------------------
if(WOOD_OPENSEES_BUILD_TESTS)
  enable_testing()
endif()

if(WOOD_OPENSEES_BUILD_TUTORIALS)
  foreach(t 01_cantilever 02_simply_supported 03_shear_deformation)
    add_executable(${t} tutorials/${t}/main.cpp)
    target_link_libraries(${t} PRIVATE wood)
    if(WOOD_OPENSEES_BUILD_TESTS)
      add_test(NAME tutorial_${t} COMMAND ${t})
    endif()
  endforeach()
endif()

if(WOOD_OPENSEES_BUILD_TESTS)
  add_executable(test_lapack_fallback tests/test_lapack_fallback.cpp
                                      src/opensees_glue/lapack_fallback.cpp)
  add_test(NAME lapack_fallback COMMAND test_lapack_fallback)
endif()
