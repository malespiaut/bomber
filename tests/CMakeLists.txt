foreach(test net_test sound_test game_test)
	add_executable(${test} ${test}.cpp)
	target_include_directories(${test} PRIVATE ${PROJECT_SOURCE_DIR}/src)
	target_link_libraries(${test} PRIVATE bomber_objects)
	add_test(NAME ${test} COMMAND ${test})
	set_tests_properties(${test} PROPERTIES TIMEOUT 120)
endforeach()

# It opens the dialogs of the game.
target_sources(game_test PRIVATE ${PROJECT_SOURCE_DIR}/src/bomber.rc)

# One test for each acceptance script: see acceptance/README.md
add_executable(bomber_accept bomber_accept.cpp acceptdriver.cpp)
set_target_properties(bomber_accept PROPERTIES CXX_STANDARD 17)
target_include_directories(bomber_accept PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(bomber_accept PRIVATE bomber_objects)

add_executable(accept_test accept_test.cpp)
target_include_directories(accept_test PRIVATE ${PROJECT_SOURCE_DIR}/src)
add_dependencies(accept_test bomber_accept)
add_test(NAME accept_test COMMAND accept_test WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/data)
set_tests_properties(accept_test PROPERTIES TIMEOUT 120)

# Scripts of functions that do not exist yet, without .txt. They must be false
# or unknown. The commit that delivers a function removes its scripts from here.
set(NOT_DELIVERED
)

file(GLOB scripts CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/acceptance acceptance/*.txt)
foreach(script ${NOT_DELIVERED})
	if(NOT ${script}.txt IN_LIST scripts)
		message(FATAL_ERROR "NOT_DELIVERED: there is no script ${script}")
	endif()
endforeach()

foreach(script ${scripts})
	get_filename_component(name ${script} NAME_WE)
	set(mark)
	if(name IN_LIST NOT_DELIVERED)
		set(mark --not-delivered)
	endif()
	add_test(NAME accept.${name}
		COMMAND bomber_accept ${mark} ../tests/acceptance/${script}
		WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/data
	)
	set_tests_properties(accept.${name} PROPERTIES TIMEOUT 120)
	if(mark)
		set_tests_properties(accept.${name} PROPERTIES LABELS not_delivered)
	endif()
endforeach()
