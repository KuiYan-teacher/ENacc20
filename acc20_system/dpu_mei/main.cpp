#include <QCoreApplication>
#include <QDebug>

#include "can_interface.h"
#include "canbus_stub.h"
#include "src/core/mei_controller.h"
#include "config_path.h"

// ============================================================
// ACC20 主机接口DPU (MEI) 主入口
// 仿照 Kongsberg ACC20 系统的机舱 DPU 节点
// 纯后台进程, 无 GUI
// ============================================================

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName("DpuMei");
    app.setApplicationVersion("1.0.0");

    qDebug() << "========================================";
    qDebug() << "  ACC20 主机接口DPU (MEI) — Node ID: 0x05";
    qDebug() << "  Kongsberg AC C20 Distributed Engine Remote Control";
    qDebug() << "========================================";

    // 创建 MEI 控制器
    MeiController controller;
    const QString configPath =
        ConfigPath::resolve(QStringLiteral("mei_config.ini"), app.arguments());
    if (!controller.initialize(configPath)) {
        qCritical() << "[MEI] 控制器初始化失败, 程序退出";
        return -1;
    }

    // 创建 CAN 接口
    CanInterface canIf(NODE_MEI, &controller);

    // 初始化 CAN 接口
    bool canOk = canIf.initialize(controller.config()->can0Interface(),
                                  controller.config()->can1Interface(),
                                  controller.config()->canBaudRate());
    if (!canOk) {
        qWarning() << "[MEI] CAN 接口初始化失败, 使用桩模式";
    }

    // 注入 CAN 接口到控制器
    controller.setCanInterface(&canIf);

    // 连接 CAN 接收信号
    QObject::connect(&canIf, &CanInterface::frameReceived,
                     &controller, &MeiController::processCanFrame);

    qDebug() << "[MEI] 系统启动完成, 进入事件循环...";

    return app.exec();
}
