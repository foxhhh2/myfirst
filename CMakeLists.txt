cmake_minimum_required(VERSION 4.2.3)
project(server)
set(CMAKE_CXX_STANDARD 20)

set(CMAKE_VERBOSE_MAKEFILE ON)
set(CMAKE_BUILD_TYPE Debug)

include_directories(server)

file(GLOB LIB_SRC ${PROJECT_SOURCE_DIR}/server/*.cpp)

set(TEST_SRC test/test.cpp)
set(LIBRARY_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/lib)
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)

add_library(log SHARED ${LIB_SRC})
#add_library(server STATIC ${LIB_SRC})

link_directories(lib)
add_executable(test ${TEST_SRC})
target_link_libraries(test log)
