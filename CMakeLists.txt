cmake_minimum_required(VERSION 3.21...4.5)

file(STRINGS python/anltk_module/anltk/version.py ANLTK_VERSION_LINE REGEX "__version__")
string(REGEX REPLACE ".*\"([^\"]+)\".*" "\\1" ANLTK_VERSION "${ANLTK_VERSION_LINE}")

project(
  anltk
  VERSION ${ANLTK_VERSION}
  LANGUAGES C CXX
)


if(PROJECT_SOURCE_DIR STREQUAL PROJECT_BINARY_DIR)
  message(
    FATAL_ERROR
      "In-source builds not allowed. Please make a new directory (called a build directory) and run CMake from there."
  )
endif()

get_property(ANLTK_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(PROJECT_IS_TOP_LEVEL AND NOT ANLTK_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(ANLTK_BUILD_TESTS "Build the C++ tests" ${PROJECT_IS_TOP_LEVEL})
option(ANLTK_BUILD_BIN "Build the command-line tools" OFF)
option(ANLTK_BUILD_FUZZ "Build the fuzz programs" OFF)
option(ANLTK_BUILD_PYTHON "Build the Python extension module" OFF)

# Must be called in the top directory, or ctest finds no tests there.
if(ANLTK_BUILD_TESTS)
  enable_testing()
endif()

# For editors: clangd finds build/compile_commands.json on its own.
if(PROJECT_IS_TOP_LEVEL)
  set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
endif()

# There are no C++20 modules here, so skip the module dependency scan.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

include(cmake/CPM.cmake)

add_subdirectory(anltk)

if(ANLTK_BUILD_PYTHON)
  add_subdirectory(python/anltk_module)
endif()

