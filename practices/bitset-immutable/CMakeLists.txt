cmake_minimum_required(VERSION 3.16)
project(bitset_immutable LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(bitset_demo
        src/immutable_bitset.cpp
        src/main.cpp
)

target_include_directories(bitset_demo PRIVATE src)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bitset_demo PRIVATE -Wall -Wextra -Wpedantic)
elseif(MSVC)
    target_compile_options(bitset_demo PRIVATE /W4 /utf-8)
endif()
