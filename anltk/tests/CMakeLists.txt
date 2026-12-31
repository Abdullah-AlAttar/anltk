CPMAddPackage(
	NAME doctest
	GITHUB_REPOSITORY doctest/doctest
	VERSION 2.5.3
	OPTIONS "DOCTEST_NO_INSTALL ON"
)

include(${doctest_SOURCE_DIR}/scripts/cmake/doctest.cmake)


set(
	ANLTK_TEST_TARGETS
	anltk_char_names_test
	anltk_jumla_test
	anltk_preprocessor_test
	anltk_tafqit_test
	anltk_tokenizer_test
	anltk_transliterator_test
	anltk_unicode_normalization_test
	anltk_utils_test
	anltk_string_utils_test
	anltk_noise_test
	anltk_parity_test
)

foreach(test_target ${ANLTK_TEST_TARGETS})

	add_executable(
		${test_target}
		${test_target}.cpp doctest_main.cpp
	)
	target_link_libraries(
		${test_target}
		PRIVATE
		doctest::doctest
		anltk::anltk
	)

	doctest_discover_tests(${test_target})

endforeach()

# The cases that the C++ tests share with the Python tests.
target_compile_definitions(
	anltk_parity_test
	PRIVATE "ANLTK_PARITY_CASES=\"${CMAKE_CURRENT_SOURCE_DIR}/parity_cases.tsv\""
)
