cmake_minimum_required(VERSION 3.31)
project(ImageCompare LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(APP_NAME "image_compare")

find_package(Stb REQUIRED)

file(GLOB_RECURSE SRC_FILES "src/**.cpp")

add_executable(${APP_NAME} ${SRC_FILES})
target_include_directories(${APP_NAME} PRIVATE ${Stb_INCLUDE_DIR})

if(MSVC)
    target_compile_options(${APP_NAME} PRIVATE /W4)
else()
    target_compile_options(${APP_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()
