cmake_minimum_required(VERSION 3.16)

project(NeonBlockz VERSION 1.0.0 LANGUAGES CXX)

include(CTest)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SFML 2.6 COMPONENTS graphics window system REQUIRED)

add_executable(neon_blockz tetris/main.cpp)
target_link_libraries(neon_blockz PRIVATE sfml-graphics sfml-window sfml-system)

if(BUILD_TESTING)
    add_executable(neon_blockz_tests tetris/tests.cpp)
    add_test(NAME game_rules COMMAND neon_blockz_tests)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(neon_blockz PRIVATE -Wall -Wextra -Wpedantic)
    if(BUILD_TESTING)
        target_compile_options(neon_blockz_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
elseif(MSVC)
    target_compile_options(neon_blockz PRIVATE /W4)
    if(BUILD_TESTING)
        target_compile_options(neon_blockz_tests PRIVATE /W4)
    endif()
endif()
