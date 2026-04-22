cmake_minimum_required(VERSION 3.21)

project(StrategiumClient
    VERSION 0.1.0
    DESCRIPTION "Qt client for Strategium"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Gui Widgets Network)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Gui Widgets Network)

add_library(strategium_client_lib STATIC
    src/client_types.h
    src/client_state.h
    src/client_state.cpp
    src/network_client.h
    src/network_client.cpp
    src/state_processor.h
    src/state_processor.cpp
    src/map_view.h
    src/map_view.cpp
    src/minimap_widget.h
    src/minimap_widget.cpp
    src/main_window.h
    src/main_window.cpp
)

target_include_directories(strategium_client_lib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(strategium_client_lib
    PUBLIC
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Gui
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Network
)

add_executable(strategium_client
    src/main.cpp
)

target_link_libraries(strategium_client
    PRIVATE
        strategium_client_lib
)

if(MSVC)
    target_compile_options(strategium_client_lib PRIVATE /W4)
else()
    target_compile_options(strategium_client_lib PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Test)

    add_executable(strategium_client_tests
        tests/client_state_test.cpp
    )

    target_include_directories(strategium_client_tests
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src
    )

    target_link_libraries(strategium_client_tests
        PRIVATE
            strategium_client_lib
            Qt${QT_VERSION_MAJOR}::Test
            Qt${QT_VERSION_MAJOR}::Core
            Qt${QT_VERSION_MAJOR}::Gui
            Qt${QT_VERSION_MAJOR}::Widgets
            Qt${QT_VERSION_MAJOR}::Network
    )

    add_test(NAME strategium_client_tests COMMAND strategium_client_tests)
endif()
