# Downloads ENet, checks it and builds it on both systems. Gives the target enet.
include(FetchContent)

# Extracted files get today's time, so that a new version is built again.
if(POLICY CMP0135)
	cmake_policy(SET CMP0135 NEW)
endif()

FetchContent_Declare(enet
	URL https://github.com/lsalzman/enet/archive/refs/tags/v1.3.18.tar.gz
	URL_HASH SHA256=28603c895f9ed24a846478180ee72c7376b39b4bb1287b73877e5eae7d96b0dd
)
FetchContent_MakeAvailable(enet)

# A warning in its headers is not ours
target_include_directories(enet SYSTEM INTERFACE ${enet_SOURCE_DIR}/include)
# It counts from null pointers on purpose, which a debug build of Zig would stop
target_compile_options(enet PRIVATE -w -fno-sanitize=undefined)
