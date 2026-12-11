cmake_minimum_required(VERSION 3.20)
project(GGChessAI VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(ggchess
    engine/main.cpp
    engine/chess.cpp
)
target_include_directories(ggchess PRIVATE engine)

if(MSVC)
  target_compile_options(ggchess PRIVATE /W4 /O2)
else()
  target_compile_options(ggchess PRIVATE -Wall -Wextra -Wpedantic -O3)
endif()

enable_testing()
add_test(NAME perft_start_depth_1 COMMAND ggchess --perft 1)
add_test(NAME perft_start_depth_2 COMMAND ggchess --perft 2)
add_test(NAME perft_start_depth_3 COMMAND ggchess --perft 3)
