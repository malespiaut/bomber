# Tests of the core. They also run without Windows
foreach(test random_test)
	add_executable(${test} ${test}.cpp)
	target_include_directories(${test} PRIVATE ${PROJECT_SOURCE_DIR}/tests)
	target_link_libraries(${test} PRIVATE bomber_core)
	add_test(NAME ${test} COMMAND ${test} WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
	set_tests_properties(${test} PROPERTIES TIMEOUT 120)
endforeach()
