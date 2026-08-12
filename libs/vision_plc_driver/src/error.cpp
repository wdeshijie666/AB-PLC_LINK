/**
 * @file error.cpp
 * @brief ErrorCodeToString 与 Status::Fail 实现。
 */
#include "vision_plc/error.h"

namespace vision_plc {

const char* ErrorCodeToString(ErrorCode code) {
  switch (code) {
    case ErrorCode::kOk:
      return "Ok";
    case ErrorCode::kNotConnected:
      return "NotConnected";
    case ErrorCode::kTransportFailed:
      return "TransportFailed";
    case ErrorCode::kTimeout:
      return "Timeout";
    case ErrorCode::kInvalidArgument:
      return "InvalidArgument";
    case ErrorCode::kProtocolMismatch:
      return "ProtocolMismatch";
    default:
      return "Unknown";
  }
}

Status Status::Fail(ErrorCode code, std::string message) {
  Status s;
  s.code = code;
  s.message = std::move(message);
  return s;
}

}  // namespace vision_plc
