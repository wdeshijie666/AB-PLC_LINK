/**
 * @file driver_config.h
 * @brief Tag 名与工位布局配置（V0.2 双 INT 数组）。
 */
#pragma once

#include <cstddef>
#include <string>

#include "vision_plc/protocol_constants.h"

namespace vision_plc {

/**
 * PLC Tag 配置；Tag 名与结果区起始下标均可按项目修改。
 */
struct VisionPlcTagConfig {
  /** 视觉→PLC，含心跳、完成位、检测结果。 */
  std::string camera_to_plc = kDefaultTagCameraToPlc;
  /** PLC→视觉，含拍照触发位。 */
  std::string plc_to_camera = kDefaultTagPlcToCamera;

  std::size_t result_base_r05 = kResultBaseR05;
  std::size_t result_base_r07 = kResultBaseR07;
  std::size_t result_base_r09 = kResultBaseR09;

  /** INT 数组元素个数，默认 100。 */
  std::size_t int_array_size = kIntExchangeSize;
};

struct PlcConnectionConfig {
  std::string gateway;
  std::string path = "1,0";
  int timeout_ms = 5000;
};

}  // namespace vision_plc
