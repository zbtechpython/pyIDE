cmake_minimum_required(VERSION 3.22.1)
project(zapide LANGUAGES CXX)

add_library(python3.13 SHARED IMPORTED)
set_target_properties(python3.13 PROPERTIES
    IMPORTED_LOCATION ${CMAKE_SOURCE_DIR}/../jniLibs/${ANDROID_ABI}/libpython3.13.so)

add_library(zapide SHARED py_bridge.cpp)
target_include_directories(zapide PRIVATE python/include/python3.13)
target_link_libraries(zapide python3.13 log)
