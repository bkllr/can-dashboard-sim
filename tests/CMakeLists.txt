cmake_minimum_required(VERSION 3.21)
project(VehicleClusterTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Test)

enable_testing()

# Pass the source directory to tests so they can find the DBC file
add_compile_definitions(TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/..")

qt_add_executable(test_dbcparser
    test_dbcparser.cpp
    ../dashboard/src/dbcparser.h
    ../dashboard/src/dbcparser.cpp
)
target_include_directories(test_dbcparser PRIVATE ../dashboard/src)
target_link_libraries(test_dbcparser PRIVATE Qt6::Core Qt6::Test)
add_test(NAME test_dbcparser COMMAND test_dbcparser)

qt_add_executable(test_candataparser
    test_candataparser.cpp
    ../dashboard/src/dbcparser.h
    ../dashboard/src/dbcparser.cpp
    ../dashboard/src/candataparser.h
    ../dashboard/src/candataparser.cpp
    ../dashboard/src/vehicledatamodel.h
    ../dashboard/src/vehicledatamodel.cpp
)
target_include_directories(test_candataparser PRIVATE ../dashboard/src)
target_link_libraries(test_candataparser PRIVATE Qt6::Core Qt6::Test)
add_test(NAME test_candataparser COMMAND test_candataparser)
