/**
 * @file vision_plc_driver.h
 * @brief 视觉端 AB PLC 驱动（CameraPC_Interface V0.2）。
 *
 * 典型时序：
 *   1. Connect → StartHeartbeat（CameraToPLC_Int[0].0 每 2s 0/1 跳变）
 *   2. PollTrigger：读 PLCToCamera_Int[0].1/.2，可选自动清触发位
 *   3. 拍照/算法 → WriteLogResults → WriteSequenceCompleted
 *
 * 回调在锁外触发，可安全调用 Write* 系列。
 */
#pragma once

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>

#include "vision_plc/driver_config.h"
#include "vision_plc/error.h"
#include "vision_plc/export.h"
#include "vision_plc/plc_transport.h"
#include "vision_plc/vision_types.h"

namespace vision_plc {

using VisionTriggerCallback =
    std::function<void(VisionStation station, const VisionTriggerCommand& cmd)>;

class VISION_PLC_API VisionPlcDriver {
 public:
  VisionPlcDriver();
  ~VisionPlcDriver();

  VisionPlcDriver(const VisionPlcDriver&) = delete;
  VisionPlcDriver& operator=(const VisionPlcDriver&) = delete;

  void SetTagConfig(const VisionPlcTagConfig& config);
  void SetTransport(std::unique_ptr<IPlcTransport> transport);

  /**
   * 打开连接并立刻探测读写两侧数据区；探测失败则视为未连上并断开。
   * 调用前应已 SetTagConfig / SetTransport（真机用 libplctag 传输）。
   */
  Status Connect(const PlcConnectionConfig& config);
  void Disconnect();
  bool IsConnected() const;

  /** 维护 CameraToPLC_Int[0].0 心跳，每 interval_ms 在 0/1 间跳变。 */
  Status StartHeartbeat(int interval_ms = kDefaultHeartbeatMs);
  void StopHeartbeat();

  /**
   * 读 PLCToCamera_Int 触发位；R05/R07 共用 [0].1，R09 用 [0].2。
   * auto_clear_trigger=true 时视觉侧清 0（PLC 也会清，双保险）。
   */
  Status PollTrigger(VisionStation station, VisionTriggerCommand* cmd,
                     bool auto_clear_trigger = true);

  /**
   * 只读查看心跳与 R05/R09 请求位，不清位、不写回。
   * 任一输出指针可为 nullptr（表示不关心该项）。
   */
  Status ReadMonitorBits(bool* heartbeat, bool* r05_trigger, bool* r09_trigger);

  /** 写 CameraToPLC_Int[0].1/.2：视觉流程完成。 */
  Status WriteSequenceCompleted(VisionStation station, bool completed);

  /** 写 CameraToPLC_Int 中对应工位 5 根 Log×6 字段（INT 刻度）。 */
  Status WriteLogResults(VisionStation station, const VisionLogResultBatch& results);

  void SetTriggerCallback(VisionTriggerCallback cb);

  /** 测试：模拟 PLC 置 PLCToCamera_Int 触发位。 */
  Status SimulatePlcTrigger(VisionStation station, bool active = true);

 private:
  int TriggerBitIndex(VisionStation station) const;
  int CompletedBitIndex(VisionStation station) const;
  std::size_t ResultBase(VisionStation station) const;

  Status ReadPlcToCamera(std::vector<std::int32_t>* data);
  Status WritePlcToCamera(const std::vector<std::int32_t>& data);
  Status ReadCameraToPlc(std::vector<std::int32_t>* data);
  Status WriteCameraToPlc(const std::vector<std::int32_t>& data);

  Status ReadPlcToCameraWord(std::size_t index, std::int32_t* value);
  Status WritePlcToCameraWord(std::size_t index, std::int32_t value);
  Status ReadCameraToPlcWord(std::size_t index, std::int32_t* value);
  Status WriteCameraToPlcWord(std::size_t index, std::int32_t value);

  Status ReadPlcToCameraBit(int bit_index, bool* value);
  Status WritePlcToCameraBit(int bit_index, bool value);
  Status ReadCameraToPlcBit(int bit_index, bool* value);
  Status WriteCameraToPlcBit(int bit_index, bool value);

  void HeartbeatLoop(int interval_ms);

  mutable std::mutex mutex_;
  VisionPlcTagConfig tags_;
  std::unique_ptr<IPlcTransport> transport_;
  VisionTriggerCallback trigger_cb_;

  std::thread heartbeat_thread_;
  std::atomic<bool> heartbeat_running_{false};
};

}  // namespace vision_plc
