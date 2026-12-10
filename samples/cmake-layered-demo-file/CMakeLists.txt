cmake_minimum_required(VERSION 3.19)
project(cmake_layered_demo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(domain STATIC domain/submission.cpp)
target_include_directories(domain PUBLIC domain/include)

add_library(application STATIC application/submission_service.cpp)
target_include_directories(application PUBLIC application/include)
target_link_libraries(application PRIVATE domain)

add_library(storage STATIC storage/file_attempt_repository.cpp)
target_include_directories(storage PUBLIC storage/include)
target_link_libraries(storage PUBLIC application)

add_library(console STATIC console/cli.cpp)
target_include_directories(console PUBLIC console/include)
target_link_libraries(console PRIVATE application)

add_executable(app main.cpp)
target_link_libraries(app PRIVATE console application storage)

enable_testing()
include(cmake/register-architecture-test.cmake)
