cmake_minimum_required(VERSION 3.20)
project(GGChessAI VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(ggchess
    engine/main.cpp
    engine/chess.cpp
    engine/search.cpp
)
target_include_directories(ggchess PRIVATE engine)

if(MSVC)
  target_compile_options(ggchess PRIVATE /W4 /O2)
else()
  target_compile_options(ggchess PRIVATE -Wall -Wextra -Wpedantic -O3)
endif()

enable_testing()
add_test(NAME chess_core_perft COMMAND ggchess --selftest)
