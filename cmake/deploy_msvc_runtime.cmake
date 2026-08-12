# 将 MSVC x64 CRT 拷到 -DDST=，便于纯净机无装 VC 红包也能跑。
if(NOT DST)
  message(FATAL_ERROR "deploy_msvc_runtime.cmake requires -DDST=")
endif()
file(MAKE_DIRECTORY "${DST}")

set(_msvc_dlls
  msvcp140.dll
  msvcp140_1.dll
  msvcp140_2.dll
  vcruntime140.dll
  vcruntime140_1.dll
  concrt140.dll)

set(_msvc_src_dirs "")
file(GLOB _vs2022_crt
  "C:/Program Files/Microsoft Visual Studio/2022/*/VC/Redist/MSVC/*/x64/Microsoft.VC143.CRT"
  "C:/Program Files (x86)/Microsoft Visual Studio/2022/*/VC/Redist/MSVC/*/x64/Microsoft.VC143.CRT")
list(REVERSE _vs2022_crt)
list(APPEND _msvc_src_dirs ${_vs2022_crt})
if(DEFINED ENV{VCToolsRedistDir} AND NOT "$ENV{VCToolsRedistDir}" STREQUAL "")
  list(APPEND _msvc_src_dirs "$ENV{VCToolsRedistDir}/x64/Microsoft.VC143.CRT")
endif()
list(APPEND _msvc_src_dirs "C:/Windows/System32")

set(_msvc_copied 0)
set(_msvc_from "")
foreach(_name IN LISTS _msvc_dlls)
  set(_found "")
  foreach(_dir IN LISTS _msvc_src_dirs)
    if(EXISTS "${_dir}/${_name}")
      set(_found "${_dir}/${_name}")
      if(_msvc_from STREQUAL "")
        set(_msvc_from "${_dir}")
      endif()
      break()
    endif()
  endforeach()
  if(_found STREQUAL "")
    continue()
  endif()
  execute_process(COMMAND ${CMAKE_COMMAND} -E copy_if_different "${_found}" "${DST}/${_name}")
  math(EXPR _msvc_copied "${_msvc_copied}+1")
endforeach()
if(_msvc_copied GREATER 0)
  message(STATUS "Copied ${_msvc_copied} MSVC runtime DLL(s) from ${_msvc_from}")
endif()
