cmake_minimum_required(VERSION 3.20)
project(Titan VERSION 0.1.0 LANGUAGES CXX)

set(titan_standalone OFF)
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(titan_standalone ON)
endif()

option(TITAN_ENABLE_AI "Build SFML 2 speech playback" OFF)
option(TITAN_ENABLE_SECURITY "Build the OpenSSL encryption module" OFF)
option(TITAN_BUILD_TESTS "Build Titan tests" ${titan_standalone})
option(TITAN_BUILD_EXAMPLES "Build example programs" OFF)
option(TITAN_BUILD_BENCHMARKS "Build the prime benchmark" OFF)

if(WIN32)
    set(platform Windows)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(platform Linux)
else()
    message(FATAL_ERROR "Titan requires Windows or Linux")
endif()

find_package(Threads REQUIRED)
add_library(titan INTERFACE)
add_library(Titan::Titan ALIAS titan)
set_target_properties(titan PROPERTIES EXPORT_NAME Titan)
include(GNUInstallDirs)

function(titan_module name)
    add_library(titan_${name} STATIC ${ARGN})
    add_library(Titan::${name} ALIAS titan_${name})
    target_compile_features(titan_${name} PUBLIC cxx_std_20)
    target_include_directories(titan_${name} PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
    set_target_properties(titan_${name} PROPERTIES CXX_EXTENSIONS OFF EXPORT_NAME "${name}")
    target_link_libraries(titan INTERFACE titan_${name})
    if(titan_standalone)
        install(TARGETS titan_${name} EXPORT TitanTargets
                ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}")
    endif()
endfunction()

titan_module(Core src/Core/Random.cpp src/Core/Time.cpp)
titan_module(Math src/Math/Prime.cpp)
titan_module(Interop src/Interop/Python.cpp)
titan_module(System
    src/System/Console.cpp src/System/FileSystem.cpp
    src/System/Process.cpp src/System/Thread.cpp
    src/Platform/${platform}/Console.cpp
    src/Platform/${platform}/FileSystem.cpp
    src/Platform/${platform}/Process.cpp)
target_link_libraries(titan_System PRIVATE Threads::Threads)

titan_module(AI src/AI/Text.cpp)
if(TITAN_ENABLE_AI)
    find_package(SFML 2.5 CONFIG REQUIRED COMPONENTS audio)
    target_sources(titan_AI PRIVATE src/AI/Speech.cpp)
    target_link_libraries(titan_AI PRIVATE sfml-audio Threads::Threads)
    target_compile_definitions(titan_AI PUBLIC TITAN_ENABLE_AI=1)
endif()

set(titan_tests Core Math Interop System AI)
if(TITAN_ENABLE_SECURITY)
    find_package(OpenSSL 3 REQUIRED COMPONENTS Crypto)
    titan_module(Security src/Security/Encryption.cpp)
    target_link_libraries(titan_Security PRIVATE OpenSSL::Crypto)
    target_compile_definitions(titan_Security PUBLIC TITAN_ENABLE_SECURITY=1)
    list(APPEND titan_tests Security)
endif()

if(TITAN_BUILD_EXAMPLES)
    add_executable(titan_example examples/CoreExample.cpp)
    target_link_libraries(titan_example PRIVATE Titan::Titan)
    if(TITAN_ENABLE_AI)
        add_executable(titan_speech examples/SpeechExample.cpp)
        target_link_libraries(titan_speech PRIVATE Titan::AI)
    endif()
endif()

if(TITAN_BUILD_TESTS)
    enable_testing()
    foreach(module IN LISTS titan_tests)
        add_executable(titan_test_${module} tests/${module}/Test.cpp)
        target_link_libraries(titan_test_${module} PRIVATE Titan::${module})
        add_test(NAME Titan.${module} COMMAND titan_test_${module})
        set_tests_properties(Titan.${module} PROPERTIES TIMEOUT 30)
    endforeach()
endif()

if(TITAN_BUILD_BENCHMARKS)
    add_executable(titan_benchmark benchmarks/Prime.cpp)
    target_link_libraries(titan_benchmark PRIVATE Titan::Math)
endif()

# Keep installation and CPack local to standalone builds.
if(titan_standalone)
    include(cmake/Packaging.cmake)
endif()
