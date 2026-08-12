/**
 * @file main_window.cpp
 * @brief 调试界面实现：表单改参、连接会话、定时只读监控。
 */
#include "main_window.h"

#include <QCheckBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include "vision_plc/plc_transport.h"
#include "vision_plc/vision_plc_driver.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
  setWindowTitle(QStringLiteral("PLC 通信调试"));
  resize(520, 520);

  auto* central = new QWidget(this);
  setCentralWidget(central);
  auto* root = new QVBoxLayout(central);

  auto* cfg_box = new QGroupBox(QStringLiteral("连接配方"), central);
  auto* form = new QFormLayout(cfg_box);

  plc_address_edit_ = new QLineEdit(cfg_box);
  path_edit_ = new QLineEdit(cfg_box);
  vision_to_plc_edit_ = new QLineEdit(cfg_box);
  plc_to_vision_edit_ = new QLineEdit(cfg_box);
  timeout_spin_ = new QSpinBox(cfg_box);
  timeout_spin_->setRange(500, 60000);
  timeout_spin_->setSuffix(QStringLiteral(" 毫秒"));
  refresh_spin_ = new QSpinBox(cfg_box);
  refresh_spin_->setRange(100, 10000);
  refresh_spin_->setSuffix(QStringLiteral(" 毫秒"));
  heartbeat_spin_ = new QSpinBox(cfg_box);
  heartbeat_spin_->setRange(200, 10000);
  heartbeat_spin_->setSuffix(QStringLiteral(" 毫秒"));
  send_heartbeat_check_ = new QCheckBox(QStringLiteral("由本工具发送心跳"), cfg_box);

  form->addRow(QStringLiteral("PLC 地址"), plc_address_edit_);
  form->addRow(QStringLiteral("连接路径"), path_edit_);
  form->addRow(QStringLiteral("视觉发给 PLC 的数据区名称"), vision_to_plc_edit_);
  form->addRow(QStringLiteral("PLC 发给视觉的数据区名称"), plc_to_vision_edit_);
  form->addRow(QStringLiteral("通讯超时"), timeout_spin_);
  form->addRow(QStringLiteral("界面刷新间隔"), refresh_spin_);
  form->addRow(QStringLiteral("心跳间隔"), heartbeat_spin_);
  form->addRow(QString(), send_heartbeat_check_);
  root->addWidget(cfg_box);

  auto* btn_row = new QHBoxLayout();
  connect_btn_ = new QPushButton(QStringLiteral("连接"), central);
  disconnect_btn_ = new QPushButton(QStringLiteral("断开"), central);
  apply_btn_ = new QPushButton(QStringLiteral("应用并重连"), central);
  btn_row->addWidget(connect_btn_);
  btn_row->addWidget(disconnect_btn_);
  btn_row->addWidget(apply_btn_);
  root->addLayout(btn_row);

  auto* mon_box = new QGroupBox(QStringLiteral("实时状态"), central);
  auto* mon_form = new QFormLayout(mon_box);
  link_label_ = new QLabel(mon_box);
  comm_label_ = new QLabel(mon_box);
  heartbeat_label_ = new QLabel(mon_box);
  r05_label_ = new QLabel(mon_box);
  r09_label_ = new QLabel(mon_box);
  mon_form->addRow(QStringLiteral("连接状态"), link_label_);
  mon_form->addRow(QStringLiteral("通信情况"), comm_label_);
  mon_form->addRow(QStringLiteral("心跳信号"), heartbeat_label_);
  mon_form->addRow(QStringLiteral("R05 拍照请求"), r05_label_);
  mon_form->addRow(QStringLiteral("R09 拍照请求"), r09_label_);
  root->addWidget(mon_box);

  tip_label_ = new QLabel(
      QStringLiteral("改完上方参数后点「应用并重连」即可立刻用新配方测试。"),
      central);
  tip_label_->setWordWrap(true);
  root->addWidget(tip_label_);
  root->addStretch(1);

  poll_timer_ = new QTimer(this);
  connect(poll_timer_, &QTimer::timeout, this, &MainWindow::OnPollTick);
  connect(connect_btn_, &QPushButton::clicked, this, &MainWindow::OnConnectClicked);
  connect(disconnect_btn_, &QPushButton::clicked, this, &MainWindow::OnDisconnectClicked);
  connect(apply_btn_, &QPushButton::clicked, this, &MainWindow::OnApplyClicked);

  PlcDebugConfig cfg;
  LoadPlcDebugConfig(DefaultPlcDebugConfigPath(), &cfg);
  WriteForm(cfg);
  SetConnectedUi(false);
  SetCommText(QStringLiteral("尚未连接"), true);
  heartbeat_label_->setText(QStringLiteral("—"));
  r05_label_->setText(QStringLiteral("—"));
  r09_label_->setText(QStringLiteral("—"));
}

