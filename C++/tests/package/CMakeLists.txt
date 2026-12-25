cmake_minimum_required(VERSION 3.20)
project(TitanConsumer LANGUAGES CXX)

# Restrict the lookup to this extracted SDK, even on a machine with Titan installed.
find_package(Titan CONFIG REQUIRED COMPONENTS Core Math AI System Interop
    PATHS "${SDK_ROOT}" NO_DEFAULT_PATH)
add_executable(consumer main.cpp)
target_link_libraries(consumer PRIVATE Titan::Titan)
enable_testing()
add_test(NAME imported-sdk COMMAND consumer)
