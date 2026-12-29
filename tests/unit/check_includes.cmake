# Fails if a file includes anything but the core and the C++ standard library.
# Usage: cmake -DFOLDER=src/core -P check_includes.cmake
file(GLOB_RECURSE files ${FOLDER}/*)
if(NOT files)
	message(FATAL_ERROR "no file in ${FOLDER}")
endif()

# Names of the standard library have no dot: <windows.h> and <SDL3/SDL.h> do.
set(allowed "^[ \t]*#[ \t]*include[ \t]*(<[a-z_0-9]+>|\"core/[a-z_0-9]+\\.h\")")

foreach(file ${files})
	file(STRINGS ${file} lines REGEX "#[ \t]*(include|import)")
	foreach(line ${lines})
		if(NOT line MATCHES "${allowed}")
			message(SEND_ERROR "${file} must not have: ${line}")
		endif()
	endforeach()
endforeach()
