/**
 * @file main.cpp
 * @brief 实机 AB PLC 示例：libplctag + EtherNet/IP 读写 CameraToPLC_Int / PLCToCamera_Int。
 *
 * 用法：
 *   vision_plc_real_example --gateway 192.168.1.10 [--path 1,0] [--timeout 5000]
 *
 * 流程：Connect → StartHeartbeat → 轮询 PollTrigger → 写结果/完成位。
 * 需 PLC 侧已创建对应 INT[100] Tag，且网络可达。
 */
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>

#include "vision_plc/plc_transport.h"
#include "vision_plc/vision_plc_driver.h"

namespace {

std::atomic<bool> g_running{true};

void OnSignal(int) { g_running = false; }

void PrintUsage(const char* prog) {
  std::cerr << "Usage: " << prog
            << " --gateway <ip> [--path 1,0] [--timeout <ms>]\n"
            << "  --gateway   PLC IP (required)\n"
            << "  --path      CIP path, default 1,0\n"
            << "  --timeout   libplctag read/write timeout ms, default 5000\n";
}

bool ParseArgs(int argc, char* argv[], vision_plc::PlcConnectionConfig* conn, bool* help) {
  *help = false;
  for (int i = 1; i < argc; ++i) {
    if (std::strcmp(argv[i], "--gateway") == 0 && i + 1 < argc) {
      conn->gateway = argv[++i];
    } else if (std::strcmp(argv[i], "--path") == 0 && i + 1 < argc) {
      conn->path = argv[++i];
    } else if (std::strcmp(argv[i], "--timeout") == 0 && i + 1 < argc) {
      conn->timeout_ms = std::stoi(argv[++i]);
    } else if (std::strcmp(argv[i], "--help") == 0 || std::strcmp(argv[i], "-h") == 0) {
      *help = true;
      return false;
    } else {
      std::cerr << "Unknown argument: " << argv[i] << '\n';
      return false;
    }
  }
  return !conn->gateway.empty();
}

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

  vision_plc::Status st = driver->WriteLogResults(station, MakeOkResults(1.23));
  if (!st.ok()) {
    std::cerr << "WriteLogResults failed: " << st.message << '\n';
    return;
  }
  st = driver->WriteSequenceCompleted(station, true);
  if (!st.ok()) {
    std::cerr << "WriteSequenceCompleted failed: " << st.message << '\n';
  }
}

}  // namespace

int main(int argc, char* argv[]) {
  vision_plc::PlcConnectionConfig conn;
  bool help = false;
  if (!ParseArgs(argc, argv, &conn, &help)) {
    if (help) {
      PrintUsage(argv[0]);
      return 0;
    }
    PrintUsage(argv[0]);
    return 1;
  }

  std::signal(SIGINT, OnSignal);
#ifdef SIGTERM
  std::signal(SIGTERM, OnSignal);
#endif

  std::cout << "vision_plc_real_example: gateway=" << conn.gateway << " path=" << conn.path
            << " timeout=" << conn.timeout_ms << "ms\n";

  vision_plc::VisionPlcDriver driver;
  driver.SetTransport(vision_plc::CreateLibPlcTagTransport());

  vision_plc::VisionPlcTagConfig tags;
  tags.camera_to_plc = "CameraToPLC_Int";
  tags.plc_to_camera = "PLCToCamera_Int";
  driver.SetTagConfig(tags);

  vision_plc::Status st = driver.Connect(conn);
  if (!st.ok()) {
    std::cerr << "Connect failed: " << st.message << '\n';
    return 1;
  }
  std::cout << "Connected. Polling PLCToCamera_Int (Ctrl+C to exit)...\n";

  driver.SetTriggerCallback([&driver](vision_plc::VisionStation station,
                                      const vision_plc::VisionTriggerCommand& cmd) {
    OnPlcTrigger(&driver, station, cmd);
  });

  driver.StartHeartbeat(2000);

  while (g_running.load()) {
    vision_plc::VisionTriggerCommand cmd;
    for (vision_plc::VisionStation station :
         {vision_plc::VisionStation::kR05, vision_plc::VisionStation::kR07,
          vision_plc::VisionStation::kR09}) {
      st = driver.PollTrigger(station, &cmd);
      if (!st.ok()) {
        std::cerr << "PollTrigger R" << static_cast<int>(station) << " failed: " << st.message
                  << '\n';
      }
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
  }

  driver.StopHeartbeat();
  driver.Disconnect();
  std::cout << "vision_plc_real_example exit\n";
  return 0;
}
