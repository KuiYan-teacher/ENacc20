/*
 * @file main.cpp
 * @brief 驾驶台DPU程序入口
 *
 * 初始化应用控制器(BridgeController)和主窗口(MainWindow)
 * 对标 Kongsberg ACC20 驾驶台BMU(Bridge Manoeuvring Unit)
 */
#include <QApplication>
#include <QObject>
#include "mainwindow.h"
#include "src/core/bridge_controller.h"
#include "src/config/bridge_config.h"
// 如果启用真实 CAN 硬件支持, 使用 common 中的 CanInterface
#ifndef ACC20_NO_CAN_HARDWARE
#include "../common/can_interface.h"
#endif

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setApplicationName("DpuBridge");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("Acc20");

    // 全局字体
    app.setFont(QFont("Arial", 8));

    // 创建驾驶台控制器（系统核心）
    BridgeController controller;
    if (!controller.initialize("bridge_config.ini")) {
        qCritical("Failed to initialize bridge controller");
        return -1;
    }

#ifndef ACC20_NO_CAN_HARDWARE
    // 创建并初始化 CanInterface, 使 DpuBridge 与 socketcan (vcan0/vcan1) 通信
    CanInterface *canIf = new CanInterface(static_cast<DpuNodeId>(controller.getNodeId()), &controller);
    bool canOk = canIf->initialize(controller.config()->can0Interface(),
                                   controller.config()->can1Interface(),
                                   controller.config()->canBaudRate());
    if (!canOk) {
        qWarning("[DpuBridge] CAN interface initialization failed");
    } else {
        qDebug("[DpuBridge] CAN interface initialized: %s/%s",
               qPrintable(controller.config()->can0Interface()),
               qPrintable(controller.config()->can1Interface()));
    }

    // 连接 CAN 接收帧到控制器
    QObject::connect(canIf, &CanInterface::frameReceived, &controller, &BridgeController::handleCanFrame);

    // 连接控制器发送信号到 CAN 接口（显式指定重载版本）
    QObject::connect(&controller, &BridgeController::sendCanFrame,
                     canIf, static_cast<void (CanInterface::*)(const CanFrame&)>(&CanInterface::sendFrame));
#endif

    // 创建主窗口
    MainWindow mainWindow(&controller);
    mainWindow.show();

    return app.exec();
}
