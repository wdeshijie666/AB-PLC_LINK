/**
 * @file vision_types.h
 * @brief V0.2 视觉触发与 Log 检测结果结构。
 */
#pragma once

#include <array>
#include <cstdint>

#include "vision_plc/protocol_constants.h"

namespace vision_plc {

/** PollTrigger 解析结果：对应 PLCToCamera_Int[0] 的触发位。 */
struct VisionTriggerCommand {
  bool active = false;
};

/** 单根 Log 检测输出，WriteLogResults 写入 CameraToPLC_Int（INT 刻度，写时钳位）。 */
struct VisionLogResult {
  VisionInspectStatus status = VisionInspectStatus::kDefault;
  double offset_x_mm = 0.0;
  double offset_y_mm = 0.0;
  double offset_r_deg = 0.0;
  double diameter_mm = 0.0;
  double length_mm = 0.0;

  std::int32_t ScaledOffsetX() const {
    return static_cast<std::int32_t>(offset_x_mm * kScaleMmX100);
  }
  std::int32_t ScaledOffsetY() const {
    return static_cast<std::int32_t>(offset_y_mm * kScaleMmX100);
  }
  std::int32_t ScaledOffsetR() const {
    return static_cast<std::int32_t>(offset_r_deg * kScaleMmX100);
  }
  std::int32_t ScaledDiameter() const {
    return static_cast<std::int32_t>(diameter_mm * kScaleMmX10);
  }
  std::int32_t ScaledLength() const {
    return static_cast<std::int32_t>(length_mm * kScaleMmX10);
  }
};

using VisionLogResultBatch = std::array<VisionLogResult, kVisionLogCount>;

}  // namespace vision_plc
