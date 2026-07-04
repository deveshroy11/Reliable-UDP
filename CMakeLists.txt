cmake_minimum_required(VERSION 3.15)
project(reliable_udp CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
add_link_options("-fuse-ld=bfd")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fuse-ld=bfd")

include_directories(include)

# Source files for the core library
set(LIB_SOURCES
    src/packet.cpp
    src/window.cpp
    src/sender.cpp
    src/receiver.cpp
    src/loss_sim.cpp
)

# Main executable
add_executable(reliable_udp src/main.cpp ${LIB_SOURCES})

# Test executables
enable_testing()

add_executable(test_packet tests/test_packet.cpp src/packet.cpp)
add_test(NAME test_packet COMMAND test_packet)

add_executable(test_window tests/test_window.cpp src/window.cpp src/packet.cpp)
add_test(NAME test_window COMMAND test_window)

add_executable(test_e2e tests/test_e2e.cpp ${LIB_SOURCES})
add_test(NAME test_e2e COMMAND test_e2e)
