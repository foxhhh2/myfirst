cmake_minimum_required(VERSION 4.2.3)
project(server)
set(CMAKE_CXX_STANDARD 20)

set(CMAKE_VERBOSE_MAKEFILE ON)
set(CMAKE_BUILD_TYPE Debug)

include_directories(server)

set(LIB_SRC server/log.cpp server/config.cpp)
set(TEST_LOG_SRC test/test_log.cpp)
set(TEST_CONFIG_SRC test/test_config.cpp)
set(LIBRARY_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/lib)
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)

add_library(log SHARED ${LIB_SRC})
#add_library(server STATIC ${LIB_SRC})

link_directories(lib)
add_executable(test_log ${TEST_LOG_SRC})
target_link_libraries(test_log log)

link_directories(lib)
add_executable(test_config ${TEST_CONFIG_SRC})
target_link_libraries(test_config log)

# # 日志系统性能对比：你的版本(server) vs 我的版本(new_log)
# add_executable(log_bench
#     test/bench_their.cpp
#     test/bench_mine.cpp
#     test/bench_main.cpp
#     new_log/layout.cpp
#     new_log/appender.cpp
#     new_log/logger.cpp
# )
# target_link_libraries(log_bench log pthread)