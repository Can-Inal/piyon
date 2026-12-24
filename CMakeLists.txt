cmake_minimum_required(VERSION 3.20)

project(
    Piyon
    VERSION 0.1.0
    DESCRIPTION "High-performance chess engine"
    LANGUAGES CXX
)

# C++ configuration
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

# Engine library
add_library(piyon_core STATIC
    src/core/board.cpp
    src/core/attacks.cpp
    src/core/move.cpp
    src/core/position.cpp
    
    src/utils/perft.cpp
    src/utils/threading.cpp
)

target_include_directories(piyon_core PUBLIC ${PROJECT_SOURCE_DIR}/include)

# CMake modules
include(cmake/compile_commands.cmake)
include(cmake/warnings.cmake)

# Engine executable
add_executable(piyon src/main.cpp)
target_link_libraries(piyon PRIVATE piyon_core)

# Testing
include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
