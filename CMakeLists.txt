cmake_minimum_required(VERSION 3.20)

project(tic_tac_toe LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(tic_tac_toe
    main.cpp
)

target_compile_features(tic_tac_toe PRIVATE cxx_std_20)

target_compile_options(tic_tac_toe PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:
        -Wall
        -Wextra
        -Wpedantic
        -Wconversion
        -Wsign-conversion
    >
    $<$<CXX_COMPILER_ID:MSVC>:
        /W4
        /permissive-
    >
)