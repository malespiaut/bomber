# Downloads SDL3 and checks it. Gives the target SDL3::SDL3.
include(FetchContent)

# Extracted files get today's time, so that a new version is built again.
if(POLICY CMP0135)
	cmake_policy(SET CMP0135 NEW)
endif()

set(SDL3_VERSION 3.4.22)
set(SDL3_URL https://github.com/libsdl-org/SDL/releases/download/release-${SDL3_VERSION})

if(WIN32)
	FetchContent_Declare(sdl3
		URL ${SDL3_URL}/SDL3-devel-${SDL3_VERSION}-mingw.tar.gz
		URL_HASH SHA256=ae41d22d9ce52214e9d691415caaa1205d9e3eedd0a903a87b0202dba73975c0
	)
	FetchContent_MakeAvailable(sdl3)
	find_package(SDL3 ${SDL3_VERSION} EXACT CONFIG REQUIRED PATHS ${sdl3_SOURCE_DIR}/cmake NO_DEFAULT_PATH)
	set(SDL3_DLL ${sdl3_SOURCE_DIR}/i686-w64-mingw32/bin/SDL3.dll) # Every exe needs it in its folder
	return()
endif()

# From source, with only the parts in use: they need no other package.
foreach(part VIDEO JOYSTICK HAPTIC HIDAPI POWER SENSOR DIALOG TRAY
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
