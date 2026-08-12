/**
 * @file vision_plc_driver.cpp
 * @brief V0.2 双 Tag INT 交换实现。
 */
#include "vision_plc/vision_plc_driver.h"

#include <chrono>
#include <thread>

#include "vision_plc/bitfield_utils.h"

namespace vision_plc {

VisionPlcDriver::VisionPlcDriver() {
  transport_ = CreateMemoryTransport();
}

VisionPlcDriver::~VisionPlcDriver() {
  StopHeartbeat();
  Disconnect();
}

void VisionPlcDriver::SetTagConfig(const VisionPlcTagConfig& config) {
  std::lock_guard<std::mutex> lock(mutex_);
  tags_ = config;
}

void VisionPlcDriver::SetTransport(std::unique_ptr<IPlcTransport> transport) {
  std::lock_guard<std::mutex> lock(mutex_);
  transport_ = std::move(transport);
}

Status VisionPlcDriver::Connect(const PlcConnectionConfig& config) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (transport_ == nullptr) {
    return Status::Fail(ErrorCode::kTransportFailed, "transport is null");
  }
  if (config.gateway.empty()) {
    return Status::Fail(ErrorCode::kInvalidArgument, "gateway is empty");
  }

  Status st = transport_->Connect(config);
  if (!st.ok()) {
    return st;
  }

  // libplctag 的 Connect 本身不握手；此处读两侧控制字，确认网络与 Tag 名可用。
  std::int32_t word = 0;
  st = ReadPlcToCameraWord(kControlWordIndex, &word);
  if (!st.ok()) {
    transport_->Disconnect();
    if (st.message.empty()) {
      st.message = "probe plc_to_camera failed";
    } else {
      st.message = "probe plc_to_camera: " + st.message;
    }
    return st;
  }
  st = ReadCameraToPlcWord(kControlWordIndex, &word);
  if (!st.ok()) {
    transport_->Disconnect();
    if (st.message.empty()) {
      st.message = "probe camera_to_plc failed";
    } else {
      st.message = "probe camera_to_plc: " + st.message;
    }
    return st;
  }
  return Status::Ok();
}

void VisionPlcDriver::Disconnect() {
  StopHeartbeat();
  std::lock_guard<std::mutex> lock(mutex_);
  if (transport_ != nullptr) {
    transport_->Disconnect();
  }
}

bool VisionPlcDriver::IsConnected() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return transport_ != nullptr && transport_->IsConnected();
}

int VisionPlcDriver::TriggerBitIndex(VisionStation station) const {
  switch (station) {
    case VisionStation::kR05:
    case VisionStation::kR07:
      return kR05R07Bit;
    case VisionStation::kR09:
      return kR09Bit;
    default:
      return kR05R07Bit;
  }
}

int VisionPlcDriver::CompletedBitIndex(VisionStation station) const {
  return TriggerBitIndex(station);
}

std::size_t VisionPlcDriver::ResultBase(VisionStation station) const {
  switch (station) {
    case VisionStation::kR05:
      return tags_.result_base_r05;
    case VisionStation::kR07:
      return tags_.result_base_r07;
    case VisionStation::kR09:
      return tags_.result_base_r09;
    default:
      return tags_.result_base_r05;
  }
}

Status VisionPlcDriver::ReadPlcToCamera(std::vector<std::int32_t>* data) {
  return transport_->ReadDIntArray(tags_.plc_to_camera, tags_.int_array_size, data);
}

Status VisionPlcDriver::WritePlcToCamera(const std::vector<std::int32_t>& data) {
  return transport_->WriteDIntArray(tags_.plc_to_camera, data);
}

Status VisionPlcDriver::ReadCameraToPlc(std::vector<std::int32_t>* data) {
  return transport_->ReadDIntArray(tags_.camera_to_plc, tags_.int_array_size, data);
}

Status VisionPlcDriver::WriteCameraToPlc(const std::vector<std::int32_t>& data) {
  return transport_->WriteDIntArray(tags_.camera_to_plc, data);
}

