add_executable(strategium_server)

target_sources(strategium_server
    PRIVATE
        main.cpp
)

target_link_libraries(strategium_server
    PRIVATE
        strategium_lib
        boost_headers
        boost_asio
        boost_bind
)

if(WIN32)
    target_link_libraries(strategium_server PRIVATE ws2_32 mswsock)
endif()

if(MSVC)
    target_compile_options(strategium_server PRIVATE /W4)
else()
    target_compile_options(strategium_server PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(strategium_server PROPERTIES
    OUTPUT_NAME "strategium"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/../config/game_config.json
    ${CMAKE_BINARY_DIR}/bin/game_config.json
    COPYONLY
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/../config/game_config.json
    ${CMAKE_CURRENT_BINARY_DIR}/game_config.json
    COPYONLY
)
