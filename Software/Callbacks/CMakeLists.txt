cmake_minimum_required(VERSION 3.22)

project(Callbakcs)

add_library(Callbakcs INTERFACE)
target_include_directories(Callbakcs INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/Inc
)
target_sources(Callbakcs INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/Src/callback.c
)