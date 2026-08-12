/**
 * @file libplctag_transport.cpp
 * @brief libplctag 读写 Logix INT 数组 Tag（现场 CameraToPLC_Int / PLCToCamera_Int）。
 *
 * 上层仍用 int32 向量承载；读写时按 16 位元素转换，写时钳位到 INT 范围。
 */
#ifdef VISION_PLC_HAS_LIBPLCTAG

#include "vision_plc/plc_transport.h"

#include <libplctag.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <unordered_map>

namespace vision_plc {
namespace {

constexpr int kIntElemSizeBytes = 2;

std::int16_t ClampToInt16(std::int32_t value) {
  return static_cast<std::int16_t>(
      std::max<std::int32_t>(-32768, std::min<std::int32_t>(32767, value)));
}

class LibPlcTagTransport final : public IPlcTransport {
 public:
  ~LibPlcTagTransport() override { Disconnect(); }

  Status Connect(const PlcConnectionConfig& config) override {
    // libplctag 无独立会话 API：此处只保存参数并标记可读写；
    // 真实连通性由上层 Connect 探测读（或首次 Read/Write）确认。
    if (config.gateway.empty()) {
      return Status::Fail(ErrorCode::kInvalidArgument, "gateway is empty");
    }
    Disconnect();
    config_ = config;
    // 去掉 path 中空格，避免「1, 0」这类写法导致 CIP 路由异常/超时。
    config_.path.erase(std::remove(config_.path.begin(), config_.path.end(), ' '),
                       config_.path.end());
    connected_ = true;
    return Status::Ok();
  }

  void Disconnect() override {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& kv : handles_) {
      if (kv.second >= 0) {
        plc_tag_destroy(kv.second);
      }
    }
    handles_.clear();
    connected_ = false;
  }

  bool IsConnected() const override { return connected_; }

  Status ReadDIntArray(const std::string& tag, std::size_t count,
                       std::vector<std::int32_t>* out) override {
    if (!connected_) {
      return Status::Fail(ErrorCode::kNotConnected);
    }
    std::lock_guard<std::mutex> lock(mutex_);
    int create_rc = PLCTAG_STATUS_OK;
    const int handle = AcquireTag(tag, static_cast<int>(count), &create_rc);
    if (handle < 0) {
      connected_ = false;
      return Status::Fail(ErrorCode::kTransportFailed,
                          std::string("plc_tag_create failed: ") +
                              plc_tag_decode_error(create_rc));
    }
    const int read_rc = plc_tag_read(handle, config_.timeout_ms);
    if (read_rc != PLCTAG_STATUS_OK) {
      connected_ = false;
      return Status::Fail(ErrorCode::kTransportFailed,
                          std::string("plc_tag_read failed: ") +
                              plc_tag_decode_error(read_rc));
    }
    out->resize(count);
    for (std::size_t i = 0; i < count; ++i) {
      const int byte_off = static_cast<int>(i) * kIntElemSizeBytes;
      (*out)[i] = static_cast<std::int32_t>(plc_tag_get_int16(handle, byte_off));
    }
    return Status::Ok();
  }

  Status WriteDIntArray(const std::string& tag,
                        const std::vector<std::int32_t>& data) override {
    if (!connected_) {
      return Status::Fail(ErrorCode::kNotConnected);
    }
    std::lock_guard<std::mutex> lock(mutex_);
    int create_rc = PLCTAG_STATUS_OK;
    const int handle = AcquireTag(tag, static_cast<int>(data.size()), &create_rc);
    if (handle < 0) {
      connected_ = false;
      return Status::Fail(ErrorCode::kTransportFailed,
                          std::string("plc_tag_create failed: ") +
                              plc_tag_decode_error(create_rc));
    }
    for (std::size_t i = 0; i < data.size(); ++i) {
      const int byte_off = static_cast<int>(i) * kIntElemSizeBytes;
      plc_tag_set_int16(handle, byte_off, ClampToInt16(data[i]));
    }
    const int write_rc = plc_tag_write(handle, config_.timeout_ms);
    if (write_rc != PLCTAG_STATUS_OK) {
      connected_ = false;
      return Status::Fail(ErrorCode::kTransportFailed,
                          std::string("plc_tag_write failed: ") +
                              plc_tag_decode_error(write_rc));
    }
    return Status::Ok();
  }

 private:
  // create_rc_out：失败时带回 plc_tag_create 的错误码，供 decode。
  int AcquireTag(const std::string& tag, int element_count, int* create_rc_out) {
    auto it = handles_.find(tag);
    if (it != handles_.end()) {
      if (create_rc_out != nullptr) {
        *create_rc_out = PLCTAG_STATUS_OK;
      }
      return it->second;
    }
    // 现场 Tag 为 INT[100]：elem_size=2。
    const std::string attr = "protocol=ab_eip&gateway=" + config_.gateway + "&path=" +
                             config_.path + "&cpu=lgx&elem_size=2&elem_count=" +
                             std::to_string(element_count) + "&name=" + tag;
    const int handle = plc_tag_create(attr.c_str(), config_.timeout_ms);
    if (create_rc_out != nullptr) {
      *create_rc_out = handle;
    }
    if (handle >= 0) {
      handles_.emplace(tag, handle);
      if (create_rc_out != nullptr) {
        *create_rc_out = PLCTAG_STATUS_OK;
      }
    }
    return handle;
  }

  PlcConnectionConfig config_;
  std::atomic<bool> connected_{false};
  std::mutex mutex_;
  std::unordered_map<std::string, int> handles_;
};

}  // namespace

std::unique_ptr<IPlcTransport> CreateLibPlcTagTransport() {
  return std::make_unique<LibPlcTagTransport>();
}

}  // namespace vision_plc

#endif
