set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86)

find_program(ZIG zig REQUIRED)

set(CMAKE_C_COMPILER "${ZIG}" cc)
set(CMAKE_CXX_COMPILER "${ZIG}" c++)
set(CMAKE_C_COMPILER_TARGET x86-windows-gnu)
set(CMAKE_CXX_COMPILER_TARGET x86-windows-gnu)

# CMake does not accept a two-word resource compiler.
set(CMAKE_RC_COMPILER "${ZIG}")
set(CMAKE_RC_COMPILE_OBJECT "<CMAKE_RC_COMPILER> rc /:output-format coff /:target x86 <DEFINES> <INCLUDES> <FLAGS> /fo <OBJECT> <SOURCE>")

# Runs the tests when building on another system.
find_program(WINE wine)
if(WINE AND NOT CMAKE_HOST_WIN32)
	set(CMAKE_CROSSCOMPILING_EMULATOR "${WINE}")
endif()
