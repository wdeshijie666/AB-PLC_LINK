/**
 * @file export.h
 * @brief 动态库导出宏；静态库编译时 VISION_PLC_API 为空。
 */
#pragma once

#if defined(_WIN32) && defined(VISION_PLC_BUILD_SHARED)
#if defined(VISION_PLC_DRIVER_EXPORTS)
#define VISION_PLC_API __declspec(dllexport)
#else
#define VISION_PLC_API __declspec(dllimport)
#endif
#else
#define VISION_PLC_API
#endif
