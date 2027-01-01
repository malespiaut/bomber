# Fails if a text of the game is not used in the code. Comments do not count.
# Usage: cmake -DFOLDER=src -P check_texts.cmake
cmake_minimum_required(VERSION 3.20)

file(STRINGS ${FOLDER}/texts.inc texts REGEX "^GAME_TEXT\\(")
if(NOT texts)
	message(FATAL_ERROR "no text in ${FOLDER}/texts.inc")
endif()

file(GLOB_RECURSE files ${FOLDER}/*.cpp ${FOLDER}/*.h)
set(used)
foreach(file ${files})
	file(READ ${file} code)
	string(REGEX REPLACE "//[^\n]*|/[*]([^*]|[*]+[^*/])*[*]+/" "" code "${code}")
	string(REGEX MATCHALL "LSZ_[A-Za-z0-9_]+" names "${code}")
	list(APPEND used ${names})
endforeach()

foreach(text ${texts})
	string(REGEX REPLACE "^GAME_TEXT\\(([A-Za-z0-9_]+).*" "\\1" name "${text}")
	if(NOT LSZ_${name} IN_LIST used)
		message(SEND_ERROR "nothing uses the text ${name}")
	endif()
endforeach()
