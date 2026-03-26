cmake_minimum_required(VERSION 3.16)

project(StrategiumServer
    VERSION 0.1.0
    DESCRIPTION "Multiplayer RTS game server"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

if(WIN32)
    add_definitions(-D_WIN32_WINNT=0x0A00)
endif()

include(FetchContent)

FetchContent_Declare(
    boost
    URL https://github.com/boostorg/boost/releases/download/boost-1.84.0/boost-1.84.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_Declare(
    rapidjson
    GIT_REPOSITORY https://github.com/Tencent/rapidjson.git
    GIT_TAG 24b5e7a8b27f42fa16b96fc70aade9106cf7102f
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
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

set(suppress_warnings "-w")
if(MSVC)
    set(suppress_warnings "/W0")
endif()

FetchContent_MakeAvailable(boost rapidjson)

set(BUILD_TESTING ON CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

if(TARGET boost_headers)
    target_compile_options(boost_headers INTERFACE ${suppress_warnings})
endif()
if(TARGET rapidjson)
    target_compile_options(rapidjson INTERFACE ${suppress_warnings})
endif()

add_subdirectory(lib)
add_subdirectory(app)

enable_testing()
add_subdirectory(tests)
