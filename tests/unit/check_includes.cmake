# Fails if a file includes anything but the C++ standard library and the given
# layers, which are separated by |. Without any: the core.
# Usage: cmake -DFOLDER=src/net "-DLAYERS=core|net" -P check_includes.cmake
if(NOT LAYERS)
	set(LAYERS core)
endif()
file(GLOB_RECURSE files ${FOLDER}/*)
if(NOT files)
	message(FATAL_ERROR "no file in ${FOLDER}")
endif()

# Names of the standard library have no dot: <windows.h> and <SDL3/SDL.h> do.
set(allowed "^[ \t]*#[ \t]*include[ \t]*(<[a-z_0-9]+>|\"(${LAYERS})/[a-z_0-9]+\\.h\")")

foreach(file ${files})
	file(STRINGS ${file} lines REGEX "#[ \t]*(include|import)")
	foreach(line ${lines})
		# The only file that knows ENet
		if(file MATCHES "/src/net/enettransport\\.cpp$" AND line STREQUAL "#include <enet/enet.h>")
			continue()
		endif()
		if(NOT line MATCHES "${allowed}")
			message(SEND_ERROR "${file} must not have: ${line}")
		endif()
	endforeach()
endforeach()
