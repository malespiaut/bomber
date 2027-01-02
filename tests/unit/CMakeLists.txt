# These tests also run without Windows
foreach(test board_test bomb_test bonus_test bot_test botview_test crates_test death_test keyboard_test keys_test mapfile_test match_test random_test scorefile_test scores_test settings_test suddendeath_test text_test walk_test)
	add_executable(${test} ${test}.cpp)
	target_include_directories(${test} PRIVATE ${PROJECT_SOURCE_DIR}/tests)
	target_link_libraries(${test} PRIVATE bomber_core)
	add_test(NAME ${test} COMMAND ${test} WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
	set_tests_properties(${test} PROPERTIES TIMEOUT 120)
endforeach()

foreach(test address_test changes_test fires_test gate_test messages_test)
	add_executable(${test} ${test}.cpp)
	target_include_directories(${test} PRIVATE ${PROJECT_SOURCE_DIR}/tests)
	target_link_libraries(${test} PRIVATE bomber_net)
	add_test(NAME ${test} COMMAND ${test} WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
	set_tests_properties(${test} PROPERTIES TIMEOUT 120)
endforeach()

foreach(test samematch_test session_test)
	add_executable(${test} ${test}.cpp ${PROJECT_SOURCE_DIR}/tests/memorynetwork.cpp)
	target_include_directories(${test} PRIVATE ${PROJECT_SOURCE_DIR}/tests)
	target_link_libraries(${test} PRIVATE bomber_net)
	add_test(NAME ${test} COMMAND ${test})
	set_tests_properties(${test} PROPERTIES TIMEOUT 300)
endforeach()

add_executable(transport_test transport_test.cpp ${PROJECT_SOURCE_DIR}/tests/badline.cpp ${PROJECT_SOURCE_DIR}/tests/memorynetwork.cpp)
target_include_directories(transport_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_link_libraries(transport_test PRIVATE bomber_net enet)
add_test(NAME transport_test COMMAND transport_test)
set_tests_properties(transport_test PROPERTIES TIMEOUT 120)

# In the build folder: it writes files
add_executable(files_test files_test.cpp)
target_include_directories(files_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(files_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(files_test PRIVATE bomber_platform)
add_test(NAME files_test COMMAND files_test)
set_tests_properties(files_test PROPERTIES TIMEOUT 120)

if(WIN32)
	copy_sdl3_dlls()
endif()
add_executable(sdl_test sdl_test.cpp)
target_include_directories(sdl_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(sdl_test PRIVATE EXPECTED_VERSION="${SDL3_VERSION}" EXPECTED_TTF_VERSION="${SDL3_TTF_VERSION}")
target_link_libraries(sdl_test PRIVATE bomber_core SDL3_ttf::SDL3_ttf SDL3::SDL3)
add_test(NAME sdl_test COMMAND sdl_test)
set_tests_properties(sdl_test PROPERTIES TIMEOUT 120)

add_executable(language_test language_test.cpp ${PROJECT_SOURCE_DIR}/src/lstrings.cpp)
target_include_directories(language_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_link_libraries(language_test PRIVATE bomber_platform SDL3::SDL3)
add_test(NAME language_test COMMAND language_test)
set_tests_properties(language_test PROPERTIES TIMEOUT 120)

# In the build folder: it writes files
add_executable(sound_test sound_test.cpp)
target_include_directories(sound_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(sound_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(sound_test PRIVATE bomber_platform SDL3::SDL3)
add_test(NAME sound_test COMMAND sound_test)
set_tests_properties(sound_test PROPERTIES TIMEOUT 120)

# In the build folder: it writes files
add_executable(drawing_test drawing_test.cpp)
target_include_directories(drawing_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(drawing_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(drawing_test PRIVATE bomber_platform SDL3::SDL3)
add_test(NAME drawing_test COMMAND drawing_test)
set_tests_properties(drawing_test PROPERTIES TIMEOUT 120)

add_executable(controlsscreen_test controlsscreen_test.cpp)
target_include_directories(controlsscreen_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(controlsscreen_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(controlsscreen_test PRIVATE bomber_ui)
add_test(NAME controlsscreen_test COMMAND controlsscreen_test)
set_tests_properties(controlsscreen_test PROPERTIES TIMEOUT 120)

add_executable(keytext_test keytext_test.cpp)
target_include_directories(keytext_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_link_libraries(keytext_test PRIVATE bomber_ui)
add_test(NAME keytext_test COMMAND keytext_test)
set_tests_properties(keytext_test PROPERTIES TIMEOUT 120)

add_executable(mappreview_test mappreview_test.cpp)
target_include_directories(mappreview_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(mappreview_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(mappreview_test PRIVATE bomber_ui)
add_test(NAME mappreview_test COMMAND mappreview_test)
set_tests_properties(mappreview_test PROPERTIES TIMEOUT 120)

add_executable(matchview_test matchview_test.cpp)
target_include_directories(matchview_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(matchview_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(matchview_test PRIVATE bomber_ui)
add_test(NAME matchview_test COMMAND matchview_test)
set_tests_properties(matchview_test PROPERTIES TIMEOUT 120)

add_executable(menu_test menu_test.cpp ${PROJECT_SOURCE_DIR}/tests/samplescreen.cpp)
target_include_directories(menu_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(menu_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(menu_test PRIVATE bomber_ui SDL3::SDL3)
add_test(NAME menu_test COMMAND menu_test)
set_tests_properties(menu_test PROPERTIES TIMEOUT 120)

add_executable(netmatch_test netmatch_test.cpp)
target_include_directories(netmatch_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(netmatch_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(netmatch_test PRIVATE bomber_netmatch)
add_test(NAME netmatch_test COMMAND netmatch_test)
set_tests_properties(netmatch_test PROPERTIES TIMEOUT 120)

# Each screen of the menus in both languages
add_executable(screens_test screens_test.cpp ${PROJECT_SOURCE_DIR}/tests/samplescreen.cpp)
target_include_directories(screens_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(screens_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(screens_test PRIVATE bomber_netmatch)
add_test(NAME screens_test COMMAND screens_test)
set_tests_properties(screens_test PROPERTIES TIMEOUT 120)

add_executable(optionsscreen_test optionsscreen_test.cpp)
target_include_directories(optionsscreen_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(optionsscreen_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(optionsscreen_test PRIVATE bomber_ui)
add_test(NAME optionsscreen_test COMMAND optionsscreen_test)
set_tests_properties(optionsscreen_test PROPERTIES TIMEOUT 120)

# In the build folder: it writes files
add_executable(pickscreen_test pickscreen_test.cpp)
target_include_directories(pickscreen_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(pickscreen_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(pickscreen_test PRIVATE bomber_ui)
add_test(NAME pickscreen_test COMMAND pickscreen_test)
set_tests_properties(pickscreen_test PROPERTIES TIMEOUT 120)

add_executable(messagesscreen_test messagesscreen_test.cpp)
target_include_directories(messagesscreen_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(messagesscreen_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(messagesscreen_test PRIVATE bomber_ui)
add_test(NAME messagesscreen_test COMMAND messagesscreen_test)
set_tests_properties(messagesscreen_test PROPERTIES TIMEOUT 120)

# In the build folder: it writes files
add_executable(configsscreen_test configsscreen_test.cpp)
target_include_directories(configsscreen_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(configsscreen_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(configsscreen_test PRIVATE bomber_ui)
add_test(NAME configsscreen_test COMMAND configsscreen_test)
set_tests_properties(configsscreen_test PROPERTIES TIMEOUT 120)

add_executable(playersscreen_test playersscreen_test.cpp)
target_include_directories(playersscreen_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(playersscreen_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(playersscreen_test PRIVATE bomber_ui)
add_test(NAME playersscreen_test COMMAND playersscreen_test)
set_tests_properties(playersscreen_test PROPERTIES TIMEOUT 120)

add_executable(rulesscreen_test rulesscreen_test.cpp)
target_include_directories(rulesscreen_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(rulesscreen_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(rulesscreen_test PRIVATE bomber_ui)
add_test(NAME rulesscreen_test COMMAND rulesscreen_test)
set_tests_properties(rulesscreen_test PROPERTIES TIMEOUT 120)

# In the build folder: it writes files
add_executable(scoresscreen_test scoresscreen_test.cpp)
target_include_directories(scoresscreen_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(scoresscreen_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(scoresscreen_test PRIVATE bomber_ui)
add_test(NAME scoresscreen_test COMMAND scoresscreen_test)
set_tests_properties(scoresscreen_test PROPERTIES TIMEOUT 120)

add_executable(startscreen_test startscreen_test.cpp)
target_include_directories(startscreen_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(startscreen_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(startscreen_test PRIVATE bomber_ui)
add_test(NAME startscreen_test COMMAND startscreen_test)
set_tests_properties(startscreen_test PROPERTIES TIMEOUT 120)

add_executable(textline_test textline_test.cpp)
target_include_directories(textline_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(textline_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(textline_test PRIVATE bomber_ui)
add_test(NAME textline_test COMMAND textline_test)
set_tests_properties(textline_test PROPERTIES TIMEOUT 120)

add_executable(typedtext_test typedtext_test.cpp)
target_include_directories(typedtext_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_compile_definitions(typedtext_test PRIVATE DATA_FOLDER="${PROJECT_SOURCE_DIR}/data/")
target_link_libraries(typedtext_test PRIVATE bomber_ui)
add_test(NAME typedtext_test COMMAND typedtext_test)
set_tests_properties(typedtext_test PROPERTIES TIMEOUT 120)

add_executable(window_test window_test.cpp)
target_include_directories(window_test PRIVATE ${PROJECT_SOURCE_DIR}/tests)
target_link_libraries(window_test PRIVATE bomber_platform SDL3::SDL3)
add_test(NAME window_test COMMAND window_test)
set_tests_properties(window_test PROPERTIES TIMEOUT 120)
if(WIN32)
	target_link_libraries(window_test PRIVATE gdi32)
	set_tests_properties(window_test PROPERTIES RUN_SERIAL ON) # Another window could cover its own one
endif()

add_test(NAME core_includes
	COMMAND ${CMAKE_COMMAND} -DFOLDER=${PROJECT_SOURCE_DIR}/src/core -P ${CMAKE_CURRENT_SOURCE_DIR}/check_includes.cmake
)

add_test(NAME net_includes
	COMMAND ${CMAKE_COMMAND} -DFOLDER=${PROJECT_SOURCE_DIR}/src/net "-DLAYERS=core|net" -P ${CMAKE_CURRENT_SOURCE_DIR}/check_includes.cmake
)

# The check itself must find the six wrong lines
add_test(NAME core_includes_refused
	COMMAND ${CMAKE_COMMAND} -DFOLDER=${CMAKE_CURRENT_SOURCE_DIR}/wrong_includes -P ${CMAKE_CURRENT_SOURCE_DIR}/check_includes.cmake
)
set_tests_properties(core_includes_refused PROPERTIES
	PASS_REGULAR_EXPRESSION "windows.h.*SDL.h.*ddraw.h.*general.h.*core/../general.h.*HEADER"
	FAIL_REGULAR_EXPRESSION "cstdint;random.h"
)

add_test(NAME texts_used
	COMMAND ${CMAKE_COMMAND} -DFOLDER=${PROJECT_SOURCE_DIR}/src -P ${CMAKE_CURRENT_SOURCE_DIR}/check_texts.cmake
)

# The check itself must find the four texts without use
add_test(NAME texts_used_refused
	COMMAND ${CMAKE_COMMAND} -DFOLDER=${CMAKE_CURRENT_SOURCE_DIR}/unused_texts -P ${CMAKE_CURRENT_SOURCE_DIR}/check_texts.cmake
)
set_tests_properties(texts_used_refused PROPERTIES
	PASS_REGULAR_EXPRESSION "NOWHERE.*IN_LINE.*IN_BLOCK.*START"
	FAIL_REGULAR_EXPRESSION "GOOD;AFTER_STARS"
)

# Real programs. Without Windows: it needs a shell
if(NOT WIN32)
	add_executable(net_node ${PROJECT_SOURCE_DIR}/tests/net_node.cpp ${PROJECT_SOURCE_DIR}/tests/badline.cpp ${PROJECT_SOURCE_DIR}/tests/memorynetwork.cpp)
	target_include_directories(net_node PRIVATE ${PROJECT_SOURCE_DIR}/tests)
	target_link_libraries(net_node PRIVATE bomber_net enet)
	add_test(NAME net_processes COMMAND ${PROJECT_SOURCE_DIR}/tests/net_processes.sh $<TARGET_FILE:net_node>)
	set_tests_properties(net_processes PROPERTIES TIMEOUT 120)
endif()
