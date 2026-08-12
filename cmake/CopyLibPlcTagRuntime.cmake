# 将 plctag.dll 拷贝到可执行文件输出目录，便于构建后直接运行实机示例。
function(vision_plc_copy_libplctag_runtime target)
  if(NOT WIN32)
    return()
  endif()
  set(_dll "${THIRD_PARTY_LIBRARY_DIR}/libplctag/bin/plctag.dll")
  if(NOT EXISTS "${_dll}")
    set(_dll "${THIRD_PARTY_LIBRARY_DIR}/libplctag/lib/plctag.dll")
  endif()
  if(EXISTS "${_dll}")
    add_custom_command(TARGET ${target} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${_dll}"
        "$<TARGET_FILE_DIR:${target}>"
      VERBATIM
    )
  endif()
endfunction()
