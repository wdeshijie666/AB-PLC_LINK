/**
 * @file bitfield_utils.h
 * @brief 控制字按位读写（PLCToCamera_Int[0] / CameraToPLC_Int[0]，INT 低 16 位有效）。
 */
#pragma once

#include <cstdint>

namespace vision_plc {

inline bool ReadWordBit(std::int32_t word, int bit_index) {
  return (word & (static_cast<std::int32_t>(1) << bit_index)) != 0;
}

inline std::int32_t WriteWordBit(std::int32_t word, int bit_index, bool value) {
  const auto mask = static_cast<std::int32_t>(1) << bit_index;
  if (value) {
    return word | mask;
  }
  return word & ~mask;
}

}  // namespace vision_plc
