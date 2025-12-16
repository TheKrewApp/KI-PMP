cmake_minimum_required(VERSION 3.22)

project(
	treachery_server
	VERSION "0.0.1"
	DESCRIPTION "Magic The Gathering Treachery Server"
	LANGUAGES CXX
)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Set the C++ standard to C++23
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

message(STATUS "CMAKE_CURRENT_SOURCE_DIR is: ${CMAKE_CURRENT_SOURCE_DIR}")

add_subdirectory(src)

add_custom_target(clean_keep_bin
    COMMAND ${CMAKE_COMMAND} -E echo "Cleaning build folder except treachery_server and treachery_server.sha256"
    COMMAND find ${CMAKE_BINARY_DIR} -type f ! -name 'treachery_server' ! -name 'treachery_server.sha256' -delete
    COMMAND find ${CMAKE_BINARY_DIR} -type d -empty -delete
)
