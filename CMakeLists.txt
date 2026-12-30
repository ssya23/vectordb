cmake_minimum_required(VERSION 3.16)
project(vectordb CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra)
include_directories(include)

add_executable(vectordb main.cc worker.cc)
add_executable(vectordb_test test.cc worker.cc)

enable_testing()
add_test(NAME vectordb_test COMMAND vectordb_test)
