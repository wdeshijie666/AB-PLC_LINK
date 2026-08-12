/**
 * @file debug_config.h
 * @brief PLC 通信调试工具的本地配置读写。
 */
#pragma once

#include <QString>

/** 界面与本地文件共用的调试参数。 */
struct PlcDebugConfig {
  QString plc_address = QStringLiteral("192.168.1.10");
  QString connect_path = QStringLiteral("1,0");
  QString vision_to_plc_name = QStringLiteral("CameraToPLC_Int");
  QString plc_to_vision_name = QStringLiteral("PLCToCamera_Int");
  int timeout_ms = 5000;
  int refresh_ms = 300;
  bool send_heartbeat = true;
  int heartbeat_ms = 2000;
};

/** 从 JSON 文件加载；失败时保留 defaults 并返回 false。 */
bool LoadPlcDebugConfig(const QString& path, PlcDebugConfig* out);

/** 保存到 JSON；失败返回 false。 */
bool SavePlcDebugConfig(const QString& path, const PlcDebugConfig& cfg);

/** 默认可执行文件旁的配置路径。 */
QString DefaultPlcDebugConfigPath();