MainWindow::~MainWindow() {
  StopSession();
}

PlcDebugConfig MainWindow::ReadForm() const {
  PlcDebugConfig cfg;
  cfg.plc_address = plc_address_edit_->text().trimmed();
  // CIP 路径不要空格：界面里写成「1, 0」时统一成「1,0」
  cfg.connect_path = path_edit_->text().trimmed();
  cfg.connect_path.remove(QLatin1Char(' '));
  cfg.vision_to_plc_name = vision_to_plc_edit_->text().trimmed();
  cfg.plc_to_vision_name = plc_to_vision_edit_->text().trimmed();
  cfg.timeout_ms = timeout_spin_->value();
  cfg.refresh_ms = refresh_spin_->value();
  cfg.heartbeat_ms = heartbeat_spin_->value();
  cfg.send_heartbeat = send_heartbeat_check_->isChecked();
  return cfg;
}

void MainWindow::WriteForm(const PlcDebugConfig& cfg) {
  plc_address_edit_->setText(cfg.plc_address);
  path_edit_->setText(cfg.connect_path);
  vision_to_plc_edit_->setText(cfg.vision_to_plc_name);
  plc_to_vision_edit_->setText(cfg.plc_to_vision_name);
  timeout_spin_->setValue(cfg.timeout_ms);
  refresh_spin_->setValue(cfg.refresh_ms);
  heartbeat_spin_->setValue(cfg.heartbeat_ms);
  send_heartbeat_check_->setChecked(cfg.send_heartbeat);
}

void MainWindow::SetConnectedUi(bool connected) {
  link_label_->setText(connected ? QStringLiteral("已就绪（探测读成功）")
                                 : QStringLiteral("未连接"));
  connect_btn_->setEnabled(!connected);
  disconnect_btn_->setEnabled(connected);
}

void MainWindow::SetCommText(const QString& text, bool ok) {
  comm_label_->setText(text);
  comm_label_->setStyleSheet(ok ? QStringLiteral("color: #1b7a1b;")
                                : QStringLiteral("color: #b00020;"));
}

void MainWindow::StopSession() {
  poll_timer_->stop();
  if (driver_) {
    driver_->StopHeartbeat();
    driver_->Disconnect();
    driver_.reset();
  }
  last_heartbeat_valid_ = false;
  heartbeat_change_count_ = 0;
  SetConnectedUi(false);
}

