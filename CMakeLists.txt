cmake_minimum_required(VERSION 3.20)
project(VisionPlcDriver VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 默认安装到构建目录 install/，便于 find_package 联调
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/install" CACHE PATH "Install prefix" FORCE)
endif()

option(VISION_PLC_BUILD_SHARED "Build vision_plc_driver as shared library" OFF)
option(VISION_PLC_BUILD_EXAMPLES "Build vision_plc_example (memory sim)" ON)
option(VISION_PLC_ENABLE_LIBPLCTAG "Enable libplctag EtherNet/IP transport" OFF)

if(NOT THIRD_PARTY_LIBRARY_DIR)
  if(DEFINED ENV{THIRD_PARTY_LIBRARY_DIR} AND NOT "$ENV{THIRD_PARTY_LIBRARY_DIR}" STREQUAL "")
    set(THIRD_PARTY_LIBRARY_DIR "$ENV{THIRD_PARTY_LIBRARY_DIR}" CACHE PATH "Third-party libraries root" FORCE)
  else()
    set(THIRD_PARTY_LIBRARY_DIR "G:/3rdParty" CACHE PATH "Third-party libraries root" FORCE)
  endif()
endif()
message(STATUS "THIRD_PARTY_LIBRARY_DIR = ${THIRD_PARTY_LIBRARY_DIR}")

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/CopyLibPlcTagRuntime.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/DeployExeRuntime.cmake)

add_subdirectory(libs/vision_plc_driver)

if(VISION_PLC_BUILD_EXAMPLES)
    add_subdirectory(examples/vision_plc_example)
endif()

if(VISION_PLC_ENABLE_LIBPLCTAG AND VISION_PLC_HAS_LIBPLCTAG)
    option(VISION_PLC_BUILD_REAL_EXAMPLE "Build vision_plc_real_example (EtherNet/IP)" ON)
    if(VISION_PLC_BUILD_REAL_EXAMPLE)
        add_subdirectory(examples/vision_plc_real_example)
    endif()

    option(VISION_PLC_BUILD_PLC_COMM_DEBUG "Build plc_comm_debug Qt tool (EtherNet/IP)" ON)
    if(VISION_PLC_BUILD_PLC_COMM_DEBUG)
        add_subdirectory(examples/plc_comm_debug)
    endif()
endif()

include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/VisionPlcDriverConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/VisionPlcDriverConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/VisionPlcDriverConfig.cmake"
    INSTALL_DESTINATION cmake
)

install(EXPORT VisionPlcDriverTargets
    FILE VisionPlcDriverTargets.cmake
    NAMESPACE VisionPlc::
    DESTINATION cmake
)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/VisionPlcDriverConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/VisionPlcDriverConfigVersion.cmake"
    DESTINATION cmake
)
