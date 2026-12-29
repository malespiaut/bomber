cmake_minimum_required(VERSION 3.20)
project(bomber LANGUAGES C CXX RC)

if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 98)

# Shared by the game and its tests.
add_library(bomber_objects OBJECT
	src/aleat.cpp
	src/bomber.cpp
	src/configs.cpp
	src/crypte.cpp
	src/ddutil.cpp
	src/debug.cpp
	src/font.cpp
	src/getdxver.cpp
	src/ia.cpp
	src/loadfile.cpp
	src/maps.cpp
	src/multi.cpp
	src/skins.cpp
	src/son.cpp
	src/voice.cpp
	src/voicestack.cpp
	src/wsdplay.cpp
	src/cson/cson.cpp
	src/cson/fourierfloat.cpp
	third_party/fft4asm/fft4asm.cpp
	third_party/miniz/miniz.c
)

# fft4asm.cpp includes whatfft.h, the codec's choice of FFT, from src/cson.
target_include_directories(bomber_objects PUBLIC
	src/cson
	third_party/fft4asm
	third_party/miniz
)

target_compile_definitions(bomber_objects PUBLIC LANG_FR WIN32 _WINDOWS
	MINIZ_NO_ARCHIVE_APIS
	MINIZ_NO_STDIO
	MINIZ_NO_TIME
	MINIZ_NO_ZLIB_COMPATIBLE_NAMES
)

# The code was written for VC6: MSVC inline assembly, pointer aliasing and
# wrapping integers. Zig debug builds enable UBSan, which would abort the game.
target_compile_options(bomber_objects PUBLIC $<$<COMPILE_LANGUAGE:C,CXX>:
	-fms-extensions
	-fasm-blocks
	-fno-strict-aliasing
	-fwrapv
	-fno-sanitize=undefined
>)

target_link_libraries(bomber_objects PUBLIC
	ws2_32 shell32 dinput version winmm comctl32 dxguid
	advapi32 ole32 kernel32 user32 gdi32
)

add_executable(bomber WIN32 src/bomber.rc)
target_link_libraries(bomber PRIVATE bomber_objects)

# zig c++ ignores the -mwindows that WIN32 adds.
target_link_options(bomber PRIVATE -Wl,--subsystem,windows)

include(CTest)
if(BUILD_TESTING)
	add_subdirectory(tests)
endif()
