# CMake generated Testfile for 
# Source directory: D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine
# Build directory: D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(MiniDBTests "D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/build/minidb_tests.exe")
set_tests_properties(MiniDBTests PROPERTIES  _BACKTRACE_TRIPLES "D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/CMakeLists.txt;73;add_test;D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/CMakeLists.txt;0;")
add_test(BPlusTreeTests "D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/build/minidb_bptree_tests.exe")
set_tests_properties(BPlusTreeTests PROPERTIES  _BACKTRACE_TRIPLES "D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/CMakeLists.txt;91;add_test;D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/CMakeLists.txt;0;")
add_test(BufferPoolTests "D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/build/minidb_buffer_pool_tests.exe")
set_tests_properties(BufferPoolTests PROPERTIES  _BACKTRACE_TRIPLES "D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/CMakeLists.txt;113;add_test;D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/CMakeLists.txt;0;")
add_test(DiskManagerTests "D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/build/minidb_disk_manager_tests.exe")
set_tests_properties(DiskManagerTests PROPERTIES  _BACKTRACE_TRIPLES "D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/CMakeLists.txt;136;add_test;D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/CMakeLists.txt;0;")
add_test(StorageManagerTests "D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/build/minidb_storage_tests.exe")
set_tests_properties(StorageManagerTests PROPERTIES  _BACKTRACE_TRIPLES "D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/CMakeLists.txt;157;add_test;D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/CMakeLists.txt;0;")
add_test(StressTests "D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/build/minidb_stress_tests.exe")
set_tests_properties(StressTests PROPERTIES  _BACKTRACE_TRIPLES "D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/CMakeLists.txt;177;add_test;D:/Projects/MiniDatabaseEngine/MiniDatabaseEngine/CMakeLists.txt;0;")
