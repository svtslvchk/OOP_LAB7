cmake_minimum_required(VERSION 3.14)
project(OOP_LAB7)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)

FetchContent_MakeAvailable(googletest)

include_directories(${googletest_SOURCE_DIR}/googletest/include)
include_directories(${googletest_SOURCE_DIR}/googlemock/include)
include_directories(includes)

file(GLOB SOURCE_FILES "src/*.cpp")
add_library(dungeon_lib STATIC ${SOURCE_FILES})

add_executable(main_app main.cpp)
target_link_libraries(main_app PRIVATE dungeon_lib pthread)

enable_testing()

add_executable(run_tests tests/test_main.cpp)
target_link_libraries(run_tests PRIVATE dungeon_lib gtest gtest_main pthread)

include(GoogleTest)
gtest_discover_tests(run_tests)