cmake_minimum_required(VERSION 3.21)
project(VirtualAutomotiveCluster LANGUAGES C CXX)

set(CMAKE_C_STANDARD 17)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Provide OpenGL include dir stub for Qt6Gui dependency resolution
set(OPENGL_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/cmake" CACHE PATH "" FORCE)
set(OPENGL_gl_LIBRARY "/usr/lib/x86_64-linux-gnu/libGL.so.1" CACHE FILEPATH "" FORCE)

enable_testing()

add_subdirectory(can_simulator)
add_subdirectory(dashboard)
add_subdirectory(tests)
