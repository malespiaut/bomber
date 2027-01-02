cmake_minimum_required(VERSION 3.20)
project(bomber LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 17)
include(CTest)
include(cmake/sdl3.cmake)
include(cmake/enet.cmake)

# The rules of the game, without Windows. Builds on every system.
add_library(bomber_core STATIC
	src/core/board.cpp
	src/core/bomb.cpp
	src/core/bonus.cpp
	src/core/bot.cpp
	src/core/botview.cpp
	src/core/crates.cpp
	src/core/death.cpp
	src/core/keyboard.cpp
	src/core/keys.cpp
	src/core/mapfile.cpp
	src/core/match.cpp
	src/core/player.cpp
	src/core/random.cpp
	src/core/scorefile.cpp
	src/core/scores.cpp
	src/core/settings.cpp
	src/core/suddendeath.cpp
	src/core/text.cpp
	src/core/walk.cpp
)
target_include_directories(bomber_core PUBLIC src)
target_compile_options(bomber_core
	PRIVATE -Wall -Wextra
	# Joining a product and a sum changes the last bits of a position.
	PUBLIC $<$<COMPILE_LANGUAGE:C,CXX>:-ffp-contract=off>
)

# What the programs of a network match tell each other. Only the rules are below it.
add_library(bomber_net STATIC
	src/net/address.cpp
	src/net/changes.cpp
	src/net/client.cpp
	src/net/enettransport.cpp
	src/net/fires.cpp
	src/net/gate.cpp
	src/net/host.cpp
	src/net/messages.cpp
	src/net/ownplayers.cpp
	src/net/remoteplayers.cpp
	src/net/skintransfer.cpp
)
target_compile_options(bomber_net PRIVATE -Wall -Wextra)
target_link_libraries(bomber_net PUBLIC bomber_core PRIVATE enet)

# Files, drawing, window, sound, and later the rest that depends on the system.
add_library(bomber_platform STATIC
	src/platform/drawing.cpp
	src/platform/files.cpp
	src/platform/language.cpp
	src/platform/sound.cpp
	src/platform/window.cpp
)
target_compile_options(bomber_platform PRIVATE -Wall -Wextra)
target_link_libraries(bomber_platform PUBLIC bomber_core PRIVATE SDL3_ttf::SDL3_ttf SDL3::SDL3)

# What the player sees, drawn through the platform.
add_library(bomber_ui STATIC
	src/lstrings.cpp
	src/ui/configsscreen.cpp
	src/ui/control.cpp
	src/ui/controlview.cpp
	src/ui/controlsscreen.cpp
	src/ui/joinscreen.cpp
	src/ui/keytext.cpp
	src/ui/mappreview.cpp
	src/ui/matchview.cpp
	src/ui/menu.cpp
	src/ui/messagesscreen.cpp
	src/ui/optionsscreen.cpp
	src/ui/pickscreen.cpp
	src/ui/playersscreen.cpp
	src/ui/questionscreen.cpp
	src/ui/rulesscreen.cpp
	src/ui/scoresscreen.cpp
	src/ui/skinpreview.cpp
	src/ui/startscreen.cpp
	src/ui/textline.cpp
	src/ui/typedtext.cpp
)
target_compile_options(bomber_ui PRIVATE -Wall -Wextra)
target_link_libraries(bomber_ui PUBLIC bomber_platform)

# The side of the game in a network match.
add_library(bomber_netmatch STATIC src/netmatch.cpp)
target_compile_options(bomber_netmatch PRIVATE -Wall -Wextra)
target_link_libraries(bomber_netmatch PUBLIC bomber_ui bomber_net)

if(NOT WIN32)
	option(SANITIZE "Stop at bad memory access and undefined behaviour" ON)
	if(SANITIZE)
		set(sanitizers -fsanitize=address,undefined -fno-sanitize-recover=all)
		target_compile_options(bomber_core PUBLIC ${sanitizers})
		target_link_options(bomber_core PUBLIC ${sanitizers})
		target_compile_options(enet PRIVATE -fsanitize=address)
	endif()
endif()

if(BUILD_TESTING)
	add_subdirectory(tests/unit)
endif()

# The rest is the Windows game.
if(NOT WIN32)
	if(BUILD_TESTING)
		add_subdirectory(tests)
	endif()
	return()
endif()
enable_language(RC)

# Shared by the game and its tests.
add_library(bomber_objects OBJECT
	src/bomber.cpp
	src/clock.cpp
	src/configs.cpp
	src/debug.cpp
	src/multi.cpp
	src/windowtext.cpp
	third_party/miniz/miniz.c
)

target_include_directories(bomber_objects PUBLIC third_party/miniz)

target_compile_definitions(bomber_objects PUBLIC WIN32 _WINDOWS
	MINIZ_NO_ARCHIVE_APIS
	MINIZ_NO_STDIO
	MINIZ_NO_TIME
	MINIZ_NO_ZLIB_COMPATIBLE_NAMES
)

# The code was written for VC6: pointer aliasing and wrapping integers. Zig
# debug builds enable UBSan, which would abort the game.
target_compile_options(bomber_objects PUBLIC $<$<COMPILE_LANGUAGE:C,CXX>:
	-fno-strict-aliasing
	-fwrapv
	-fno-sanitize=undefined
>)

target_link_libraries(bomber_objects PUBLIC
	bomber_netmatch
	version ole32 user32
)

add_executable(bomber WIN32 src/bomber.rc)
target_link_libraries(bomber PRIVATE bomber_objects)
copy_sdl3_dlls()

# zig c++ ignores the -mwindows that WIN32 adds.
target_link_options(bomber PRIVATE -Wl,--subsystem,windows)

if(BUILD_TESTING)
	add_subdirectory(tests)
endif()
