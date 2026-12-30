# Two drivers for the scripts and matches: see acceptdriver.h
if(WIN32)
	set(DRIVER acceptdriver.cpp driverparts.cpp)
	set(GAME bomber_objects)
else()
	set(DRIVER coredriver.cpp driverparts.cpp)
	set(GAME bomber_ui)
endif()

if(WIN32)
	copy_sdl3_dlls()

	foreach(test net_test game_test)
		add_executable(${test} ${test}.cpp)
		target_include_directories(${test} PRIVATE ${PROJECT_SOURCE_DIR}/src)
		target_link_libraries(${test} PRIVATE bomber_objects SDL3::SDL3)
		add_test(NAME ${test} COMMAND ${test})
		set_tests_properties(${test} PROPERTIES TIMEOUT 120)
	endforeach()

	# It opens the dialogs of the game.
	target_sources(game_test PRIVATE ${PROJECT_SOURCE_DIR}/src/bomber.rc)
	target_compile_definitions(game_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
	configure_file(unit/scores.dat scores.dat COPYONLY)
endif()

# One test for each acceptance script: see acceptance/README.md
add_executable(bomber_accept bomber_accept.cpp ${DRIVER})
target_include_directories(bomber_accept PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(bomber_accept PRIVATE ${GAME})

if(WIN32)
	add_executable(accept_test accept_test.cpp)
	target_include_directories(accept_test PRIVATE ${PROJECT_SOURCE_DIR}/src)
	add_dependencies(accept_test bomber_accept)
	add_test(NAME accept_test COMMAND accept_test WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/data)
	set_tests_properties(accept_test PROPERTIES TIMEOUT 120)
endif()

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

# Matches and pictures that must stay as they are: see reference/README.md
add_executable(bomber_reference bomber_reference.cpp referencematch.cpp referencepicture.cpp
	picturedriver.cpp picture.cpp samplescreen.cpp textpicture.cpp ${DRIVER}
)
target_include_directories(bomber_reference PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(bomber_reference PRIVATE ${GAME})

if(WIN32)
	# It changes copies of the references: the comparison must fail
	add_executable(reference_test reference_test.cpp picture.cpp)
	target_include_directories(reference_test PRIVATE ${PROJECT_SOURCE_DIR}/src)
	target_link_libraries(reference_test PRIVATE bomber_objects)
	add_dependencies(reference_test bomber_reference)
	add_test(NAME reference_test COMMAND reference_test WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/data)
	set_tests_properties(reference_test PROPERTIES TIMEOUT 120)
endif()

if(NOT WIN32)
	target_sources(bomber_reference PRIVATE ${PROJECT_SOURCE_DIR}/third_party/miniz/miniz.c)
	target_include_directories(bomber_reference PRIVATE ${PROJECT_SOURCE_DIR}/third_party/miniz)
endif()

set(REFERENCES
	match_circus.txt
	match_default.txt
	match_four.txt
	match_oldmap.txt
	match_sudden_death.txt
	match_teams.txt
	match_uneven_steps.txt
	board_circus.png
	board_default.png
	board_oldmap.png
	fight.png
	fight_teams.png
	letters.png
	menu.png
	score_panel.png
	skin_default.png
	sudden_death.png
)
file(GLOB skins CONFIGURE_DEPENDS RELATIVE ${PROJECT_SOURCE_DIR}/data/skins ${PROJECT_SOURCE_DIR}/data/skins/*/sprites.bmp)
foreach(skin ${skins})
	get_filename_component(skin ${skin} DIRECTORY)
	list(APPEND REFERENCES skin_${skin}.png)
endforeach()

set(record)
foreach(file ${REFERENCES})
	get_filename_component(name ${file} NAME_WE)
	add_test(NAME reference.${name}
		COMMAND bomber_reference ../tests/reference/${file} ${CMAKE_CURRENT_BINARY_DIR}
		WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/data
	)
	set_tests_properties(reference.${name} PROPERTIES TIMEOUT 120)
	list(APPEND record COMMAND bomber_reference --record ../tests/reference/${file})
endforeach()

# Replaces the files in reference/. Only on request, never in a build or test
if(WIN32)
	add_custom_target(record_references ${record} WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/data VERBATIM)
endif()
