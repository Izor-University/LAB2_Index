cmake_minimum_required(VERSION 3.16)
project(Lab2StudentIndex LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

function(EnableWarnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(LabCore STATIC
    core/Serialization.cpp
    domain/StudentData.cpp
    index/StudentIndex.cpp
    benchmark/Benchmark.cpp)
target_include_directories(LabCore PUBLIC core interfaces domain tree index benchmark)
EnableWarnings(LabCore)

option(LAB2_QT "Build the Qt Widgets interface when Qt is available" ON)
if(LAB2_QT)
    add_subdirectory(qt)
endif()

include(CTest)
if(BUILD_TESTING)
    find_package(GTest CONFIG QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.15.2
            GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(lab2_tests tests/AvlTests.cpp tests/IndexesTests.cpp tests/StudentIndexTests.cpp
            tests/GuiModelTests.cpp ui/GuiModel.cpp)
    target_include_directories(lab2_tests PRIVATE ui)
    target_link_libraries(lab2_tests PRIVATE LabCore GTest::gtest_main)
    EnableWarnings(lab2_tests)
    if(MINGW)
        target_link_options(lab2_tests PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
    include(GoogleTest)
    gtest_discover_tests(lab2_tests)
endif()
