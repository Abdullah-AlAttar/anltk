
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

set(
	ANLTK_SOURCES
	char_maps.cpp
	transliteratation.cpp
	tafqit.cpp
	tafqit/grammar.cpp
	tafqit/lexicon.cpp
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

target_compile_features(anltk PUBLIC cxx_std_20)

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
	$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

if (MSVC)
	target_compile_definitions(
		anltk
		PUBLIC
		UTF_CPP_CPLUSPLUS=202002L
	)
	target_compile_options(
		anltk
		PUBLIC
		/utf-8
	)
endif()


set(ANLTK_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/anltk)

install(TARGETS anltk EXPORT anltkTargets ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY ../include/anltk DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT anltkTargets NAMESPACE anltk:: DESTINATION ${ANLTK_CMAKE_DIR})

configure_package_config_file(
	${PROJECT_SOURCE_DIR}/cmake/anltkConfig.cmake.in
	${CMAKE_CURRENT_BINARY_DIR}/anltkConfig.cmake
	INSTALL_DESTINATION ${ANLTK_CMAKE_DIR}
)
write_basic_package_version_file(
	${CMAKE_CURRENT_BINARY_DIR}/anltkConfigVersion.cmake
	COMPATIBILITY SameMajorVersion
)
configure_file(${PROJECT_SOURCE_DIR}/cmake/anltk.pc.in ${CMAKE_CURRENT_BINARY_DIR}/anltk.pc @ONLY)

install(
	FILES
	${CMAKE_CURRENT_BINARY_DIR}/anltkConfig.cmake
	${CMAKE_CURRENT_BINARY_DIR}/anltkConfigVersion.cmake
	DESTINATION ${ANLTK_CMAKE_DIR}
)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/anltk.pc DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
