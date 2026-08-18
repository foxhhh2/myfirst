cmake_minimum_required(VERSION 4.2.3)
project(server)
set(CMAKE_CXX_STANDARD 20)

set(CMAKE_VERBOSE_MAKEFILE ON)
set(CMAKE_BUILD_TYPE Debug)

include_directories(server)

file(GLOB LIB_SRC ${PROJECT_SOURCE_DIR}/server/*.cpp)
#file(GLOB LIB_LOG_SRC ${PROJECT_SOURCE_DIR}/server/*.cpp)
#set(GLOB LIB_CONFIG_SRC &{PROJECT_SOURCE_DIR}/server/config.cpp)
#list(REMOVE_ITEM LIB_SRC ${PROJECT_SOURCE_DIR}/server/config.cpp)

set(TEST_LOG_SRC test/test_log.cpp)
set(TEST_CONFIG_SRC test/test_config.cpp)
set(LIBRARY_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/lib)
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)

add_library(server SHARED ${LIB_SRC})
target_link_libraries(server yaml-cpp)
#add_library(log STATIC ${LIB_LOG_SRC})

#add_library(config SHARED ${LIB_CONFIG_SRC})
#add_library(config STATIC ${LIB_CONFIG_SRC})

link_directories(lib)
add_executable(test_log ${TEST_LOG_SRC})
target_link_libraries(test_log server)

link_directories(lib)
add_executable(test_config ${TEST_CONFIG_SRC})
target_link_libraries(test_config server)