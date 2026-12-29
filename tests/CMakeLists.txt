foreach(test net_test sound_test game_test)
	add_executable(${test} ${test}.cpp)
	target_include_directories(${test} PRIVATE ${PROJECT_SOURCE_DIR}/src)
	target_link_libraries(${test} PRIVATE bomber_objects)
	add_test(NAME ${test} COMMAND ${test})
	set_tests_properties(${test} PROPERTIES TIMEOUT 120)
endforeach()

# It opens the dialogs of the game.
target_sources(game_test PRIVATE ${PROJECT_SOURCE_DIR}/src/bomber.rc)
