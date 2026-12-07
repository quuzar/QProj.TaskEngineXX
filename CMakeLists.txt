cmake_minimum_required(VERSION 3.25)

project(TaskEngineXX VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(TASKENGINE_BUILD_TESTS "Build tests" ON)
option(TASKENGINE_BUILD_BENCHMARKS "Build benchmarks" OFF)

find_package(Threads REQUIRED)

add_library(TaskEngineXX STATIC
        src/TaskQueue.cpp
        src/TaskGraph.cpp
        src/ThreadPool.cpp
        src/Scheduler.cpp
        src/TaskEngine.cpp
)

add_library(QProj::TaskEngine ALIAS TaskEngineXX)

target_include_directories(TaskEngineXX PUBLIC include)
target_compile_features(TaskEngineXX PUBLIC cxx_std_23)
target_link_libraries(TaskEngineXX PUBLIC Threads::Threads)

if(TASKENGINE_BUILD_TESTS OR TASKENGINE_BUILD_BENCHMARKS)
    find_package(Catch2 3 CONFIG QUIET)

    if(NOT Catch2_FOUND)
        include(FetchContent)

        FetchContent_Declare(
                Catch2
                GIT_REPOSITORY https://github.com/catchorg/Catch2.git
                GIT_TAG v3.8.1
                GIT_SHALLOW TRUE
        )

        FetchContent_MakeAvailable(Catch2)

        list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
    endif()
endif()

if(TASKENGINE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(TASKENGINE_BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()