/**
 * @file main_window.h
 * @brief AB PLC 真机通信调试主界面：改参、连接、只读监控心跳与工位请求。
 */
#pragma once

#include <memory>

#include <QMainWindow>
#include <QString>

#include "debug_config.h"

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QTimer;

namespace vision_plc {
class VisionPlcDriver;
}

/**
 * 简洁调试窗：上方改连接配方，下方看连接与监控值。
 * 读写 PLC 在定时器回调中串行执行，避免与心跳线程争用以外的额外并发。
 */
class MainWindow : public QMainWindow {
  Q_OBJECT

 public:
  explicit MainWindow(QWidget* parent = nullptr);
  ~MainWindow() override;

 private slots:
  void OnConnectClicked();
  void OnDisconnectClicked();
  void OnApplyClicked();
  void OnPollTick();

 private:
  PlcDebugConfig ReadForm() const;
  void WriteForm(const PlcDebugConfig& cfg);
  void SetConnectedUi(bool connected);
  void SetCommText(const QString& text, bool ok);
  bool EnsureDriverConnected(const PlcDebugConfig& cfg, QString* error);
  void StopSession();

  QLineEdit* plc_address_edit_ = nullptr;
  QLineEdit* path_edit_ = nullptr;
  QLineEdit* vision_to_plc_edit_ = nullptr;
  QLineEdit* plc_to_vision_edit_ = nullptr;
  QSpinBox* timeout_spin_ = nullptr;
  QSpinBox* refresh_spin_ = nullptr;
  QSpinBox* heartbeat_spin_ = nullptr;
  QCheckBox* send_heartbeat_check_ = nullptr;

  QPushButton* connect_btn_ = nullptr;
  QPushButton* disconnect_btn_ = nullptr;
  QPushButton* apply_btn_ = nullptr;

  QLabel* link_label_ = nullptr;
  QLabel* comm_label_ = nullptr;
  QLabel* heartbeat_label_ = nullptr;
  QLabel* r05_label_ = nullptr;
  QLabel* r09_label_ = nullptr;
  QLabel* tip_label_ = nullptr;

  QTimer* poll_timer_ = nullptr;
  std::unique_ptr<vision_plc::VisionPlcDriver> driver_;

  bool last_heartbeat_valid_ = false;
  bool last_heartbeat_ = false;
  int heartbeat_change_count_ = 0;
};
