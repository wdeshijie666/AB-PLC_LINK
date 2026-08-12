/**
 * @file memory_transport.cpp
 * @brief 内存 INT Tag 仿真（元素以 int32 存，语义同现场 INT）。
 */
#include "vision_plc/plc_transport.h"

#include <atomic>
#include <mutex>
#include <unordered_map>

namespace vision_plc {
namespace {

class MemoryTransport final : public IPlcTransport {
 public:
  Status Connect(const PlcConnectionConfig& config) override {
    (void)config;
    connected_ = true;
    return Status::Ok();
  }

  void Disconnect() override {
    std::lock_guard<std::mutex> lock(mutex_);
    connected_ = false;
  }

  bool IsConnected() const override { return connected_; }

  Status ReadDIntArray(const std::string& tag, std::size_t count,
                       std::vector<std::int32_t>* out) override {
    if (!connected_) {
      return Status::Fail(ErrorCode::kNotConnected);
    }
    std::lock_guard<std::mutex> lock(mutex_);
    auto& buf = tags_[tag];
    if (buf.size() < count) {
      buf.resize(count, 0);
    }
    out->assign(buf.begin(), buf.begin() + static_cast<std::ptrdiff_t>(count));
    return Status::Ok();
  }

  Status WriteDIntArray(const std::string& tag,
                        const std::vector<std::int32_t>& data) override {
    if (!connected_) {
      return Status::Fail(ErrorCode::kNotConnected);
    }
    std::lock_guard<std::mutex> lock(mutex_);
    tags_[tag] = data;
    return Status::Ok();
  }

 private:
  std::atomic<bool> connected_{false};
  std::mutex mutex_;
  std::unordered_map<std::string, std::vector<std::int32_t>> tags_;
};

}  // namespace

std::unique_ptr<IPlcTransport> CreateMemoryTransport() {
  return std::make_unique<MemoryTransport>();
}

}  // namespace vision_plc
