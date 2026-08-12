cmake_minimum_required(VERSION 3.20)
project(vision_plc_real_example LANGUAGES CXX)

add_executable(vision_plc_real_example main.cpp)
target_link_libraries(vision_plc_real_example PRIVATE VisionPlc::vision_plc_driver)

if(MSVC)
    target_compile_options(vision_plc_real_example PRIVATE /utf-8)
endif()

# 构建后拷贝 plctag + MSVC 运行库，便于整目录带到纯净机
vision_plc_deploy_exe_runtime(vision_plc_real_example)
