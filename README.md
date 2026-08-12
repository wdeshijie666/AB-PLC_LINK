# VisionPlcDriver — 视觉端 AB PLC 驱动库（V0.2）

封装 **CameraPC_Interface V0.2**：双 INT 数组 Tag `CameraToPLC_Int` / `PLCToCamera_Int`（与现场 Logix 一致）。

## 协议速览

| Tag | 方向 | 要点 |
|-----|------|------|
| `PLCToCamera_Int` | PLC→视觉 | `[0].1` R05/R07 拍照触发，`[0].2` R09 触发 |
| `CameraToPLC_Int` | 视觉→PLC | `[0].0` 每 2s 0/1 心跳，`[0].1/.2` 完成位，`[10..99]` Log |

结果区（CameraToPLC_Int，每工位 5 Log × 6 字段）：

| 工位 | 起始下标 |
|------|----------|
| R05 | 10 |
| R07 | 40 |
| R09 | 70 |

除心跳外，CameraToPLC 数据由 **PLC 清零**（协议约定）。

## 目录

| 路径 | 说明 |
|------|------|
| `libs/vision_plc_driver/` | 驱动库（传输抽象 + 协议 API） |
| `examples/vision_plc_example/` | 内存仿真示例（无需 PLC） |
| `examples/vision_plc_real_example/` | libplctag 实机 EtherNet/IP 示例 |
| `examples/plc_comm_debug/` | Qt 真机调试界面（改配方、看心跳与 R05/R09） |
| `cmake/CopyLibPlcTagRuntime.cmake` | 构建后拷贝 `plctag.dll`（轻量） |
| `cmake/DeployExeRuntime.cmake` | 构建后部署 Qt/`plctag`/MSVC，便于整目录带到客户机 |

## 三方库 libplctag

默认根目录 **`THIRD_PARTY_LIBRARY_DIR`** = `G:/3rdParty`（可用 `-D` 或环境变量覆盖）。

期望布局：

```
G:/3rdParty/libplctag/
├── include/libplctag.h
├── lib/plctag.lib
└── bin/plctag.dll
```

可从源码构建安装（示例）：

```bat
git clone --depth 1 --branch v2.6.12 https://github.com/libplctag/libplctag.git G:\3rdParty\_src\libplctag
cmake -S G:\3rdParty\_src\libplctag -B G:\3rdParty\_src\libplctag\build ^
  -DCMAKE_INSTALL_PREFIX=G:/3rdParty/libplctag -DBUILD_SHARED_LIBS=ON
cmake --build G:\3rdParty\_src\libplctag\build --config Release
cmake --install G:\3rdParty\_src\libplctag\build --config Release
```

## 构建

**仿真示例（默认）：**

```bat
cmake -S . -B build -DVISION_PLC_BUILD_EXAMPLES=ON
cmake --build build --config Release
build\examples\vision_plc_example\Release\vision_plc_example.exe
```

**实机示例（需 libplctag）：**

```bat
cmake -S . -B build -DVISION_PLC_ENABLE_LIBPLCTAG=ON -DVISION_PLC_BUILD_REAL_EXAMPLE=ON
cmake --build build --config Release
build\examples\vision_plc_real_example\Release\vision_plc_real_example.exe --gateway 192.168.1.10
```

**真机调试界面（需 libplctag + Qt5）：**

```bat
cmake -S . -B build -DVISION_PLC_ENABLE_LIBPLCTAG=ON -DVISION_PLC_BUILD_PLC_COMM_DEBUG=ON
cmake --build build --config Release --target plc_comm_debug
build\examples\plc_comm_debug\Release\plc_comm_debug.exe
```

详见 `examples/plc_comm_debug/README.md`。

## Tag 配置

```cpp
vision_plc::VisionPlcTagConfig tags;
tags.camera_to_plc = "CameraToPLC_Int";  // 可改
tags.plc_to_camera = "PLCToCamera_Int";  // 可改
tags.result_base_r05 = 10;  // 可改
driver.SetTagConfig(tags);
```

## 典型流程

1. `Connect` → `StartHeartbeat`
2. `PollTrigger(kR05/kR07/kR09)` — R05/R07 共用 `[0].1`
3. `WriteLogResults` → `WriteSequenceCompleted`

实机需 `SetTransport(CreateLibPlcTagTransport())`，见 `examples/vision_plc_real_example/main.cpp`。

## CMake 选项

| 选项 | 默认 | 含义 |
|------|------|------|
| `THIRD_PARTY_LIBRARY_DIR` | `G:/3rdParty` | 三方库根目录 |
| `VISION_PLC_BUILD_SHARED` | OFF | 动态库 |
| `VISION_PLC_BUILD_EXAMPLES` | ON | 内存仿真示例 |
| `VISION_PLC_ENABLE_LIBPLCTAG` | OFF | 启用 libplctag 传输 |
| `VISION_PLC_BUILD_REAL_EXAMPLE` | ON（libplctag 找到时） | 实机示例 |