Status VisionPlcDriver::ReadPlcToCameraWord(std::size_t index, std::int32_t* value) {
  std::vector<std::int32_t> buf;
  Status st = ReadPlcToCamera(&buf);
  if (!st.ok()) {
    return st;
  }
  if (index >= buf.size()) {
    return Status::Fail(ErrorCode::kInvalidArgument, "plc_to_camera index out of range");
  }
  *value = buf[index];
  return Status::Ok();
}

Status VisionPlcDriver::WritePlcToCameraWord(std::size_t index, std::int32_t value) {
  std::vector<std::int32_t> buf;
  Status st = ReadPlcToCamera(&buf);
  if (!st.ok()) {
    return st;
  }
  if (index >= buf.size()) {
    buf.resize(index + 1, 0);
  }
  buf[index] = value;
  return WritePlcToCamera(buf);
}

Status VisionPlcDriver::ReadCameraToPlcWord(std::size_t index, std::int32_t* value) {
  std::vector<std::int32_t> buf;
  Status st = ReadCameraToPlc(&buf);
  if (!st.ok()) {
    return st;
  }
  if (index >= buf.size()) {
    return Status::Fail(ErrorCode::kInvalidArgument, "camera_to_plc index out of range");
  }
  *value = buf[index];
  return Status::Ok();
}

Status VisionPlcDriver::WriteCameraToPlcWord(std::size_t index, std::int32_t value) {
  std::vector<std::int32_t> buf;
  Status st = ReadCameraToPlc(&buf);
  if (!st.ok()) {
    return st;
  }
  if (index >= buf.size()) {
    buf.resize(index + 1, 0);
  }
  buf[index] = value;
  return WriteCameraToPlc(buf);
}

Status VisionPlcDriver::ReadPlcToCameraBit(int bit_index, bool* value) {
  std::int32_t word = 0;
  Status st = ReadPlcToCameraWord(kControlWordIndex, &word);
  if (!st.ok()) {
    return st;
  }
  *value = ReadWordBit(word, bit_index);
  return Status::Ok();
}

Status VisionPlcDriver::WritePlcToCameraBit(int bit_index, bool value) {
  std::int32_t word = 0;
  Status st = ReadPlcToCameraWord(kControlWordIndex, &word);
  if (!st.ok()) {
    return st;
  }
  word = WriteWordBit(word, bit_index, value);
  return WritePlcToCameraWord(kControlWordIndex, word);
}

Status VisionPlcDriver::ReadCameraToPlcBit(int bit_index, bool* value) {
  std::int32_t word = 0;
  Status st = ReadCameraToPlcWord(kControlWordIndex, &word);
  if (!st.ok()) {
    return st;
  }
  *value = ReadWordBit(word, bit_index);
  return Status::Ok();
}

Status VisionPlcDriver::WriteCameraToPlcBit(int bit_index, bool value) {
  std::int32_t word = 0;
  Status st = ReadCameraToPlcWord(kControlWordIndex, &word);
  if (!st.ok()) {
    return st;
  }
  word = WriteWordBit(word, bit_index, value);
  return WriteCameraToPlcWord(kControlWordIndex, word);
}

Status VisionPlcDriver::StartHeartbeat(int interval_ms) {
  if (heartbeat_running_.exchange(true)) {
    return Status::Ok();
  }
  heartbeat_thread_ = std::thread([this, interval_ms]() { HeartbeatLoop(interval_ms); });
  return Status::Ok();
}

void VisionPlcDriver::StopHeartbeat() {
  if (!heartbeat_running_.exchange(false)) {
    return;
  }
  if (heartbeat_thread_.joinable()) {
    heartbeat_thread_.join();
  }
}

void VisionPlcDriver::HeartbeatLoop(int interval_ms) {
  bool pulse = false;
  while (heartbeat_running_.load()) {
    pulse = !pulse;
    {
      std::lock_guard<std::mutex> lock(mutex_);
      if (transport_ != nullptr && transport_->IsConnected()) {
        WriteCameraToPlcBit(kHeartBeatBit, pulse);
      }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(interval_ms));
  }
}

