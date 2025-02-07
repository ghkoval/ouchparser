cmake_minimum_required(VERSION 3.28.3)
project(OuchParser VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)

# Include FetchContent to download GoogleTest
include(FetchContent)

FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        release-1.12.1
)

FetchContent_Declare(
  googlemock
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        release-1.12.1
)

FetchContent_Declare(
  benchmark
  GIT_REPOSITORY https://github.com/google/benchmark.git
  GIT_TAG        v1.9.1
)

# Download and make available
#FetchContent_MakeAvailable(googletest)
FetchContent_MakeAvailable(googlemock)
FetchContent_MakeAvailable(benchmark)

# Enable testing
#enable_testing()

# find_package(GTest REQUIRED)
#include(googletest)

message(CMAKE_SYSTEM_NAME = "${CMAKE_SYSTEM_NAME}")

# Always generate debug info
if(MSVC)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /Zi")
else()
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -p -g -Wall -Wextra -Wpedantic -fsanitize=undefined,address -Werror=stringop-overflow")
endif()


# Includes for an application
set(INCLUDE_PREFIX "include/OuchParser")
set(HEADERS
    ${INCLUDE_PREFIX}/OuchParser.h
    ${INCLUDE_PREFIX}/OuchTimer.h
)

set(INCLUDE_TARGET ${PROJECT_NAME}.Include)
add_library(${INCLUDE_TARGET} INTERFACE ${HEADERS})

target_include_directories(${INCLUDE_TARGET}
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

set(STATIC_TARGET ${PROJECT_NAME}.Static)

set(STATIC_SOURCES_PREFIX "src")
set(STATIC_SOURCES
    ${STATIC_SOURCES_PREFIX}/OuchByteSwap.h
    ${STATIC_SOURCES_PREFIX}/OuchParser.cpp
    ${STATIC_SOURCES_PREFIX}/OuchParserImpl.cpp
    ${STATIC_SOURCES_PREFIX}/OuchParserImpl.h
    ${STATIC_SOURCES_PREFIX}/OuchProtocol.h
)

add_library(${STATIC_TARGET} STATIC ${STATIC_SOURCES})

target_link_libraries(${STATIC_TARGET}
    PUBLIC
        ${INCLUDE_TARGET}
 )

# executable
set(EXECUTABLE_TARGET ${PROJECT_NAME})

add_executable(${EXECUTABLE_TARGET} main.cpp)

target_link_libraries(${EXECUTABLE_TARGET}
    PRIVATE
        ${STATIC_TARGET}
)

# unit tests
set(EXECUTABLE_TARGET_TEST ${PROJECT_NAME}.Test)

add_executable(${EXECUTABLE_TARGET_TEST} test/OuchParserTest.cpp)

target_link_libraries(${EXECUTABLE_TARGET_TEST}
    PRIVATE
        ${STATIC_TARGET}
        gtest
        gmock_main
)

#gtest_discover_tests(${PROJECT_NAME}.Test)

# benchmark
set(EXECUTABLE_TARGET_BM ${PROJECT_NAME}.Benchmark)

add_executable(${EXECUTABLE_TARGET_BM} test/OuchParserBenchmark.cpp)

target_link_libraries(${EXECUTABLE_TARGET_BM}
    PRIVATE
        ${STATIC_TARGET}
        benchmark::benchmark
)

# exe installation 
install(TARGETS ${EXECUTABLE_TARGET} ${EXECUTABLE_TARGET_TEST} ${EXECUTABLE_TARGET_BM})
# data installation
install(DIRECTORY data/ DESTINATION ${CMAKE_INSTALL_PREFIX}/bin)


