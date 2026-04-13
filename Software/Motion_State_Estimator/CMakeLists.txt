cmake_minimum_required(VERSION 3.22)

project(Motion_State_Estimator)

add_library(Motion_State_Estimator INTERFACE)
target_include_directories(Motion_State_Estimator INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_sources(Motion_State_Estimator INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/Motion_State_Estimator.cpp
)