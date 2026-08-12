/**
 * @file main.cpp
 * @brief PLC 通信调试工具入口。
 */
#include <QApplication>

#include "main_window.h"

int main(int argc, char* argv[]) {
  QApplication app(argc, argv);
  QApplication::setApplicationName(QStringLiteral("plc_comm_debug"));
  MainWindow window;
  window.show();
  return app.exec();
}
