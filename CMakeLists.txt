cmake_minimum_required(VERSION 3.28.3)
project(leetcode VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)

# Include FetchContent to download GoogleTest
include(FetchContent)

FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        release-1.10.0
)

# Download and make available
FetchContent_MakeAvailable(googletest)

# Enable testing
enable_testing()

# find_package(GTest REQUIRED)
include(googletest)

message(CMAKE_SYSTEM_NAME = "${CMAKE_SYSTEM_NAME}")

# Always generate debug info
if(MSVC)
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /Zi")
else()
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -p -g")
endif()

add_executable(ouchparser
    src/OuchParserImpl.h
    src/OuchParserImpl.cpp
    src/OuchParser.h
    src/OuchParser.cpp
    src/main.cpp
)

add_executable(ouchparser_test
    src/OuchParserImpl.h
    src/OuchParserImpl.cpp
    src/OuchParser.h
    src/OuchParser.cpp
    src/OuchParserTest.cpp
)

target_link_libraries(ouchparser)
target_link_libraries(ouchparser_test PRIVATE gtest gtest_main)

gtest_discover_tests(ouchparser_test)

install(TARGETS ouchparser ouchparser_test)

install(DIRECTORY data/ DESTINATION ${CMAKE_INSTALL_PREFIX}/bin)


