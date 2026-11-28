
cmake_minimum_required(VERSION 3.16)

project(
    MiniDatabaseEngine
    VERSION 1.0.0
    DESCRIPTION "A Mini Database Engine implemented in C++"
    LANGUAGES CXX
)

# ============================================================
# C++ Standard
# ============================================================

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ============================================================
# Include Directories
# ============================================================

include_directories(${PROJECT_SOURCE_DIR}/include)

# ============================================================
# Core Library
# ============================================================

add_library(minidb_core
    src/database.cpp
    src/parser.cpp
    src/table.cpp
    src/storage.cpp
    src/page.cpp
    src/disk_manager.cpp
    src/buffer_pool.cpp
    src/bptree.cpp
)

target_include_directories(minidb_core
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

# ============================================================
# Main Database Executable
# ============================================================

add_executable(minidb
    src/main.cpp
)

target_link_libraries(minidb
    PRIVATE
        minidb_core
)

# ============================================================
# Existing Unit Tests
# ============================================================

enable_testing()

add_executable(minidb_tests
    tests/test_main.cpp
)

target_link_libraries(minidb_tests
    PRIVATE
        minidb_core
)

add_test(
    NAME MiniDBTests
    COMMAND minidb_tests
)

# ============================================================
# B+ Tree Unit Tests
# ============================================================

add_executable(minidb_bptree_tests
    tests/test_bptree.cpp
)

target_link_libraries(minidb_bptree_tests
    PRIVATE
        minidb_core
)

add_test(
    NAME BPlusTreeTests
    COMMAND minidb_bptree_tests
)





# ============================================================
# Buffer Pool Unit Tests
# ============================================================

add_executable(minidb_buffer_pool_tests
    tests/test_buffer_pool.cpp
)

target_link_libraries(minidb_buffer_pool_tests
    PRIVATE
        minidb_core
)

add_test(
    NAME BufferPoolTests
    COMMAND minidb_buffer_pool_tests
)






# ============================================================
# Disk Manager Unit Tests
# ============================================================

add_executable(minidb_disk_manager_tests
    tests/test_disk_manager.cpp
)

target_link_libraries(minidb_disk_manager_tests
    PRIVATE
        minidb_core
)

add_test(
    NAME DiskManagerTests
    COMMAND minidb_disk_manager_tests
)




# ============================================================
# Storage Manager Unit Tests
# ============================================================

add_executable(minidb_storage_tests
    tests/test_storage.cpp
)

target_link_libraries(minidb_storage_tests
    PRIVATE
        minidb_core
)

add_test(
    NAME StorageManagerTests
    COMMAND minidb_storage_tests
)







# Stress Tests
add_executable(minidb_stress_tests
    tests/test_stress.cpp
)

target_link_libraries(minidb_stress_tests
    PRIVATE minidb_core
)

add_test(
    NAME StressTests
    COMMAND minidb_stress_tests
)







# ============================================================
# Compiler Warnings
# ============================================================

if(MSVC)

    target_compile_options(minidb_core PRIVATE /W4)
    target_compile_options(minidb PRIVATE /W4)
    target_compile_options(minidb_tests PRIVATE /W4)
    target_compile_options(minidb_bptree_tests PRIVATE /W4)
    target_compile_options(minidb_buffer_pool_tests PRIVATE /W4)
    target_compile_options(minidb_disk_manager_tests PRIVATE /W4)
    target_compile_options(minidb_storage_tests PRIVATE /W4)

else()

    target_compile_options(minidb_core PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )

    target_compile_options(minidb PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )

    target_compile_options(minidb_tests PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )

    target_compile_options(minidb_bptree_tests PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
    target_compile_options(minidb_storage_tests PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

endif()
