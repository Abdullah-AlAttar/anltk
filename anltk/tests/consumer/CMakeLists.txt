cmake_minimum_required(VERSION 3.21)
project(anltk_consumer LANGUAGES CXX)

# No CMAKE_CXX_STANDARD on purpose: the anltk target must bring its own requirement.
find_package(anltk 1.1 REQUIRED CONFIG)

add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE anltk::anltk)

enable_testing()
add_test(NAME consumer COMMAND consumer)
