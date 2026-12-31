# These read standard input, so they are not registered as tests.
foreach(fuzz_target remove_diac_fuzz split_fuzz)
	add_executable(${fuzz_target} ${fuzz_target}.cpp)
	target_link_libraries(${fuzz_target} PRIVATE anltk::anltk)
endforeach()
