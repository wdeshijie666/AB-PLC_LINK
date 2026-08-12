# 将可执行文件运行依赖部署到 exe 同目录，便于整目录拷到客户机直接运行。
# 参数：
#   -DEXE=                目标 exe 路径（必填）
#   -DQT_BIN=             Qt bin（含 windeployqt.exe）；USE_WINDEPLOYQT=ON 时使用
#   -DUSE_WINDEPLOYQT=ON|OFF
#   -DWDQ_MODE=release|debug
#   -DPLCTAG_DLL=         plctag.dll 绝对路径（可选）
#   -DPLC_DRIVER_DLL=     vision_plc_driver.dll（仅动态库构建时，可选）
if(NOT EXE OR NOT EXISTS "${EXE}")
  message(FATAL_ERROR "deploy_exe_runtime.cmake requires -DEXE= existing executable")
endif()

get_filename_component(DST "${EXE}" DIRECTORY)

# 1) Qt 依赖 + 插件（platforms 等）+ 编译器运行库
if(USE_WINDEPLOYQT AND QT_BIN AND EXISTS "${QT_BIN}/windeployqt.exe")
  if(NOT WDQ_MODE)
    set(WDQ_MODE "release")
  endif()
  set(_wdq_args --compiler-runtime --no-translations --no-system-d3d-compiler --no-opengl-sw)
  if(WDQ_MODE STREQUAL "debug")
    list(APPEND _wdq_args --debug)
  else()
    list(APPEND _wdq_args --release)
  endif()
  execute_process(
    COMMAND "${QT_BIN}/windeployqt.exe" ${_wdq_args} "${EXE}"
    WORKING_DIRECTORY "${DST}"
    RESULT_VARIABLE _wdq_rc
    OUTPUT_VARIABLE _wdq_out
    ERROR_VARIABLE _wdq_err)
  if(NOT _wdq_rc EQUAL 0)
    message(WARNING "windeployqt failed (rc=${_wdq_rc}): ${_wdq_err}")
  else()
    message(STATUS "windeployqt OK -> ${DST}")
  endif()
elseif(USE_WINDEPLOYQT)
  message(WARNING "windeployqt not found (QT_BIN=${QT_BIN}); Qt DLLs may be missing on clean PC")
endif()

# 2) libplctag
if(PLCTAG_DLL AND EXISTS "${PLCTAG_DLL}")
  execute_process(COMMAND ${CMAKE_COMMAND} -E copy_if_different "${PLCTAG_DLL}" "${DST}/")
  message(STATUS "Copied plctag.dll")
endif()

# 3) 动态库形态的 vision_plc_driver
if(PLC_DRIVER_DLL AND EXISTS "${PLC_DRIVER_DLL}")
  get_filename_component(_drv_ext "${PLC_DRIVER_DLL}" EXT)
  if(_drv_ext STREQUAL ".dll")
    execute_process(COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${PLC_DRIVER_DLL}" "${DST}/")
    message(STATUS "Copied vision_plc_driver.dll")
  endif()
endif()

# 4) 再覆盖一份较新的 MSVC CRT（纯净机兜底；与 windeployqt 互补）
set(_msvc_script "${CMAKE_CURRENT_LIST_DIR}/deploy_msvc_runtime.cmake")
if(EXISTS "${_msvc_script}")
  execute_process(COMMAND ${CMAKE_COMMAND} -DDST=${DST} -P "${_msvc_script}")
endif()
