cmake_minimum_required(VERSION 3.10)

project(MiniScheduler VERSION 1.0.0 LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_CXX_STANDARD 20)

add_executable(mini_scheduler 
    src/main.cpp
    src/request.cpp
    src/block_manager.cpp
    src/scheduler.cpp
)

target_include_directories(mini_scheduler PRIVATE ${PROJECT_SOURCE_DIR}/include)