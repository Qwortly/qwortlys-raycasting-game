cmake_minimum_required(VERSION 3.28)
project(QRG CXX)
set(CMAKE_CXX_STANDARD 20)

find_package(raylib REQUIRED)

add_executable(${PROJECT_NAME} main.cpp)
target_include_directories(${PROJECT_NAME} PRIVATE ./)
target_link_libraries(${PROJECT_NAME} PRIVATE raylib enet)
