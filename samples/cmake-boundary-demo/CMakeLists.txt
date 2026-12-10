cmake_minimum_required(VERSION 3.16)
project(cmake_boundary_demo LANGUAGES CXX)

add_library(storage INTERFACE)
target_include_directories(storage INTERFACE storage/include)

add_library(console STATIC console/cli.cpp)
target_include_directories(console PUBLIC console/include)

add_executable(app main.cpp)
target_link_libraries(app PRIVATE console storage)
