find_path(UWS_INCLUDE_DIR
    NAMES App.h
    PATHS /usr/include/uWebSockets
)

message(STATUS "CMAKE_CURRENT_SOURCE_DIR is: ${CMAKE_CURRENT_SOURCE_DIR}")


if(NOT UWS_INCLUDE_DIR)
    message(FATAL_ERROR "uWebSockets header not found! Please install uWebSockets and verify its headers are in /usr/include/uWebSockets.")
endif()

find_package(ZLIB REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(SQLite3 REQUIRED)
find_library(USOCKETS_LIBRARY NAMES usockets PATHS /usr/lib /usr/local/lib)

if(NOT USOCKETS_LIBRARY)
    message(FATAL_ERROR "usockets library not found! Install usockets or clone/build it manually.")
endif()

add_executable(treachery_server
    main.cpp
    version.hpp
    log/log.hpp
    game/game.hpp
    game/game.cpp
    config/tilde.hpp
    config/cfg.hpp
    config/cfg.cpp
    message/message.hpp
    message/message.cpp
    message/response.hpp
    message/request.hpp
    internal/player.hpp
    internal/player.cpp
    internal/lobby.hpp
    internal/lobby.cpp
    threads/cleaner.hpp
    threads/cleaner.cpp
    database/database.hpp
    database/database.cpp
)

target_include_directories(treachery_server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_include_directories(treachery_server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${UWS_INCLUDE_DIR})
target_link_libraries(treachery_server
    PRIVATE
    ${USOCKETS_LIBRARY}
    ZLIB::ZLIB
    OpenSSL::SSL
    OpenSSL::Crypto
    SQLite::SQLite3
)

set_target_properties(treachery_server PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)


add_custom_command(
    OUTPUT ${CMAKE_BINARY_DIR}/treachery_server.sha256
    COMMAND sha256sum ${CMAKE_BINARY_DIR}/treachery_server > ${CMAKE_BINARY_DIR}/treachery_server.sha256
    DEPENDS treachery_server
    COMMENT "Generating SHA256 hash for treachery_server"
)



add_custom_target(hash ALL DEPENDS ${CMAKE_BINARY_DIR}/treachery_server.sha256)

# Locate and copy the shared libraries to the build directory
find_library(USOCKETS_SO
    NAMES libusockets.so
    PATHS /usr/local/lib /usr/lib /lib
)

find_library(USOCKETS_SO_VERSIONED
    NAMES libusockets.so.0.8.8
    PATHS /usr/local/lib /usr/lib /lib
)

if(NOT USOCKETS_SO)
    message(FATAL_ERROR "libusockets.so not found! Please specify its location.")
endif()

if(NOT USOCKETS_SO_VERSIONED)
    message(FATAL_ERROR "libusockets.so.0.8.8 not found! Please specify its location.")
endif()

configure_file(
    ${USOCKETS_SO}
    ${CMAKE_BINARY_DIR}/libusockets.so
    COPYONLY
)

configure_file(
    ${USOCKETS_SO_VERSIONED}
    ${CMAKE_BINARY_DIR}/libusockets.so.0.8.8
    COPYONLY
)
