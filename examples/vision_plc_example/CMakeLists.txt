cmake_minimum_required(VERSION 3.20)
project(vision_plc_example LANGUAGES CXX)

add_executable(vision_plc_example main.cpp)
target_link_libraries(vision_plc_example PRIVATE VisionPlc::vision_plc_driver)

if(MSVC)
    target_compile_options(vision_plc_example PRIVATE /utf-8)
endif()
