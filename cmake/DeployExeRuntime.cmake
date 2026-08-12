# 注册 POST_BUILD：把运行依赖拷到目标输出目录（可整包带到客户机）。
# 用法：
#   vision_plc_deploy_exe_runtime(<target>)           # plctag + MSVC
#   vision_plc_deploy_exe_runtime(<target> QT)        # 另加 windeployqt

set(VISION_PLC_DEPLOY_EXE_RUNTIME_SCRIPT
  "${CMAKE_CURRENT_LIST_DIR}/deploy_exe_runtime.cmake")

function(vision_plc_deploy_exe_runtime target)
  if(NOT WIN32)
    return()
  endif()
  if(NOT TARGET ${target})
    message(FATAL_ERROR "vision_plc_deploy_exe_runtime: target '${target}' not found")
  endif()

  cmake_parse_arguments(ARG "QT" "" "" ${ARGN})

  set(_qt_bin "")
  if(ARG_QT)
    if(TARGET Qt5::qmake)
      get_target_property(_qmake_loc Qt5::qmake IMPORTED_LOCATION)
      if(_qmake_loc)
        get_filename_component(_qt_bin "${_qmake_loc}" DIRECTORY)
      endif()
    endif()
    if(_qt_bin STREQUAL "" AND DEFINED Qt5_DIR)
      get_filename_component(_qt_bin "${Qt5_DIR}/../../../bin" ABSOLUTE)
    endif()
  endif()

  set(_plctag "")
  if(DEFINED THIRD_PARTY_LIBRARY_DIR)
    if(EXISTS "${THIRD_PARTY_LIBRARY_DIR}/libplctag/bin/plctag.dll")
      set(_plctag "${THIRD_PARTY_LIBRARY_DIR}/libplctag/bin/plctag.dll")
    elseif(EXISTS "${THIRD_PARTY_LIBRARY_DIR}/libplctag/lib/plctag.dll")
      set(_plctag "${THIRD_PARTY_LIBRARY_DIR}/libplctag/lib/plctag.dll")
    endif()
  endif()

  set(_use_wdq OFF)
  if(ARG_QT)
    set(_use_wdq ON)
  endif()

  # 仅共享库构建时拷贝 driver DLL；静态库 TARGET_FILE 是 .lib，脚本内会跳过
  set(_driver_dll "")
  if(TARGET vision_plc_driver AND VISION_PLC_BUILD_SHARED)
    set(_driver_dll "$<TARGET_FILE:vision_plc_driver>")
  endif()

  add_custom_command(TARGET ${target} POST_BUILD
    COMMAND ${CMAKE_COMMAND}
      "-DEXE=$<TARGET_FILE:${target}>"
      "-DQT_BIN=${_qt_bin}"
      "-DUSE_WINDEPLOYQT=${_use_wdq}"
      "-DWDQ_MODE=$<IF:$<CONFIG:Debug>,debug,release>"
      "-DPLCTAG_DLL=${_plctag}"
      "-DPLC_DRIVER_DLL=${_driver_dll}"
      -P "${VISION_PLC_DEPLOY_EXE_RUNTIME_SCRIPT}"
    COMMENT "Deploy runtime beside ${target} (Qt/plctag/MSVC as needed)"
    VERBATIM)
endfunction()
