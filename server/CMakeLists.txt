cmake_minimum_required(VERSION 3.16)
project(StrategiumServer VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
add_definitions(-D_WIN32_WINNT=0x0A00)

include(FetchContent)

FetchContent_Declare(
    boost
    URL https://github.com/boostorg/boost/releases/download/boost-1.84.0/boost-1.84.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_Declare(
    rapidjson
    GIT_REPOSITORY https://github.com/Tencent/rapidjson.git
    GIT_TAG master
)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    EXCLUDE_FROM_ALL
)

set(BOOST_ENABLE_CMAKE ON CACHE BOOL "Enable Boost CMake support")
set(BOOST_INCLUDE_LIBRARIES "asio;bind;system" CACHE STRING "Boost libraries to include")

set(RAPIDJSON_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(RAPIDJSON_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(RAPIDJSON_BUILD_DOC OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(boost rapidjson)

set(BUILD_TESTING ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

set(SERVER_SOURCES
    src/main.cpp
    src/world/map.cpp
    src/world/cell.cpp
    src/world/world.cpp
    src/world/unit.cpp
    src/world/building.cpp
    src/world/pathfinding.cpp
    src/core/entity.cpp
    src/core/player.cpp
    src/commands/move_command.cpp
    src/commands/attack_command.cpp
    src/commands/build_command.cpp
    src/commands/produce_command.cpp
    src/commands/cancel_command.cpp
    src/commands/gather_command.cpp
    src/commands/dig_command.cpp
    src/game/game_state.cpp
    src/game/game_room.cpp
    src/game/game_manager.cpp
    src/network/session.cpp
    src/network/server.cpp
    src/network/protocol.cpp
    src/network/delta_state.cpp
)

set(SERVER_HEADERS
    include/strategium/core/entity.h
    include/strategium/core/player.h
    include/strategium/core/command.h
    include/strategium/core/types.h
    include/strategium/commands/commands.h
    include/strategium/commands/move_command.h
    include/strategium/commands/attack_command.h
    include/strategium/commands/build_command.h
    include/strategium/commands/produce_command.h
    include/strategium/commands/cancel_command.h
    include/strategium/commands/gather_command.h
    include/strategium/commands/dig_command.h
    include/strategium/world/cell.h
    include/strategium/world/map.h
    include/strategium/world/world.h
    include/strategium/world/unit.h
    include/strategium/world/building.h
    include/strategium/world/pathfinding.h
    include/strategium/game/game_state.h
    include/strategium/game/game_room.h
    include/strategium/game/game_manager.h
    include/strategium/network/session.h
    include/strategium/network/server.h
    include/strategium/network/protocol.h
    include/strategium/network/delta_state.h
)

add_executable(${PROJECT_NAME} ${SERVER_SOURCES} ${SERVER_HEADERS})

target_include_directories(${PROJECT_NAME}
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${rapidjson_SOURCE_DIR}/include
)

target_link_libraries(${PROJECT_NAME}
    PRIVATE
        boost_headers
        boost_asio
        boost_bind
)

if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE ws2_32 mswsock)
endif()

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/config/game_config.json
    ${CMAKE_CURRENT_BINARY_DIR}/game_config.json
    COPYONLY
)

enable_testing()

set(TEST_SOURCES
    tests/cell_test.cpp
    tests/map_test.cpp
    tests/resources_test.cpp
    tests/entity_test.cpp
    tests/unit_test.cpp
    tests/game_state_test.cpp
    tests/command_test.cpp
)

add_executable(${PROJECT_NAME}_tests
    ${TEST_SOURCES}
    src/world/map.cpp
    src/world/cell.cpp
    src/world/world.cpp
    src/world/unit.cpp
    src/world/building.cpp
    src/world/pathfinding.cpp
    src/core/entity.cpp
    src/core/player.cpp
    src/commands/move_command.cpp
    src/commands/attack_command.cpp
    src/commands/build_command.cpp
    src/commands/produce_command.cpp
    src/commands/cancel_command.cpp
    src/commands/gather_command.cpp
    src/commands/dig_command.cpp
    src/game/game_state.cpp
    src/game/game_room.cpp
)

target_include_directories(${PROJECT_NAME}_tests
    PRIVATE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        ${rapidjson_SOURCE_DIR}/include
)

target_link_libraries(${PROJECT_NAME}_tests
    PRIVATE
        gtest_main
        boost_headers
        boost_asio
        boost_bind
)

if(WIN32)
    target_link_libraries(${PROJECT_NAME}_tests PRIVATE ws2_32 mswsock)
endif()

if(MSVC)
    target_compile_options(${PROJECT_NAME}_tests PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME}_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(${PROJECT_NAME}_integration_tests
    tests/integration/component_integration_test.cpp
    tests/integration/subsystem_integration_test.cpp
    tests/integration/end_to_end_test.cpp
    tests/integration/network_protocol_test.cpp
    tests/integration/network_server_test.cpp
    src/world/map.cpp
    src/world/cell.cpp
    src/world/world.cpp
    src/world/unit.cpp
    src/world/building.cpp
    src/world/pathfinding.cpp
    src/core/entity.cpp
    src/core/player.cpp
    src/commands/move_command.cpp
    src/commands/attack_command.cpp
    src/commands/build_command.cpp
    src/commands/produce_command.cpp
    src/commands/cancel_command.cpp
    src/commands/gather_command.cpp
    src/commands/dig_command.cpp
    src/game/game_state.cpp
    src/game/game_room.cpp
    src/game/game_manager.cpp
    src/network/server.cpp
    src/network/session.cpp
    src/network/protocol.cpp
    src/network/delta_state.cpp
)

target_include_directories(${PROJECT_NAME}_integration_tests
    PRIVATE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        ${rapidjson_SOURCE_DIR}/include
        tests/integration
)

target_link_libraries(${PROJECT_NAME}_integration_tests
    PRIVATE
        gtest_main
        boost_headers
        boost_asio
        boost_bind
)

if(WIN32)
    target_link_libraries(${PROJECT_NAME}_integration_tests PRIVATE ws2_32 mswsock)
endif()

if(MSVC)
    target_compile_options(${PROJECT_NAME}_integration_tests PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME}_integration_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(GoogleTest)
gtest_discover_tests(${PROJECT_NAME}_tests)
gtest_discover_tests(${PROJECT_NAME}_integration_tests)
