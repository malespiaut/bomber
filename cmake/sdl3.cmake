# Downloads SDL3 and SDL3_ttf and checks them. Gives the targets SDL3::SDL3 and
# SDL3_ttf::SDL3_ttf.
include(FetchContent)

# Extracted files get today's time, so that a new version is built again.
if(POLICY CMP0135)
	cmake_policy(SET CMP0135 NEW)
endif()

set(SDL3_VERSION 3.4.22)
set(SDL3_URL https://github.com/libsdl-org/SDL/releases/download/release-${SDL3_VERSION})
set(SDL3_TTF_VERSION 3.2.2)
set(SDL3_TTF_URL https://github.com/libsdl-org/SDL_ttf/releases/download/release-${SDL3_TTF_VERSION})

if(WIN32)
	FetchContent_Declare(sdl3
		URL ${SDL3_URL}/SDL3-devel-${SDL3_VERSION}-mingw.tar.gz
		URL_HASH SHA256=ae41d22d9ce52214e9d691415caaa1205d9e3eedd0a903a87b0202dba73975c0
	)
	FetchContent_Declare(sdl3_ttf
		URL ${SDL3_TTF_URL}/SDL3_ttf-devel-${SDL3_TTF_VERSION}-mingw.tar.gz
		URL_HASH SHA256=bb57f26787d6a2e108158562feb061fcdf6f68a110f9c8cf9af42ff343d4e41c
	)
	FetchContent_MakeAvailable(sdl3 sdl3_ttf)
	find_package(SDL3 ${SDL3_VERSION} EXACT CONFIG REQUIRED PATHS ${sdl3_SOURCE_DIR}/cmake NO_DEFAULT_PATH)
	find_package(SDL3_ttf ${SDL3_TTF_VERSION} EXACT CONFIG REQUIRED PATHS ${sdl3_ttf_SOURCE_DIR}/cmake NO_DEFAULT_PATH)

	# Every exe needs them in its folder
	function(copy_sdl3_dlls)
		configure_file(${sdl3_SOURCE_DIR}/i686-w64-mingw32/bin/SDL3.dll SDL3.dll COPYONLY)
		configure_file(${sdl3_ttf_SOURCE_DIR}/i686-w64-mingw32/bin/SDL3_ttf.dll SDL3_ttf.dll COPYONLY)
	endfunction()
	return()
endif()

# From source, with only the parts in use: they need no other package.
foreach(part JOYSTICK HAPTIC HIDAPI POWER SENSOR DIALOG TRAY CAMERA GPU
	OPENGL OPENGLES VULKAN KMSDRM X11 WAYLAND OFFSCREEN # The dummy window is enough
	ALSA JACK OSS PIPEWIRE PULSEAUDIO SNDIO
	DBUS IBUS LIBUDEV LIBURING
	SHARED TEST_LIBRARY
)
	set(SDL_${part} OFF)
endforeach()
set(SDL_STATIC ON)
set(SDL_UNIX_CONSOLE_BUILD ON) # No X11 or Wayland on purpose

FetchContent_Declare(sdl3
	URL ${SDL3_URL}/SDL3-${SDL3_VERSION}.tar.gz
	URL_HASH SHA256=60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427
)
FetchContent_MakeAvailable(sdl3)

# SDL3_ttf needs FreeType. The Windows library holds the same version.
foreach(part ZLIB BZIP2 PNG HARFBUZZ BROTLI)
	set(FT_DISABLE_${part} ON)
endforeach()
# FreeType asks for an old CMake, which would refuse it or ignore the lines above.
set(CMAKE_POLICY_VERSION_MINIMUM 3.13)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
FetchContent_Declare(freetype
	URL https://github.com/freetype/freetype/archive/refs/tags/VER-2-13-2.tar.gz
	URL_HASH SHA256=427201f5d5151670d05c1f5b45bef5dda1f2e7dd971ef54f0feaaa7ffd2ab90c
)
FetchContent_MakeAvailable(freetype)

# find_package(Freetype) keeps this target, and does not search the system.
add_library(Freetype::Freetype ALIAS freetype)
set(FREETYPE_LIBRARY freetype)
set(FREETYPE_INCLUDE_DIR_ft2build ${freetype_SOURCE_DIR}/include)
set(FREETYPE_INCLUDE_DIR_freetype2 ${freetype_SOURCE_DIR}/include)

# It places accents that are letters of their own. Same version as in the Windows library, too.
FetchContent_Declare(harfbuzz
	URL https://github.com/harfbuzz/harfbuzz/releases/download/8.5.0/harfbuzz-8.5.0.tar.xz
	URL_HASH SHA256=77e4f7f98f3d86bf8788b53e6832fb96279956e1c3961988ea3d4b7ca41ddc27
	SOURCE_SUBDIR none # Only one file to build
)
FetchContent_MakeAvailable(harfbuzz)
add_library(harfbuzz STATIC ${harfbuzz_SOURCE_DIR}/src/harfbuzz.cc)
target_compile_definitions(harfbuzz PRIVATE HAVE_FREETYPE=1)
target_include_directories(harfbuzz PUBLIC ${harfbuzz_SOURCE_DIR}/src)
target_link_libraries(harfbuzz PUBLIC freetype)
add_library(harfbuzz::harfbuzz ALIAS harfbuzz)
set(harfbuzz_LIBRARY harfbuzz)
set(harfbuzz_INCLUDE_PATH ${harfbuzz_SOURCE_DIR}/src)

set(SDLTTF_PLUTOSVG OFF)
set(BUILD_SHARED_LIBS OFF)
FetchContent_Declare(sdl3_ttf
	URL ${SDL3_TTF_URL}/SDL3_ttf-${SDL3_TTF_VERSION}.tar.gz
	URL_HASH SHA256=63547d58d0185c833213885b635a2c0548201cc8f301e6587c0be1a67e1e045d
)
FetchContent_MakeAvailable(sdl3_ttf)
