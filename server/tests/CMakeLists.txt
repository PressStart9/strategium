add_executable(strategium_tests)

target_sources(strategium_tests
    PRIVATE
        cell_test.cpp
        map_test.cpp
        entity_test.cpp
        unit_test.cpp
        game_state_test.cpp
        command_test.cpp
)

target_include_directories(strategium_tests
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
        ${rapidjson_SOURCE_DIR}/include
)

target_link_libraries(strategium_tests
    PRIVATE
        strategium_lib
        gtest_main
)

if(WIN32)
    target_link_libraries(strategium_tests PRIVATE ws2_32 mswsock)
endif()

if(MSVC)
    target_compile_options(strategium_tests PRIVATE /W4)
else()
    target_compile_options(strategium_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(strategium_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/tests
)

include(GoogleTest)
gtest_discover_tests(strategium_tests)

add_subdirectory(integration)
