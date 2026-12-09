cmake_minimum_required(VERSION 3.20)
project(gorules VERSION 0.1.0 LANGUAGES CXX)

option(GORULES_BUILD_TESTS "Build the go-rules tests" ${PROJECT_IS_TOP_LEVEL})

add_library(gorules STATIC
    src/types.cpp
    src/board.cpp
    src/game.cpp
    src/scoring.cpp
    src/sgf.cpp
)
add_library(gorules::gorules ALIAS gorules)
target_include_directories(gorules PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(gorules PUBLIC cxx_std_20)
set_target_properties(gorules PROPERTIES POSITION_INDEPENDENT_CODE ON)  # linked into a GDExtension .so/.dll

if(MSVC)
    target_compile_options(gorules PRIVATE /W4 /permissive-)
else()
    target_compile_options(gorules PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(GORULES_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
