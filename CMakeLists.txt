cmake_minimum_required(VERSION 3.16)

project(tape_sorter LANGUAGES CXX)

add_executable(tape_sorter
    app/main.cpp
    src/sorter.cpp
    src/tape.cpp
)

target_include_directories(tape_sorter PRIVATE include)
target_compile_features(tape_sorter PRIVATE cxx_std_17)
