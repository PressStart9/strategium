add_executable(strategium_integration_tests)

target_sources(strategium_integration_tests
    PRIVATE
        integration/component_integration_test.cpp
        integration/subsystem_integration_test.cpp
        integration/end_to_end_test.cpp
        integration/network_protocol_test.cpp
        integration/network_server_test.cpp
)

target_include_directories(strategium_integration_tests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${rapidjson_SOURCE_DIR}/include
        integration
)

target_link_libraries(strategium_integration_tests
    PRIVATE
        strategium_lib
        gtest_main
        boost_headers
        boost_asio
        boost_bind
)

if(WIN32)
    target_link_libraries(strategium_integration_tests PRIVATE ws2_32 mswsock)
endif()

if(MSVC)
    target_compile_options(strategium_integration_tests PRIVATE /W4)
else()
    target_compile_options(strategium_integration_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(strategium_integration_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin/tests
)

include(GoogleTest)
gtest_discover_tests(strategium_integration_tests)
