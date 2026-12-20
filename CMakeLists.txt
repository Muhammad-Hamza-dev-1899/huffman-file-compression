cmake_minimum_required(VERSION 3.16)
project(HuffmanCompressor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# Bundle the C++ runtime in the Windows executable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra)
endif()
if(MINGW)
    add_link_options(-static)
endif()

add_library(huff_core STATIC
    src/BitReader.cpp src/BitWriter.cpp src/Checksum.cpp src/Compressor.cpp
    src/HashTable.cpp src/HuffmanNode.cpp src/HuffmanTree.cpp
    src/MinHeap.cpp src/SortedList.cpp)
target_include_directories(huff_core PUBLIC include)
add_executable(huff src/main.cpp)
target_link_libraries(huff PRIVATE huff_core)
if(MINGW)
    target_link_options(huff PRIVATE -municode)
endif()

include(CTest)
if(BUILD_TESTING)
    foreach(name IN ITEMS heap list hash tree bits)
        add_executable(test_${name} tests/test_${name}.cpp)
        target_link_libraries(test_${name} PRIVATE huff_core)
        # The unit tests use assert, including in Release builds.
        if(MSVC)
            target_compile_options(test_${name} PRIVATE /UNDEBUG)
        else()
            target_compile_options(test_${name} PRIVATE -UNDEBUG)
        endif()
        add_test(NAME ${name} COMMAND test_${name})
    endforeach()
    find_package(Python3 COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME cli COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_cli.py" "$<TARGET_FILE:huff>")
    endif()
endif()
