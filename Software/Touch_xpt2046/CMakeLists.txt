cmake_minimum_required(VERSION 3.22)

project(Touch_xpt2046)

add_library(Touch_xpt2046 INTERFACE)
target_include_directories(Touch_xpt2046 INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_sources(Touch_xpt2046 INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/Touch_xpt2046.cpp
)