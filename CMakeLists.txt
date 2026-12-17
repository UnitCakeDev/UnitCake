cmake_minimum_required(VERSION 3.31)
project(UnitCake)

set(CMAKE_CXX_STANDARD 14)

file(GLOB UNITCAKE_SRC "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
add_library(UnitCake ${UNITCAKE_SRC})
add_executable(UnitCakeExec main.cpp)

target_include_directories(UnitCake PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_include_directories(UnitCakeExec PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(UnitCakeExec UnitCake)