cmake_minimum_required(VERSION 3.16)

project(MultithreadedScheduler)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# create library from scheduler implementation
add_library(scheduler
    src/scheduler.cpp
)

# include directory for headers
target_include_directories(scheduler PUBLIC include)

# example executable
add_executable(demo
    examples/demo.cpp
)

# link scheduler library to demo
target_link_libraries(demo scheduler)