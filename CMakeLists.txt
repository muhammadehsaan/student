cmake_minimum_required(VERSION 3.16)
project(student_grades LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(student_grades main.cpp)

if (MSVC)
    target_compile_options(student_grades PRIVATE /W4)
else()
    target_compile_options(student_grades PRIVATE -Wall -Wextra -Wpedantic)
endif()
