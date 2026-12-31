
set(
	ANLTK_SOURCES
	char_maps.cpp
	transliteratation.cpp
	tafqeet.cpp
	tafqit.cpp
	utils.cpp
	preprocessing.cpp
	tokenization.cpp
	jumla.cpp
	unicode_normalization.cpp
	noise.cpp
)

add_library(
	anltk
	STATIC
	${ANLTK_SOURCES}
)
add_library(anltk::anltk ALIAS anltk)

target_compile_features(anltk PUBLIC cxx_std_17)

set_target_properties(
	anltk
	PROPERTIES
	POSITION_INDEPENDENT_CODE ON
	CXX_VISIBILITY_PRESET hidden
)

target_link_libraries(
	anltk
	PUBLIC utf8cpp::utf8cpp
	PRIVATE utf8proc::utf8proc
)

target_include_directories(
	anltk
	PUBLIC
	$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../include>
	$<INSTALL_INTERFACE:include>
)

if (MSVC)
	target_compile_definitions(
		anltk
		PUBLIC
		UTF_CPP_CPLUSPLUS=201703L
	)
	target_compile_options(
		anltk
		PUBLIC
		/utf-8
	)
endif()
