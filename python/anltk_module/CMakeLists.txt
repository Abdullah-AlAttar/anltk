set(PYBIND11_FINDPYTHON ON)
find_package(pybind11 CONFIG REQUIRED)

pybind11_add_module(anltk_pybind
	anltk/pybind/anltk_pybind.cpp
	anltk/pybind/fast.cpp
)
target_link_libraries(anltk_pybind PRIVATE anltk::anltk)
# For the private chars.h.
target_include_directories(anltk_pybind PRIVATE ${PROJECT_SOURCE_DIR}/anltk/src)

install(TARGETS anltk_pybind LIBRARY DESTINATION anltk COMPONENT python)
