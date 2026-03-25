add_library(strategium_lib STATIC)

target_sources(strategium_lib
    PRIVATE
        world/map.cpp
        world/cell.cpp
        world/world.cpp
        world/unit.cpp
        world/building.cpp
        world/pathfinding.cpp
        core/entity.cpp
        core/player.cpp
        commands/move_command.cpp
        commands/attack_command.cpp
        commands/build_command.cpp
        commands/produce_command.cpp
        commands/cancel_command.cpp
        commands/gather_command.cpp
        commands/dig_command.cpp
        game/game_state.cpp
        game/game_room.cpp
        game/game_manager.cpp
        network/session.cpp
        network/server.cpp
        network/protocol.cpp
        network/delta_state.cpp
)

target_include_directories(strategium_lib
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../include>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${rapidjson_SOURCE_DIR}/include
)

target_link_libraries(strategium_lib
    PRIVATE
        boost_headers
        boost_asio
        boost_bind
)

if(WIN32)
    target_link_libraries(strategium_lib PRIVATE ws2_32 mswsock)
endif()

if(MSVC)
    target_compile_options(strategium_lib PRIVATE /W4)
else()
    target_compile_options(strategium_lib PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(strategium_lib PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)
