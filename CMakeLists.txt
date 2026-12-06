cmake_minimum_required(VERSION 3.16)

project(NeonTetris VERSION 1.0.0 LANGUAGES CXX)

include(CTest)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SFML 2.6 COMPONENTS graphics window system REQUIRED)

add_executable(neon_tetris tetris/main.cpp)
target_link_libraries(neon_tetris PRIVATE sfml-graphics sfml-window sfml-system)

if(BUILD_TESTING)
    add_executable(neon_tetris_tests tetris/tests.cpp)
    add_test(NAME game_rules COMMAND neon_tetris_tests)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(neon_tetris PRIVATE -Wall -Wextra -Wpedantic)
    if(BUILD_TESTING)
        target_compile_options(neon_tetris_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
elseif(MSVC)
    target_compile_options(neon_tetris PRIVATE /W4)
    if(BUILD_TESTING)
        target_compile_options(neon_tetris_tests PRIVATE /W4)
    endif()
endif()
