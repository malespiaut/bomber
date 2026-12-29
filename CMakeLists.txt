cmake_minimum_required(VERSION 3.20)
project(bomber LANGUAGES C CXX RC)

if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 98)

add_executable(bomber WIN32
	src/ace.cpp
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
	src/pak.cpp
	src/pbz.cpp
	src/plzo.cpp
	src/pucl.cpp
	src/rar.cpp
	src/skins.cpp
	src/son.cpp
	src/voice.cpp
	src/voicestack.cpp
	src/wsdplay.cpp
	src/bomber.rc
	src/cson/cson.cpp
	src/cson/fft4asm.cpp
	src/cson/fourierfloat.cpp
	src/ucl/src/alloc.c
	src/ucl/src/n2d_99.c
	src/ucl/src/n2d_d.c
	src/ucl/src/n2d_ds.c
	src/ucl/src/ucl_init.c
	src/ucl/src/ucl_ptr.c
	src/ucl/src/ucl_str.c
	src/ucl/src/ucl_util.c
)

target_include_directories(bomber PRIVATE src/lzo/include src/ucl/include src/bzip2)

target_compile_definitions(bomber PRIVATE LANG_FR WIN32 _WINDOWS BZ_NO_STDIO)

# The code was written for VC6: MSVC inline assembly, pointer aliasing and
# wrapping integers. Zig debug builds enable UBSan, which would abort the game.
target_compile_options(bomber PRIVATE $<$<COMPILE_LANGUAGE:C,CXX>:
	-fms-extensions
	-fasm-blocks
	-fno-strict-aliasing
	-fwrapv
	-fno-sanitize=undefined
	-Wno-date-time
	-Wno-invalid-source-encoding
>)

target_link_libraries(bomber PRIVATE
	ws2_32 shell32 dinput version winmm comctl32 dxguid
	advapi32 ole32 kernel32 user32 gdi32
)

# zig c++ ignores the -mwindows that WIN32 adds.
target_link_options(bomber PRIVATE -Wl,--subsystem,windows)
