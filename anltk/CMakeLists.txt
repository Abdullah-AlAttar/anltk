
# utf8proc is linked statically; this stays in this directory scope.
set(BUILD_SHARED_LIBS OFF)

# The long form keeps the dependencies' install rules, which the anltk package needs.
CPMAddPackage(
	NAME utfcpp
	GITHUB_REPOSITORY nemtrif/utfcpp
	VERSION 5.0.2
	EXCLUDE_FROM_ALL NO
)

CPMAddPackage(
	NAME utf8proc
	GITHUB_REPOSITORY JuliaStrings/utf8proc
	VERSION 2.12.0
	EXCLUDE_FROM_ALL NO
)


add_subdirectory(src)


if (ANLTK_BUILD_TESTS)
	add_subdirectory(tests)
endif()


if (ANLTK_BUILD_BIN)
	add_subdirectory(bin)
endif()

if (ANLTK_BUILD_FUZZ)
	add_subdirectory(fuzz_test)
endif()
