# PLC 通信调试工具

独立于 VisualSystem 的真机联调小工具：改 IP / 路径 / 数据区名称，确认能连上，并观察心跳与 R05、R09 拍照请求。

## 构建

需已安装 Qt5（默认可找 `D:/Qt/Qt5.14.2/...`）与 libplctag。

```bat
cmake -S g:\best_camera\AB_PLC -B g:\best_camera\AB_PLC\build ^
  -DTHIRD_PARTY_LIBRARY_DIR=G:/3rdParty ^
  -DVISION_PLC_ENABLE_LIBPLCTAG=ON ^
  -DVISION_PLC_BUILD_PLC_COMM_DEBUG=ON
cmake --build g:\best_camera\AB_PLC\build --config Release --target plc_comm_debug
```

运行：

```bat
g:\best_camera\AB_PLC\build\examples\plc_comm_debug\Release\plc_comm_debug.exe
```

**打包到客户机**：直接拷贝 `Release` 目录（含 exe、`plctag.dll`、Qt/`platforms`、MSVC 运行库等）。构建时已自动 `windeployqt` 并拷贝依赖，客户机无需再装 Qt 或开发环境。

配置会保存在程序旁的 `plc_debug.json`，界面改完点「应用并重连」即可。

## 怎么算通了

1. 点「连接」后状态为「已就绪（探测读成功）」——内部已实际读通两侧数据区；地址/路径/名称不对会直接失败
2. 通信情况保持「正常」；勾选「由本工具发送心跳」后心跳开/关变化、次数增加
3. PLC 侧置位对应请求后，界面 R05 / R09 显示「有」
