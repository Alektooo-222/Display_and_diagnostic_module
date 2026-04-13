#cmake_minimum_required(VERSION 3.22)

#project(ST7796_port)

#add_library(ST7796_port INTERFACE)
#target_include_directories(ST7796_port INTERFACE
#    ${CMAKE_CURRENT_SOURCE_DIR}/Inc
#)
#target_sources(ST7796_port INTERFACE
#    ${CMAKE_CURRENT_SOURCE_DIR}/Src/display_st7796_port.c
#)


cmake_minimum_required(VERSION 3.22)

project(ST7796_Adafruit)

add_library(ST7796_Adafruit INTERFACE)
target_include_directories(ST7796_Adafruit INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_sources(ST7796_Adafruit INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/Adafruit_ST7796S_kbv.cpp
)