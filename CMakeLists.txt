cmake_minimum_required(VERSION 3.15)
project(BuzzardHoofs LANGUAGES CXX)

add_library(BuzzardHoofs INTERFACE)
add_library(BuzzardHoofs::BuzzardHoofs ALIAS BuzzardHoofs)

target_include_directories(BuzzardHoofs
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
)

target_compile_features(BuzzardHoofs INTERFACE cxx_std_17)

target_sources(BuzzardHoofs
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/buzzard/thread/threadpool.hpp>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/buzzard/thread/threadpool.inl>
)
