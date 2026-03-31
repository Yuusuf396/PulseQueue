cmake_minimum_required(VERSION 3.16)

project(PulseQueue VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_executable(PulseQueue
    src/JobQueue.cpp
    src/Logger.cpp
    src/Persistence.cpp
    src/Scheduler.cpp
    src/ThreadPool.cpp
    src/main.cpp
)

target_include_directories(PulseQueue PRIVATE include)
target_link_libraries(PulseQueue PRIVATE Threads::Threads)

if(MSVC)
    target_compile_options(PulseQueue PRIVATE /W4)
else()
    target_compile_options(PulseQueue PRIVATE -Wall -Wextra -Wpedantic)
endif()
