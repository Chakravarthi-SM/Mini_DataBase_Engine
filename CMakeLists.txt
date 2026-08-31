cmake_minimum_required(VERSION 3.16)
project(MiniDatabaseEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(minidb
    src/database.cpp
    src/table.cpp
    src/parser.cpp
    src/storage.cpp
)

target_include_directories(minidb PUBLIC include)

if (MSVC)
    target_compile_options(minidb PRIVATE /W4)
else()
    target_compile_options(minidb PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(minidb_cli src/main.cpp)
target_link_libraries(minidb_cli PRIVATE minidb)

add_executable(minidb_tests tests/test_main.cpp)
target_link_libraries(minidb_tests PRIVATE minidb)

enable_testing()
add_test(NAME MiniDBTests COMMAND minidb_tests)
