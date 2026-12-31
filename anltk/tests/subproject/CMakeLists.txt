cmake_minimum_required(VERSION 3.21)
project(anltk_parent LANGUAGES CXX)

add_subdirectory(../../.. anltk)

if(TARGET anltk_noise_test)
  message(FATAL_ERROR "ANLTK tests must be off in a subproject")
endif()

add_executable(consumer ../consumer/main.cpp)
target_link_libraries(consumer PRIVATE anltk::anltk)

enable_testing()
add_test(NAME consumer COMMAND consumer)
