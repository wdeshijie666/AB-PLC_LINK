/**
 * @file error.h
 * @brief 驱动操作返回值；所有公开 API 均返回 Status 或 bool。
 */
#pragma once

#include <string>

#include "vision_plc/export.h"

namespace vision_plc {

enum class ErrorCode {
  kOk = 0,
  kNotConnected,       // 未 Connect 或 Transport 已断开
  kTransportFailed,    // Tag 读写失败
  kTimeout,
  kInvalidArgument,
  kProtocolMismatch,
};

/** 错误码转英文字符串，便于日志。 */
VISION_PLC_API const char* ErrorCodeToString(ErrorCode code);

struct Status {
  ErrorCode code = ErrorCode::kOk;
  std::string message;

  bool ok() const { return code == ErrorCode::kOk; }
  static Status Ok() { return {}; }
  static Status Fail(ErrorCode code, std::string message = {});
};

}  // namespace vision_plc
