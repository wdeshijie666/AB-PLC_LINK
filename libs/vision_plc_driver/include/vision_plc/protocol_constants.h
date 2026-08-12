/**
 * @file protocol_constants.h
 * @brief CameraPC_Interface V0.2 常量（Auto_Cutting2 PLC 视觉交换）。
 *
 * 双 Tag 模型（Logix INT 数组，下标即 Excel 中 [n]）：
 *   PLCToCamera_Int  — PLC→视觉：触发位在 [0].1 / [0].2
 *   CameraToPLC_Int  — 视觉→PLC：心跳 [0].0 每 2s 0/1 跳变、完成位 [0].1/.2、Log [10..99]
 *
 * 除心跳外，CameraToPLC 数据由 PLC 侧清零（协议说明）。
 */
#pragma once

#include <cstddef>
#include <cstdint>

namespace vision_plc {

inline constexpr const char* kProtocolVersion = "V0.2";

/** 默认 Controller Tag 名（可在 VisionPlcTagConfig 覆盖）。 */
inline constexpr const char* kDefaultTagCameraToPlc = "CameraToPLC_Int";
inline constexpr const char* kDefaultTagPlcToCamera = "PLCToCamera_Int";

/** INT 数组长度（CameraToPLC / PLCToCamera 均为 [0..99]）。 */
inline constexpr std::size_t kIntExchangeSize = 100;

/** 控制字下标：CameraToPLC_Int[0] / PLCToCamera_Int[0]。 */
inline constexpr std::size_t kControlWordIndex = 0;

/** CameraToPLC_Int[0] / PLCToCamera_Int[0] 位定义。 */
enum ControlBit : int {
  kHeartBeatBit = 0,
  kR05R07Bit = 1,  // R05_R07 Trigger / Vision Sequence Completed
  kR09Bit = 2,     // R09 Trigger / Vision Sequence Completed
};

/** 视觉工位：R05/R07 共用 PLCToCamera_Int[0].1，结果区分开。 */
enum class VisionStation : std::uint8_t { kR05 = 5, kR07 = 7, kR09 = 9 };

/** 各工位 Log 结果在 CameraToPLC_Int 中的起始下标。 */
inline constexpr std::size_t kResultBaseR05 = 10;
inline constexpr std::size_t kResultBaseR07 = 40;
inline constexpr std::size_t kResultBaseR09 = 70;

inline constexpr std::size_t kVisionLogFieldCount = 6;
inline constexpr std::size_t kVisionLogCount = 5;

enum VisionLogFieldOffset : std::size_t {
  kStatus = 0,
  kOffsetX = 1,
  kOffsetY = 2,
  kOffsetR = 3,
  kDiameter = 4,
  kLength = 5,
};

enum class VisionInspectStatus : std::int32_t {
  kDefault = 0,
  kOk = 1,
  kNg = 2,
  kNotLog = 3,
};

inline constexpr double kScaleMmX100 = 100.0;
inline constexpr double kScaleMmX10 = 10.0;

inline constexpr int kDefaultHeartbeatMs = 2000;

}  // namespace vision_plc
