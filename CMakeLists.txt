cmake_minimum_required(VERSION 4.2.3)
project(server)
set(CMAKE_CXX_STANDARD 20)

set(CMAKE_VERBOSE_MAKEFILE ON)
set(CMAKE_BUILD_TYPE Debug)

include_directories(./)

file(GLOB LIB_SRC ${PROJECT_SOURCE_DIR}/server/*.cpp ${PROJECT_SOURCE_DIR}/server/http/*.cpp)
#file(GLOB LIB_LOG_SRC ${PROJECT_SOURCE_DIR}/server/*.cpp)
#set(GLOB LIB_CONFIG_SRC &{PROJECT_SOURCE_DIR}/server/config.cpp)
list(REMOVE_ITEM LIB_SRC ${PROJECT_SOURCE_DIR}/server/mess.pb.cpp ${PROJECT_SOURCE_DIR}/server/hook.cpp)

set(TEST_LOG_SRC test/test_log.cpp)
set(TEST_CONFIG_SRC test/test_config.cpp)
set(TEST_THREAD_SRC test/test_thread.cpp)
set(TEST_COROUTINE_SRC test/test_coroutine.cpp)
set(TEST_IOMANAGER_SRC test/test_iomanager.cpp)
#set(TEST_HOOK_SRC test/test_hook.cpp)
set(TEST_ADDRESS_SRC test/test_address.cpp)
set(TEST_SOCKET_SRC test/test_socket.cpp)
set(TEST_BYTEARRAY_SRC test/test_bytearray.cpp)
set(TEST_HTTP_SRC test/test_http.cpp)
set(TEST_TCPSERVER_SRC test/test_tcp_server.cpp)
set(TEST_ALL_SRC test/test_all.cpp)
set(TEST_HTTP_SERVER_SRC test/test_http_server.cpp)
set(TEST_HTTP_CONNECTION_SRC test/test_http_connection.cpp)
set(LIBRARY_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/lib)
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)

add_library(fox SHARED ${LIB_SRC})
target_link_libraries(fox yaml-cpp llhttp)
#add_library(log STATIC ${LIB_LOG_SRC})

#add_library(config SHARED ${LIB_CONFIG_SRC})
#add_library(config STATIC ${LIB_CONFIG_SRC})

link_directories(lib)
add_executable(test_log ${TEST_LOG_SRC})
target_link_libraries(test_log fox)

link_directories(lib)
add_executable(test_config ${TEST_CONFIG_SRC})
target_link_libraries(test_config fox)

link_directories(lib)
add_executable(test_thread ${TEST_THREAD_SRC})
target_link_libraries(test_thread fox)

link_directories(lib)
add_executable(test_coroutine ${TEST_COROUTINE_SRC})
target_link_libraries(test_coroutine fox)

link_directories(lib)
add_executable(test_iomanager ${TEST_IOMANAGER_SRC})
target_link_libraries(test_iomanager fox)

# link_directories(lib)
# add_executable(test_hook ${TEST_HOOK_SRC})
# target_link_libraries(test_hook fox)

link_directories(lib)
add_executable(test_address ${TEST_ADDRESS_SRC})
target_link_libraries(test_address fox)

link_directories(lib)
add_executable(test_socket ${TEST_SOCKET_SRC})
target_link_libraries(test_socket fox)

link_directories(lib)
add_executable(test_bytearray ${TEST_BYTEARRAY_SRC})
target_link_libraries(test_bytearray fox)

link_directories(lib)
add_executable(test_http ${TEST_HTTP_SRC})
target_link_libraries(test_http fox)

link_directories(lib)
add_executable(test_tcp_server ${TEST_TCPSERVER_SRC})
target_link_libraries(test_tcp_server fox)

link_directories(lib)
add_executable(test_all ${TEST_ALL_SRC})
target_link_libraries(test_all fox)

link_directories(lib)
add_executable(test_http_server ${TEST_HTTP_SERVER_SRC})
target_link_libraries(test_http_server fox)

link_directories(lib)
add_executable(test_http_connection ${TEST_HTTP_CONNECTION_SRC})
target_link_libraries(test_http_connection fox)
