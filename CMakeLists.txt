
cmake_minimum_required(VERSION 3.16)

project(VeloxDB LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(server server.cpp src/protocol.cpp src/ring_buffer.cpp)
add_executable(client client.cpp src/protocol.cpp)

add_executable(byte_queue_test testing/byte_queue_test.cpp src/byte_queue.cpp)
add_executable(ring_buffer_test testing/ring_buffer_test.cpp src/ring_buffer.cpp)
add_executable(partial_io_test testing/partial_io_test.cpp src/protocol.cpp)

target_include_directories(server PRIVATE include)
target_include_directories(client PRIVATE include)
target_include_directories(byte_queue_test PRIVATE include)
target_include_directories(ring_buffer_test PRIVATE include)
target_include_directories(partial_io_test PRIVATE include)