bool MainWindow::EnsureDriverConnected(const PlcDebugConfig& cfg, QString* error) {
#ifndef VISION_PLC_HAS_LIBPLCTAG
  if (error) {
    *error = QStringLiteral("当前程序未启用真机通信库，请用正确选项重新编译。");
  }
  return false;
#else
  if (cfg.plc_address.isEmpty() || cfg.connect_path.isEmpty() ||
      cfg.vision_to_plc_name.isEmpty() || cfg.plc_to_vision_name.isEmpty()) {
    if (error) {
      *error = QStringLiteral("请把地址、路径和两个数据区名称都填完整。");
    }
    return false;
  }

  StopSession();
  driver_ = std::make_unique<vision_plc::VisionPlcDriver>();
  driver_->SetTransport(vision_plc::CreateLibPlcTagTransport());

  vision_plc::VisionPlcTagConfig tags;
  tags.camera_to_plc = cfg.vision_to_plc_name.toStdString();
  tags.plc_to_camera = cfg.plc_to_vision_name.toStdString();
  driver_->SetTagConfig(tags);

  vision_plc::PlcConnectionConfig conn;
  conn.gateway = cfg.plc_address.toStdString();
  conn.path = cfg.connect_path.toStdString();
  conn.timeout_ms = cfg.timeout_ms;

  // Connect 内部会探测读写两侧数据区，失败则不会保持连接。
  const vision_plc::Status st = driver_->Connect(conn);
  if (!st.ok()) {
    if (error) {
      *error = QStringLiteral("连接失败：%1")
                   .arg(QString::fromStdString(st.message.empty()
                                                   ? vision_plc::ErrorCodeToString(st.code)
                                                   : st.message));
    }
    driver_.reset();
    return false;
  }

  if (cfg.send_heartbeat) {
    const vision_plc::Status hb_st = driver_->StartHeartbeat(cfg.heartbeat_ms);
    if (!hb_st.ok()) {
      if (error) {
        *error = QStringLiteral("探测已通过，但启动心跳失败：%1")
                     .arg(QString::fromStdString(hb_st.message));
      }
      driver_->Disconnect();
      driver_.reset();
      return false;
    }
  }

  last_heartbeat_valid_ = false;
  heartbeat_change_count_ = 0;
  poll_timer_->start(cfg.refresh_ms);
  SetConnectedUi(true);
  return true;
#endif
}

void MainWindow::OnConnectClicked() {
  const PlcDebugConfig cfg = ReadForm();
  SavePlcDebugConfig(DefaultPlcDebugConfigPath(), cfg);

  QString err;
  if (!EnsureDriverConnected(cfg, &err)) {
    SetCommText(err, false);
    QMessageBox::warning(this, QStringLiteral("连接失败"), err);
    return;
  }
  SetCommText(QStringLiteral("正常"), true);
  tip_label_->setText(
      QStringLiteral("探测读已通过。可观察心跳是否跳动、R05/R09 是否出现请求。"));
}

void MainWindow::OnDisconnectClicked() {
  StopSession();
  SetCommText(QStringLiteral("已断开"), true);
  heartbeat_label_->setText(QStringLiteral("—"));
  r05_label_->setText(QStringLiteral("—"));
  r09_label_->setText(QStringLiteral("—"));
  tip_label_->setText(QStringLiteral("已断开。改完配方后可再点连接。"));
}

void MainWindow::OnApplyClicked() {
  const PlcDebugConfig cfg = ReadForm();
  SavePlcDebugConfig(DefaultPlcDebugConfigPath(), cfg);

  QString err;
  if (!EnsureDriverConnected(cfg, &err)) {
    SetCommText(err, false);
    QMessageBox::warning(this, QStringLiteral("应用失败"), err);
    return;
  }
  SetCommText(QStringLiteral("正常（已按新配方重连）"), true);
  tip_label_->setText(QStringLiteral("已按当前表单重新连接，可继续观察数值。"));
}

void MainWindow::OnPollTick() {
  if (!driver_ || !driver_->IsConnected()) {
    StopSession();
    SetCommText(QStringLiteral("连接已丢失"), false);
    return;
  }

  bool hb = false;
  bool r05 = false;
  bool r09 = false;
  const vision_plc::Status st = driver_->ReadMonitorBits(&hb, &r05, &r09);
  if (!st.ok()) {
    SetCommText(QStringLiteral("读取失败：%1")
                    .arg(QString::fromStdString(st.message.empty()
                                                    ? vision_plc::ErrorCodeToString(st.code)
                                                    : st.message)),
                false);
    return;
  }

  SetCommText(QStringLiteral("正常"), true);

  if (last_heartbeat_valid_ && hb != last_heartbeat_) {
    ++heartbeat_change_count_;
  }
  last_heartbeat_ = hb;
  last_heartbeat_valid_ = true;

  heartbeat_label_->setText(
      QStringLiteral("%1（已变化 %2 次）")
          .arg(hb ? QStringLiteral("开") : QStringLiteral("关"))
          .arg(heartbeat_change_count_));
  r05_label_->setText(r05 ? QStringLiteral("有") : QStringLiteral("无"));
  r09_label_->setText(r09 ? QStringLiteral("有") : QStringLiteral("无"));
}
