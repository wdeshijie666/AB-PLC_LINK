cmake_minimum_required(VERSION 3.20)
project(plc_comm_debug LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC OFF)
set(CMAKE_AUTOUIC OFF)

if(NOT Qt5_DIR AND EXISTS "D:/Qt/Qt5.14.2/5.14.2/msvc2017_64/lib/cmake/Qt5")
  set(Qt5_DIR "D:/Qt/Qt5.14.2/5.14.2/msvc2017_64/lib/cmake/Qt5" CACHE PATH "")
endif()
find_package(Qt5 REQUIRED COMPONENTS Core Widgets Gui)

add_executable(plc_comm_debug
  main.cpp
  main_window.cpp
  main_window.h
  debug_config.cpp
  debug_config.h
)

target_link_libraries(plc_comm_debug PRIVATE
  VisionPlc::vision_plc_driver
  Qt5::Core
  Qt5::Widgets
  Qt5::Gui
)

if(MSVC)
  target_compile_options(plc_comm_debug PRIVATE /utf-8)
endif()

# 构建后把 Qt / plctag / MSVC 运行库拷到 exe 旁，整目录可带到纯净机运行
vision_plc_deploy_exe_runtime(plc_comm_debug QT)
