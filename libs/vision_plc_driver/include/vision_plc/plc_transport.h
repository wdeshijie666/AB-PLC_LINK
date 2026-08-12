/**
 * @file plc_transport.h
 * @brief PLC Tag 读写抽象（现场为 Logix INT 数组；接口用 int32 向量承载）。
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "vision_plc/driver_config.h"
#include "vision_plc/error.h"
#include "vision_plc/export.h"

namespace vision_plc {

class IPlcTransport {
 public:
  virtual ~IPlcTransport() = default;

  virtual Status Connect(const PlcConnectionConfig& config) = 0;
  virtual void Disconnect() = 0;
  virtual bool IsConnected() const = 0;

  virtual Status ReadDIntArray(const std::string& tag, std::size_t count,
                               std::vector<std::int32_t>* out) = 0;
  virtual Status WriteDIntArray(const std::string& tag,
                                const std::vector<std::int32_t>& data) = 0;
};

VISION_PLC_API std::unique_ptr<IPlcTransport> CreateMemoryTransport();

#ifdef VISION_PLC_HAS_LIBPLCTAG
VISION_PLC_API std::unique_ptr<IPlcTransport> CreateLibPlcTagTransport();
#endif

}  // namespace vision_plc
