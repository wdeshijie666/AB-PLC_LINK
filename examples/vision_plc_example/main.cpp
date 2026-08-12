/**
 * @file main.cpp
 * @brief V0.2 视觉 PLC 驱动示例（CameraToPLC_Int / PLCToCamera_Int）。
 */
#include <chrono>
#include <iostream>
#include <thread>

#include "vision_plc/vision_plc_driver.h"

namespace {

vision_plc::VisionLogResultBatch MakeOkResults(double x_mm) {
  vision_plc::VisionLogResultBatch batch{};
  batch[0].status = vision_plc::VisionInspectStatus::kOk;
  batch[0].offset_x_mm = x_mm;
  batch[0].diameter_mm = 100.0;
  batch[0].length_mm = 900.0;
  return batch;
}

void OnPlcTrigger(vision_plc::VisionPlcDriver* driver, vision_plc::VisionStation station,
                  const vision_plc::VisionTriggerCommand& cmd) {
  if (!cmd.active) {
    return;
  }
  std::cout << "[Vision] station=R" << static_cast<int>(station) << " triggered\n";

  driver->WriteLogResults(station, MakeOkResults(1.23));
  driver->WriteSequenceCompleted(station, true);
}

}  // namespace

int main() {
  vision_plc::VisionPlcDriver driver;

  vision_plc::VisionPlcTagConfig tags;
  tags.camera_to_plc = "CameraToPLC_Int";
  tags.plc_to_camera = "PLCToCamera_Int";
  driver.SetTagConfig(tags);

  vision_plc::PlcConnectionConfig conn;
  conn.gateway = "192.168.1.10";

  if (!driver.Connect(conn).ok()) {
    std::cerr << "Connect failed\n";
    return 1;
  }

  driver.SetTriggerCallback([&driver](vision_plc::VisionStation station,
                                      const vision_plc::VisionTriggerCommand& cmd) {
    OnPlcTrigger(&driver, station, cmd);
  });

  driver.StartHeartbeat(2000);

  // 仿真：PLC 置 PLCToCamera_Int[0].1（R05/R07 共用触发）
  driver.SimulatePlcTrigger(vision_plc::VisionStation::kR05, true);

  for (int i = 0; i < 3; ++i) {
    vision_plc::VisionTriggerCommand cmd;
    driver.PollTrigger(vision_plc::VisionStation::kR05, &cmd);
    driver.PollTrigger(vision_plc::VisionStation::kR07, &cmd);
    driver.PollTrigger(vision_plc::VisionStation::kR09, &cmd);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }

  driver.StopHeartbeat();
  driver.Disconnect();
  std::cout << "vision_plc_example finished\n";
  return 0;
}
