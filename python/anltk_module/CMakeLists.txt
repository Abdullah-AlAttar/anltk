set(PYBIND11_FINDPYTHON ON)
find_package(pybind11 CONFIG REQUIRED)

pybind11_add_module(anltk_pybind anltk/pybind/anltk_pybind.cpp)
target_link_libraries(anltk_pybind PRIVATE anltk::anltk)

install(TARGETS anltk_pybind LIBRARY DESTINATION anltk COMPONENT python)