Status VisionPlcDriver::PollTrigger(VisionStation station, VisionTriggerCommand* cmd,
                                    bool auto_clear_trigger) {
  if (cmd == nullptr) {
    return Status::Fail(ErrorCode::kInvalidArgument);
  }

  const int bit = TriggerBitIndex(station);
  VisionTriggerCallback cb_copy;
  bool invoke_cb = false;

  {
    std::lock_guard<std::mutex> lock(mutex_);
    std::int32_t word = 0;
    Status st = ReadPlcToCameraWord(kControlWordIndex, &word);
    if (!st.ok()) {
      return st;
    }

    cmd->active = ReadWordBit(word, bit);
    if (cmd->active) {
      invoke_cb = trigger_cb_ != nullptr;
      cb_copy = trigger_cb_;
      if (auto_clear_trigger) {
        word = WriteWordBit(word, bit, false);
        st = WritePlcToCameraWord(kControlWordIndex, word);
        if (!st.ok()) {
          return st;
        }
      }
    }
  }

  if (invoke_cb && cb_copy) {
    cb_copy(station, *cmd);
  }
  return Status::Ok();
}

Status VisionPlcDriver::ReadMonitorBits(bool* heartbeat, bool* r05_trigger,
                                        bool* r09_trigger) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (transport_ == nullptr || !transport_->IsConnected()) {
    return Status::Fail(ErrorCode::kNotConnected, "not connected");
  }

  // 心跳在视觉→PLC 控制字；R05/R09 请求在 PLC→视觉控制字。
  if (heartbeat != nullptr) {
    Status st = ReadCameraToPlcBit(kHeartBeatBit, heartbeat);
    if (!st.ok()) {
      return st;
    }
  }

  std::int32_t plc_word = 0;
  if (r05_trigger != nullptr || r09_trigger != nullptr) {
    Status st = ReadPlcToCameraWord(kControlWordIndex, &plc_word);
    if (!st.ok()) {
      return st;
    }
  }
  if (r05_trigger != nullptr) {
    *r05_trigger = ReadWordBit(plc_word, kR05R07Bit);
  }
  if (r09_trigger != nullptr) {
    *r09_trigger = ReadWordBit(plc_word, kR09Bit);
  }
  return Status::Ok();
}

Status VisionPlcDriver::WriteSequenceCompleted(VisionStation station, bool completed) {
  std::lock_guard<std::mutex> lock(mutex_);
  return WriteCameraToPlcBit(CompletedBitIndex(station), completed);
}

Status VisionPlcDriver::WriteLogResults(VisionStation station,
                                        const VisionLogResultBatch& results) {
  std::lock_guard<std::mutex> lock(mutex_);
  std::vector<std::int32_t> buf;
  Status st = ReadCameraToPlc(&buf);
  if (!st.ok()) {
    return st;
  }

  const std::size_t base = ResultBase(station);
  const std::size_t need = base + kVisionLogCount * kVisionLogFieldCount;
  if (buf.size() < need) {
    buf.resize(need, 0);
  }

  for (std::size_t i = 0; i < kVisionLogCount; ++i) {
    const std::size_t off = base + i * kVisionLogFieldCount;
    const VisionLogResult& r = results[i];
    buf[off + VisionLogFieldOffset::kStatus] = static_cast<std::int32_t>(r.status);
    buf[off + VisionLogFieldOffset::kOffsetX] = r.ScaledOffsetX();
    buf[off + VisionLogFieldOffset::kOffsetY] = r.ScaledOffsetY();
    buf[off + VisionLogFieldOffset::kOffsetR] = r.ScaledOffsetR();
    buf[off + VisionLogFieldOffset::kDiameter] = r.ScaledDiameter();
    buf[off + VisionLogFieldOffset::kLength] = r.ScaledLength();
  }
  return WriteCameraToPlc(buf);
}

void VisionPlcDriver::SetTriggerCallback(VisionTriggerCallback cb) {
  std::lock_guard<std::mutex> lock(mutex_);
  trigger_cb_ = std::move(cb);
}

Status VisionPlcDriver::SimulatePlcTrigger(VisionStation station, bool active) {
  std::lock_guard<std::mutex> lock(mutex_);
  return WritePlcToCameraBit(TriggerBitIndex(station), active);
}

}  // namespace vision_plc
