/**
 * @file debug_config.cpp
 * @brief 用 Qt JSON 读写调试配置，便于现场改参后复用。
 */
#include "debug_config.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

namespace {

int ReadInt(const QJsonObject& obj, const char* key, int fallback) {
  if (!obj.contains(QLatin1String(key))) {
    return fallback;
  }
  return obj.value(QLatin1String(key)).toInt(fallback);
}

bool ReadBool(const QJsonObject& obj, const char* key, bool fallback) {
  if (!obj.contains(QLatin1String(key))) {
    return fallback;
  }
  return obj.value(QLatin1String(key)).toBool(fallback);
}

QString ReadString(const QJsonObject& obj, const char* key, const QString& fallback) {
  if (!obj.contains(QLatin1String(key))) {
    return fallback;
  }
  const QString v = obj.value(QLatin1String(key)).toString();
  return v.isEmpty() ? fallback : v;
}

}  // namespace

QString DefaultPlcDebugConfigPath() {
  const QString dir = QCoreApplication::applicationDirPath();
  return QDir(dir).filePath(QStringLiteral("plc_debug.json"));
}

bool LoadPlcDebugConfig(const QString& path, PlcDebugConfig* out) {
  if (out == nullptr) {
    return false;
  }
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) {
    return false;
  }
  const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
  if (!doc.isObject()) {
    return false;
  }
  const QJsonObject obj = doc.object();
  out->plc_address = ReadString(obj, "plcAddress", out->plc_address);
  out->connect_path = ReadString(obj, "connectPath", out->connect_path);
  out->vision_to_plc_name = ReadString(obj, "visionToPlcName", out->vision_to_plc_name);
  out->plc_to_vision_name = ReadString(obj, "plcToVisionName", out->plc_to_vision_name);
  out->timeout_ms = ReadInt(obj, "timeoutMs", out->timeout_ms);
  out->refresh_ms = ReadInt(obj, "refreshMs", out->refresh_ms);
  out->send_heartbeat = ReadBool(obj, "sendHeartbeat", out->send_heartbeat);
  out->heartbeat_ms = ReadInt(obj, "heartbeatMs", out->heartbeat_ms);
  return true;
}

bool SavePlcDebugConfig(const QString& path, const PlcDebugConfig& cfg) {
  QJsonObject obj;
  obj.insert(QStringLiteral("plcAddress"), cfg.plc_address);
  obj.insert(QStringLiteral("connectPath"), cfg.connect_path);
  obj.insert(QStringLiteral("visionToPlcName"), cfg.vision_to_plc_name);
  obj.insert(QStringLiteral("plcToVisionName"), cfg.plc_to_vision_name);
  obj.insert(QStringLiteral("timeoutMs"), cfg.timeout_ms);
  obj.insert(QStringLiteral("refreshMs"), cfg.refresh_ms);
  obj.insert(QStringLiteral("sendHeartbeat"), cfg.send_heartbeat);
  obj.insert(QStringLiteral("heartbeatMs"), cfg.heartbeat_ms);

  QFile file(path);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    return false;
  }
  file.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
  return true;
}
