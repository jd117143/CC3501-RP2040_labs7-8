cmake_minimum_required(VERSION 3.12)

project(Lab8Client)

set(CMAKE_CXX_STANDARD 20)
set(COMPILE_DEFINITIONS -O2 -Wall)

add_executable(lab8-client main.cpp)

target_link_libraries(lab8-client curl)
